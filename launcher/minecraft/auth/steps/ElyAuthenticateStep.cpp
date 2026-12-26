// SPDX-License-Identifier: GPL-3.0-only
/*
 *  SpikyMC - Minecraft Launcher
 *  Copyright (c) 2025 SpikyMC contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "ElyAuthenticateStep.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>

#include "Application.h"
#include "minecraft/auth/Parsers.h"
#include "net/NetUtils.h"
#include "net/RawHeaderProxy.h"

namespace {
constexpr qint64 kElyTokenLifetimeSeconds = 2 * 24 * 3600;
}

ElyAuthenticateStep::ElyAuthenticateStep(AccountData* data) : AuthStep(data) {}

QString ElyAuthenticateStep::describe()
{
    return tr("Signing in to Ely.by.");
}

void ElyAuthenticateStep::abort()
{
    m_aborted = true;
    if (m_request) {
        m_request->abort();
    }
}

void ElyAuthenticateStep::perform()
{
    m_data->elyTwoFactorRequired = false;
    m_data->elyCredentialsRejected = false;

    const QString username = m_data->elyUsername.trimmed();
    const QString password = m_data->elyPassword;
    const QString totp = m_data->elyTotp.trimmed();

    // Keep credentials in memory only for the duration of building the request.
    m_data->elyUsername.clear();
    m_data->elyPassword.clear();
    m_data->elyTotp.clear();

    if (username.isEmpty() || password.isEmpty()) {
        emit finished(AccountTaskState::STATE_FAILED_SOFT, tr("Enter your Ely.by username or email and password."));
        return;
    }

    const QString clientToken = QUuid::createUuid().toString(QUuid::Id128);
    QString combinedPassword = password;
    if (!totp.isEmpty()) {
        combinedPassword += QLatin1Char(':') + totp;
    }

    QJsonObject body;
    body.insert(QStringLiteral("username"), username);
    body.insert(QStringLiteral("password"), combinedPassword);
    body.insert(QStringLiteral("clientToken"), clientToken);
    body.insert(QStringLiteral("requestUser"), true);
    const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);

    const QUrl url(QStringLiteral("https://authserver.ely.by/auth/authenticate"));
    const auto headers = QList<Net::HeaderPair>{
        { "Content-Type", "application/json" },
        { "Accept", "application/json" },
    };

    auto [request, response] = Net::Request::makeByteArray(url, payload);
    m_request = request;
    m_request->addHeaderProxy(std::make_unique<Net::RawHeaderProxy>(headers));
    m_request->enableAutoRetry(true);

    m_task.reset(new NetJob("ElyAuthenticateStep", APPLICATION->network()));
    m_task->setAskRetry(false);
    m_task->addNetAction(m_request);

    connect(m_task.get(), &Task::finished, this, [this, response] { onRequestDone(response); });

    m_task->start();
}

void ElyAuthenticateStep::onRequestDone(QByteArray* response)
{
    if (m_aborted || !m_request) {
        return;
    }

    Parsers::ElyYggdrasilResponse rsp;
    const bool parsed = Parsers::parseElyYggdrasilResponse(*response, rsp);
    const int status = m_request->replyStatusCode();
    const auto networkError = m_request->error();

    if (parsed && (!rsp.error.isEmpty() || !rsp.errorMessage.isEmpty())) {
        if (rsp.errorMessage == QLatin1String("Account protected with two factor auth.")) {
            m_data->elyTwoFactorRequired = true;
            emit finished(AccountTaskState::STATE_FAILED_SOFT,
                          tr("This account is protected with two-factor authentication. Enter the 6-digit code from your "
                             "authenticator app."));
            return;
        }
        if (rsp.errorMessage == QLatin1String("Invalid credentials. Invalid username or password.")) {
            m_data->elyCredentialsRejected = true;
            emit finished(AccountTaskState::STATE_FAILED_SOFT, tr("Invalid username or password."));
            return;
        }
        if (rsp.errorMessage == QLatin1String("This account has been suspended.")) {
            emit finished(AccountTaskState::STATE_FAILED_HARD, tr("This Ely.by account has been suspended."));
            return;
        }

        const QString detail = !rsp.errorMessage.isEmpty() ? rsp.errorMessage : rsp.error;
        emit finished(AccountTaskState::STATE_FAILED_SOFT,
                      detail.isEmpty() ? tr("Ely.by sign-in failed.") : tr("Ely.by sign-in failed: %1").arg(detail));
        return;
    }

    if (networkError != QNetworkReply::NoError || status >= 400) {
        const QString errorString = m_request->errorString();
        if (networkError != QNetworkReply::NoError &&
            (!Net::isApplicationError(networkError) || Net::isServerError(networkError))) {
            m_data->networkError = networkError;
            emit finished(AccountTaskState::STATE_OFFLINE,
                          tr("Failed to contact the Ely.by authentication server: %1").arg(errorString));
        } else {
            emit finished(AccountTaskState::STATE_FAILED_SOFT, tr("Ely.by sign-in failed: %1").arg(errorString));
        }
        return;
    }

    if (!parsed) {
        emit finished(AccountTaskState::STATE_FAILED_SOFT, tr("Ely.by authentication response could not be understood."));
        return;
    }
    if (rsp.accessToken.isEmpty() || rsp.clientToken.isEmpty() || rsp.profileId.isEmpty() || rsp.profileName.isEmpty()) {
        emit finished(AccountTaskState::STATE_FAILED_SOFT, tr("Ely.by authentication response is missing required data."));
        return;
    }

    const auto now = QDateTime::currentDateTimeUtc();
    Token token;
    token.token = rsp.accessToken;
    token.issueInstant = now;
    token.notAfter = now.addSecs(kElyTokenLifetimeSeconds);
    token.validity = Validity::Certain;
    token.persistent = true;
    token.extra.insert(QStringLiteral("clientToken"), rsp.clientToken);
    m_data->yggdrasilToken = token;

    m_data->minecraftProfile = MinecraftProfile();
    m_data->minecraftProfile.id = rsp.profileId;
    m_data->minecraftProfile.name = rsp.profileName;
    m_data->minecraftProfile.validity = Validity::Assumed;

    emit finished(AccountTaskState::STATE_WORKING, tr("Signed in to Ely.by"));
}
