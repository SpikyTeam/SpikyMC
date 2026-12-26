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

#include "ElyRefreshStep.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>

#include "Application.h"
#include "minecraft/auth/Parsers.h"
#include "net/NetUtils.h"
#include "net/RawHeaderProxy.h"

namespace {
constexpr qint64 kElyTokenLifetimeSeconds = 2 * 24 * 3600;
}

ElyRefreshStep::ElyRefreshStep(AccountData* data) : AuthStep(data) {}

QString ElyRefreshStep::describe()
{
    return tr("Refreshing Ely.by session");
}

void ElyRefreshStep::abort()
{
    m_aborted = true;
    if (m_request) {
        m_request->abort();
    }
}

void ElyRefreshStep::perform()
{
    const QString accessToken = m_data->yggdrasilToken.token;
    const QString clientToken = m_data->yggdrasilToken.extra.value(QStringLiteral("clientToken")).toString();

    if (accessToken.isEmpty() || clientToken.isEmpty()) {
        emit finished(AccountTaskState::STATE_FAILED_HARD, tr("Ely.by session has expired. Sign in again."));
        return;
    }

    QJsonObject body;
    body.insert(QStringLiteral("accessToken"), accessToken);
    body.insert(QStringLiteral("clientToken"), clientToken);
    body.insert(QStringLiteral("requestUser"), true);
    const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);

    const QUrl url(QStringLiteral("https://authserver.ely.by/auth/refresh"));
    const auto headers = QList<Net::HeaderPair>{
        { "Content-Type", "application/json" },
        { "Accept", "application/json" },
    };

    auto [request, response] = Net::Request::makeByteArray(url, payload);
    m_request = request;
    m_request->addHeaderProxy(std::make_unique<Net::RawHeaderProxy>(headers));
    m_request->enableAutoRetry(true);

    m_task.reset(new NetJob("ElyRefreshStep", APPLICATION->network()));
    m_task->setAskRetry(false);
    m_task->addNetAction(m_request);

    connect(m_task.get(), &Task::finished, this, [this, response] { onRequestDone(response); });

    m_task->start();
}

void ElyRefreshStep::onRequestDone(QByteArray* response)
{
    if (m_aborted || !m_request) {
        return;
    }

    Parsers::ElyYggdrasilResponse rsp;
    const bool parsed = Parsers::parseElyYggdrasilResponse(*response, rsp);
    const int status = m_request->replyStatusCode();
    const auto networkError = m_request->error();

    if (parsed && (!rsp.error.isEmpty() || !rsp.errorMessage.isEmpty())) {
        if (rsp.errorMessage == QLatin1String("Invalid token.") || rsp.error == QLatin1String("ForbiddenOperationException")) {
            emit finished(AccountTaskState::STATE_FAILED_HARD, tr("Ely.by session has expired. Sign in again."));
            return;
        }
        const QString detail = !rsp.errorMessage.isEmpty() ? rsp.errorMessage : rsp.error;
        emit finished(AccountTaskState::STATE_FAILED_SOFT,
                      detail.isEmpty() ? tr("Ely.by session refresh failed.") : tr("Ely.by session refresh failed: %1").arg(detail));
        return;
    }

    if (networkError != QNetworkReply::NoError || status >= 400) {
        const QString errorString = m_request->errorString();
        if (networkError != QNetworkReply::NoError &&
            (!Net::isApplicationError(networkError) || Net::isServerError(networkError))) {
            m_data->networkError = networkError;
            emit finished(AccountTaskState::STATE_OFFLINE,
                          tr("Failed to contact the Ely.by authentication server: %1").arg(errorString));
        } else if (status == 400 || status == 401 || networkError == QNetworkReply::AuthenticationRequiredError ||
                   networkError == QNetworkReply::ContentAccessDenied) {
            emit finished(AccountTaskState::STATE_FAILED_HARD, tr("Ely.by session has expired. Sign in again."));
        } else {
            emit finished(AccountTaskState::STATE_FAILED_SOFT, tr("Ely.by session refresh failed: %1").arg(errorString));
        }
        return;
    }

    if (!parsed) {
        emit finished(AccountTaskState::STATE_FAILED_SOFT, tr("Ely.by authentication response could not be understood."));
        return;
    }
    if (rsp.accessToken.isEmpty()) {
        emit finished(AccountTaskState::STATE_FAILED_SOFT, tr("Ely.by authentication response is missing required data."));
        return;
    }

    const QString previousClientToken = m_data->yggdrasilToken.extra.value(QStringLiteral("clientToken")).toString();
    const QString newClientToken = rsp.clientToken.isEmpty() ? previousClientToken : rsp.clientToken;
    const auto now = QDateTime::currentDateTimeUtc();

    Token token;
    token.token = rsp.accessToken;
    token.issueInstant = now;
    token.notAfter = now.addSecs(kElyTokenLifetimeSeconds);
    token.validity = Validity::Certain;
    token.persistent = true;
    token.extra.insert(QStringLiteral("clientToken"), newClientToken);
    m_data->yggdrasilToken = token;

    if (!rsp.profileId.isEmpty()) {
        m_data->minecraftProfile.id = rsp.profileId;
    }
    if (!rsp.profileName.isEmpty()) {
        m_data->minecraftProfile.name = rsp.profileName;
    }

    emit finished(AccountTaskState::STATE_WORKING, tr("Ely.by session refreshed"));
}
