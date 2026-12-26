// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for signing in and managing Minecraft accounts.
 */

#include "AccountController.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QTimer>
#include <QUrl>
#include <QUuid>

#include "Application.h"
#include "DesktopServices.h"
#include "SkinController.h"
#include "minecraft/auth/AccountList.h"

namespace {
constexpr const char* kMicrosoftLink = "https://www.microsoft.com/link";
constexpr const char* kElyLink = "http://account.ely.by/code";

bool sameVerificationLink(const QString& providerUrl, const QString& returnedUrl)
{
    if (providerUrl.isEmpty() || returnedUrl.isEmpty())
        return false;
    if (providerUrl == returnedUrl)
        return true;

    QUrl expected(providerUrl);
    QUrl actual(returnedUrl);
    if (!expected.isValid() || !actual.isValid())
        return false;

    auto normalizedHost = [](QString host) {
        host = host.toLower();
        if (host.startsWith(QStringLiteral("www.")))
            host.remove(0, 4);
        return host;
    };
    QString expectedPath = expected.path();
    QString actualPath = actual.path();
    while (expectedPath.endsWith(QLatin1Char('/')) && expectedPath.size() > 1)
        expectedPath.chop(1);
    while (actualPath.endsWith(QLatin1Char('/')) && actualPath.size() > 1)
        actualPath.chop(1);

    return normalizedHost(expected.host()) == normalizedHost(actual.host()) && expectedPath == actualPath;
}

QString providerLabel(const QString& provider)
{
    return provider == QStringLiteral("ely") ? QStringLiteral("Ely.by") : QStringLiteral("Microsoft");
}

QString providerFromType(AccountType type)
{
    switch (type) {
        case AccountType::Ely:
            return QStringLiteral("ely");
        case AccountType::MSA:
            return QStringLiteral("msa");
        case AccountType::Offline:
            break;
    }
    return {};
}
}  // namespace

AccountController::AccountController(QWidget* parentWidget, QObject* parent) : QObject(parent)
{
    m_skins = new SkinController(parentWidget, this);
    connect(m_skins, &SkinController::toastRequested, this, &AccountController::toastRequested);
    connect(m_skins, &SkinController::errorOccurred, this, &AccountController::errorOccurred);
}

AccountController::~AccountController()
{
    if (m_browserFlow) {
        m_browserFlow->disconnect(this);
        if (m_browserFlow->isRunning())
            m_browserFlow->abort();
    }
    if (m_deviceFlow) {
        m_deviceFlow->disconnect(this);
        if (m_deviceFlow->isRunning())
            m_deviceFlow->abort();
    }
    if (m_elyFlow) {
        m_elyFlow->disconnect(this);
        if (m_elyFlow->isRunning())
            m_elyFlow->abort();
    }
}

bool AccountController::canSignInMicrosoft() const
{
    return !APPLICATION->getMSAClientID().isEmpty();
}

bool AccountController::canSignInEly() const
{
    // Ely.by credential sign-in uses the Yggdrasil endpoint and does not need
    // an OAuth client identifier.
    return true;
}

void AccountController::notifyError(const QString& title, const QString& message)
{
    emit errorOccurred(title, message);
}

void AccountController::signIn(const QString& provider)
{
    startSignIn(provider, QString());
}

void AccountController::startSignIn(const QString& provider, const QString& targetInternalId)
{
    if (m_signingIn || m_signInFormActive)
        return;

    AccountType type;
    if (provider == QStringLiteral("msa")) {
        if (!canSignInMicrosoft()) {
            notifyError(tr("Sign-in unavailable"),
                        tr("No Microsoft authentication client ID is configured for this build."));
            return;
        }
        type = AccountType::MSA;
        m_providerLinkUrl = QString::fromLatin1(kMicrosoftLink);
    } else if (provider == QStringLiteral("ely")) {
        type = AccountType::Ely;
        m_providerLinkUrl = QString::fromLatin1(kElyLink);
    } else {
        notifyError(tr("Sign-in unavailable"), tr("Unknown account provider."));
        return;
    }

    m_signInType = provider;
    m_signInStatus = tr("Starting sign-in...");
    m_signInError.clear();
    m_elyFormError.clear();
    m_elyNeedsTotp = false;
    m_browserError.clear();
    m_deviceError.clear();
    m_browserUrl.clear();
    m_deviceCode.clear();
    m_deviceCodeUrl.clear();
    m_deviceCodeLink.clear();
    m_deviceCodeExpiresIn = 0;
    m_signInFinished = false;
    m_cancelling = false;
    m_signInFormActive = false;
    m_elyActive = false;

    auto account = MinecraftAccount::createBlank(type);
    if (!targetInternalId.isEmpty())
        account->accountData()->internalId = targetInternalId;
    m_savedInternalId = targetInternalId.isEmpty() ? account->internalId() : targetInternalId;
    m_signInAccount = account;

    if (type == AccountType::Ely) {
        m_signInStatus.clear();
        m_signInFormActive = true;
        emit signInChanged();
        return;
    }

    m_browserFlow = makeShared<AuthFlow>(account->accountData(), AuthFlow::Action::Login);
    m_deviceFlow = makeShared<AuthFlow>(account->accountData(), AuthFlow::Action::DeviceCode);

    connect(m_browserFlow.get(), &AuthFlow::authorizeWithBrowser, this, &AccountController::onBrowserAuthorize);
    connect(m_browserFlow.get(), &Task::status, this, &AccountController::onBrowserStatus);
    connect(m_browserFlow.get(), &Task::succeeded, this, &AccountController::onBrowserSucceeded);
    connect(m_browserFlow.get(), &Task::failed, this, &AccountController::onBrowserFailed);
    connect(m_browserFlow.get(), &Task::aborted, this, &AccountController::onBrowserAborted);

    connect(m_deviceFlow.get(), &AuthFlow::authorizeWithBrowserWithExtra, this, &AccountController::onDeviceAuthorize);
    connect(m_deviceFlow.get(), &Task::status, this, &AccountController::onDeviceStatus);
    connect(m_deviceFlow.get(), &Task::succeeded, this, &AccountController::onDeviceSucceeded);
    connect(m_deviceFlow.get(), &Task::failed, this, &AccountController::onDeviceFailed);
    connect(m_deviceFlow.get(), &Task::aborted, this, &AccountController::onDeviceAborted);

    m_browserActive = true;
    m_deviceActive = true;
    m_signingIn = true;
    emit signInChanged();

    m_browserFlow->start();
    m_deviceFlow->start();
}

void AccountController::signInEly(const QString& username, const QString& password, const QString& totp)
{
    if (!m_signInFormActive || m_signingIn || m_signInType != QStringLiteral("ely") || !m_signInAccount)
        return;

    const QString user = username.trimmed();
    const QString code = totp.trimmed();
    if (user.isEmpty() || password.isEmpty()) {
        m_elyFormError = tr("Enter your Ely.by username or email and password.");
        emit signInChanged();
        return;
    }
    if (!code.isEmpty() || m_elyNeedsTotp) {
        static const QRegularExpression totpRegex(QStringLiteral("^\\d{6}$"));
        if (!totpRegex.match(code).hasMatch()) {
            m_elyFormError = tr("Enter the 6-digit code from your authenticator app.");
            emit signInChanged();
            return;
        }
    }

    auto* data = m_signInAccount->accountData();
    data->elyUsername = user;
    data->elyPassword = password;
    data->elyTotp = code;

    m_elyFormError.clear();
    m_signInError.clear();
    m_signInStatus = tr("Signing in to Ely.by...");
    m_elyActive = true;
    m_signingIn = true;
    m_cancelling = false;

    m_elyFlow = makeShared<AuthFlow>(data, AuthFlow::Action::ElyCredentials);
    connect(m_elyFlow.get(), &Task::status, this, &AccountController::onElyStatus);
    connect(m_elyFlow.get(), &Task::succeeded, this, &AccountController::onElySucceeded);
    connect(m_elyFlow.get(), &Task::failed, this, &AccountController::onElyFailed);
    connect(m_elyFlow.get(), &Task::aborted, this, &AccountController::onElyAborted);

    emit signInChanged();
    m_elyFlow->start();
}

void AccountController::reauthenticate(const QString& internalId)
{
    auto* accounts = APPLICATION->accounts();
    for (int i = 0; i < accounts->count(); ++i) {
        const auto account = accounts->at(i);
        if (!account || account->internalId() != internalId)
            continue;
        if (account->accountType() == AccountType::Offline) {
            notifyError(tr("Cannot re-authenticate"), tr("Offline accounts do not have a session to refresh."));
            return;
        }
        if (account->isActive()) {
            notifyError(tr("Account busy"), tr("Wait for the current account operation to finish."));
            return;
        }
        startSignIn(providerFromType(account->accountType()), account->internalId());
        return;
    }
}

void AccountController::dismissSignInError()
{
    if (m_signingIn || m_signInFormActive)
        cancelSignIn();
    else if (!m_signInError.isEmpty()) {
        m_signInError.clear();
        m_elyFormError.clear();
        m_signInType.clear();
        emit signInChanged();
    }
}

void AccountController::cancelSignIn()
{
    if (!m_signingIn && !m_signInFormActive && m_signInError.isEmpty())
        return;

    m_cancelling = true;
    retireSignInFlows();
    m_signInAccount.reset();
    m_signingIn = false;
    m_signInFinished = false;
    m_browserActive = false;
    m_deviceActive = false;
    m_elyActive = false;
    m_signInFormActive = false;
    m_elyNeedsTotp = false;
    m_savedInternalId.clear();
    m_browserError.clear();
    m_deviceError.clear();
    m_elyFormError.clear();
    m_signInError.clear();
    m_signInStatus.clear();
    m_signInType.clear();
    m_browserUrl.clear();
    m_deviceCode.clear();
    m_deviceCodeUrl.clear();
    m_deviceCodeLink.clear();
    m_deviceCodeExpiresIn = 0;
    m_cancelling = false;
    emit signInChanged();
}

void AccountController::retireSignInFlows()
{
    auto retire = [this](shared_qobject_ptr<AuthFlow> flow) {
        if (!flow)
            return;
        flow->disconnect(this);
        if (flow->isRunning())
            flow->abort();
        m_retiredFlows.append(flow);
    };
    retire(m_browserFlow);
    retire(m_deviceFlow);
    retire(m_elyFlow);
    m_browserFlow.reset();
    m_deviceFlow.reset();
    m_elyFlow.reset();

    if (!m_retiredFlows.isEmpty()) {
        QTimer::singleShot(0, this, [this] { m_retiredFlows.clear(); });
    }
}

void AccountController::resetSignInState()
{
    m_signingIn = false;
    m_signInFinished = false;
    m_browserActive = false;
    m_deviceActive = false;
    m_elyActive = false;
    m_signInFormActive = false;
    m_elyNeedsTotp = false;
    m_signInAccount.reset();
    m_savedInternalId.clear();
    m_signInStatus.clear();
    m_elyFormError.clear();
    m_browserError.clear();
    m_deviceError.clear();
    m_browserUrl.clear();
    m_deviceCode.clear();
    m_deviceCodeUrl.clear();
    m_deviceCodeLink.clear();
    m_deviceCodeExpiresIn = 0;
}

void AccountController::onBrowserAuthorize(const QUrl& url)
{
    if (!m_signingIn || m_signInFinished)
        return;
    m_browserUrl = url.toString();
    emit signInChanged();
}

void AccountController::onDeviceAuthorize(QString url, QString code, int expiresIn)
{
    if (!m_signingIn || m_signInFinished)
        return;

    m_deviceCode = code;
    m_deviceCodeUrl = url;
    m_deviceCodeExpiresIn = expiresIn;
    if (!code.isEmpty() && sameVerificationLink(m_providerLinkUrl, url)) {
        m_deviceCodeLink = url + (url.contains(QLatin1Char('?')) ? QStringLiteral("&") : QStringLiteral("?")) +
                           QStringLiteral("otc=") + code;
    } else {
        m_deviceCodeLink = url;
    }
    emit signInChanged();
}

void AccountController::onBrowserStatus(const QString& status)
{
    if (!m_signingIn || m_signInFinished || status.isEmpty())
        return;
    m_signInStatus = status;
    emit signInChanged();
}

void AccountController::onDeviceStatus(const QString& status)
{
    if (!m_signingIn || m_signInFinished || status.isEmpty())
        return;
    m_signInStatus = status;
    emit signInChanged();
}

void AccountController::onBrowserSucceeded()
{
    if (!m_signingIn || m_signInFinished)
        return;
    finishSignIn();
}

void AccountController::onDeviceSucceeded()
{
    if (!m_signingIn || m_signInFinished)
        return;
    finishSignIn();
}

void AccountController::onBrowserFailed(const QString& reason)
{
    if (!m_signingIn || m_signInFinished || m_cancelling)
        return;
    m_browserActive = false;
    m_browserError = reason.isEmpty() ? tr("Browser sign-in failed.") : reason;
    failSignInIfFinished();
}

void AccountController::onDeviceFailed(const QString& reason)
{
    if (!m_signingIn || m_signInFinished || m_cancelling)
        return;
    m_deviceActive = false;
    m_deviceError = reason.isEmpty() ? tr("Device code sign-in failed.") : reason;
    failSignInIfFinished();
}

void AccountController::onBrowserAborted()
{
    if (!m_signingIn || m_signInFinished || m_cancelling)
        return;
    m_browserActive = false;
    m_browserError = tr("Browser sign-in was interrupted.");
    failSignInIfFinished();
}

void AccountController::onDeviceAborted()
{
    if (!m_signingIn || m_signInFinished || m_cancelling)
        return;
    m_deviceActive = false;
    m_deviceError = tr("Device code sign-in was interrupted.");
    failSignInIfFinished();
}

void AccountController::onElyStatus(const QString& status)
{
    if (!m_elyActive || m_signInFinished || status.isEmpty())
        return;
    m_signInStatus = status;
    emit signInChanged();
}

void AccountController::onElySucceeded()
{
    if (!m_elyActive || m_signInFinished)
        return;
    m_elyActive = false;
    finishSignIn();
}

void AccountController::onElyFailed(const QString& reason)
{
    if (!m_elyActive || m_signInFinished || m_cancelling)
        return;
    m_elyActive = false;
    m_signingIn = false;
    if (m_signInAccount && m_signInAccount->accountData()->elyTwoFactorRequired)
        m_elyNeedsTotp = true;
    m_elyFormError = reason.isEmpty() ? tr("Ely.by sign-in failed.") : reason;
    m_signInStatus.clear();
    retireSignInFlows();
    emit signInChanged();
}

void AccountController::onElyAborted()
{
    if (!m_elyActive || m_signInFinished || m_cancelling)
        return;
    onElyFailed(tr("Ely.by sign-in was interrupted."));
}

void AccountController::failSignInIfFinished()
{
    if (!m_signingIn || m_signInFinished)
        return;
    if (m_browserActive || m_deviceActive) {
        emit signInChanged();
        return;
    }

    QStringList messages;
    if (!m_browserError.isEmpty())
        messages.append(m_browserError);
    if (!m_deviceError.isEmpty() && m_deviceError != m_browserError)
        messages.append(m_deviceError);

    retireSignInFlows();
    resetSignInState();
    m_signInError = messages.join(QLatin1Char('\n'));
    if (m_signInError.isEmpty())
        m_signInError = tr("Sign-in failed.");
    m_browserUrl.clear();
    m_deviceCode.clear();
    m_deviceCodeUrl.clear();
    m_deviceCodeLink.clear();
    m_deviceCodeExpiresIn = 0;
    emit signInChanged();
}

void AccountController::finishSignIn()
{
    if (!m_signingIn || m_signInFinished)
        return;
    m_signInFinished = true;

    auto account = m_signInAccount;
    const QString type = m_signInType;
    const QString savedInternalId = m_savedInternalId;

    retireSignInFlows();
    resetSignInState();

    if (account) {
        auto* data = account->accountData();
        data->errorString.clear();
        if (data->internalId.isEmpty()) {
            data->internalId = savedInternalId.isEmpty() ? QUuid::createUuid().toString(QUuid::Id128) : savedInternalId;
        }

        auto* accounts = APPLICATION->accounts();
        const QString profileId = account->profileId();
        int existing = profileId.isEmpty() ? -1 : accounts->findAccountByProfileId(profileId);
        int existingByInternalId = -1;
        if (!savedInternalId.isEmpty()) {
            for (int i = 0; i < accounts->count(); ++i) {
                const auto candidate = accounts->at(i);
                if (candidate && candidate->internalId() == savedInternalId) {
                    existingByInternalId = i;
                    break;
                }
            }
        }

        const QString name = account->profileName();
        bool updated = false;
        if (existing >= 0) {
            const auto previous = accounts->at(existing);
            if (previous && !previous->internalId().isEmpty())
                data->internalId = previous->internalId();
            accounts->addAccount(account);
            updated = true;
        } else if (existingByInternalId >= 0) {
            const auto previous = accounts->at(existingByInternalId);
            const QString previousProfileId = previous ? previous->profileId() : QString();
            if (previous && (profileId.isEmpty() || previousProfileId.isEmpty() || previousProfileId == profileId)) {
                if (!previous->internalId().isEmpty())
                    data->internalId = previous->internalId();
                const bool wasDefault = accounts->defaultAccount() == previous;
                accounts->removeAccount(accounts->index(existingByInternalId, 0));
                accounts->addAccount(account);
                if (wasDefault || !accounts->defaultAccount())
                    accounts->setDefaultAccount(account);
                updated = true;
            }
        }

        if (!updated) {
            if (existingByInternalId >= 0 && data->internalId == savedInternalId)
                data->internalId = QUuid::createUuid().toString(QUuid::Id128);
            accounts->addAccount(account);
            if (!accounts->defaultAccount())
                accounts->setDefaultAccount(account);
        }

        if (updated) {
            emit toastRequested(tr("%1 account updated: %2").arg(providerLabel(type), name));
        } else {
            emit toastRequested(tr("%1 account added: %2").arg(providerLabel(type), name));
        }
    }

    m_signInStatus.clear();
    m_signInError.clear();
    m_signInType.clear();
    m_browserUrl.clear();
    m_deviceCode.clear();
    m_deviceCodeUrl.clear();
    m_deviceCodeLink.clear();
    m_deviceCodeExpiresIn = 0;
    emit signInChanged();
}

void AccountController::openExternal(const QString& url)
{
    if (url.isEmpty())
        return;
    const QUrl parsed(url);
    if (parsed.isValid() && DesktopServices::openUrl(parsed))
        return;
    QGuiApplication::clipboard()->setText(url);
    emit toastRequested(tr("Could not open the browser. The link was copied to the clipboard."));
}

void AccountController::openBrowserUrl()
{
    openExternal(m_browserUrl);
}

void AccountController::openDeviceCodeUrl()
{
    openExternal(m_deviceCodeLink.isEmpty() ? m_deviceCodeUrl : m_deviceCodeLink);
}

void AccountController::copyDeviceCode()
{
    if (m_deviceCode.isEmpty())
        return;
    QGuiApplication::clipboard()->setText(m_deviceCode);
    emit toastRequested(tr("Code copied to the clipboard"));
}

void AccountController::addOfflineAccount(const QString& name)
{
    const QString trimmed = name.trimmed();
    static const QRegularExpression validName(QStringLiteral("^[A-Za-z0-9_]{3,16}$"));
    if (!validName.match(trimmed).hasMatch()) {
        notifyError(tr("Invalid username"),
                    tr("Minecraft usernames must be 3-16 characters and contain only letters, numbers and underscores."));
        return;
    }

    auto* accounts = APPLICATION->accounts();
    for (int i = 0; i < accounts->count(); ++i) {
        const auto account = accounts->at(i);
        if (account && account->accountType() == AccountType::Offline && account->profileName() == trimmed) {
            notifyError(tr("Account already exists"), tr("An offline account named \"%1\" already exists.").arg(trimmed));
            return;
        }
    }

    const auto account = MinecraftAccount::createOffline(trimmed);
    if (!account) {
        notifyError(tr("Could not add account"), tr("The offline account could not be created."));
        return;
    }

    // Prepare the session synchronously, like the legacy account manager did.
    if (auto flow = account->login()) {
        flow->start();
    }

    accounts->addAccount(account);
    if (!accounts->defaultAccount())
        accounts->setDefaultAccount(account);
    emit toastRequested(tr("Offline account \"%1\" added").arg(trimmed));
}

void AccountController::setDefaultAccount(const QString& internalId)
{
    auto* accounts = APPLICATION->accounts();
    for (int i = 0; i < accounts->count(); ++i) {
        const auto account = accounts->at(i);
        if (account && account->internalId() == internalId) {
            accounts->setDefaultAccount(account);
            emit toastRequested(tr("Active account: %1").arg(account->profileName()));
            return;
        }
    }
}

void AccountController::refreshAccount(const QString& internalId)
{
    auto* accounts = APPLICATION->accounts();
    for (int i = 0; i < accounts->count(); ++i) {
        const auto account = accounts->at(i);
        if (!account || account->internalId() != internalId)
            continue;
        if (account->accountType() == AccountType::Offline) {
            emit toastRequested(tr("Offline accounts do not need to be refreshed"));
            return;
        }
        if (account->isActive()) {
            emit toastRequested(tr("Account is already being refreshed"));
            return;
        }
        accounts->requestRefresh(internalId);
        emit toastRequested(tr("Refreshing account..."));
        return;
    }
}

void AccountController::removeAccount(const QString& internalId)
{
    auto* accounts = APPLICATION->accounts();
    int row = -1;
    for (int i = 0; i < accounts->count(); ++i) {
        const auto account = accounts->at(i);
        if (account && account->internalId() == internalId) {
            row = i;
            break;
        }
    }
    if (row < 0)
        return;

    const auto account = accounts->at(row);
    if (!account)
        return;
    if (account->isActive()) {
        notifyError(tr("Account busy"), tr("Wait for the current account operation to finish before removing it."));
        return;
    }

    const QString name = account->profileName();
    const bool wasDefault = accounts->defaultAccount() == account;
    accounts->removeAccount(accounts->index(row, 0));

    if (wasDefault && accounts->count() > 0) {
        const int next = qMin(row, accounts->count() - 1);
        accounts->setDefaultAccount(accounts->at(next));
    }
    emit toastRequested(tr("Account removed: %1").arg(name));
}

void AccountController::moveAccount(const QString& internalId, int delta)
{
    auto* accounts = APPLICATION->accounts();
    for (int i = 0; i < accounts->count(); ++i) {
        const auto account = accounts->at(i);
        if (account && account->internalId() == internalId) {
            accounts->moveAccount(accounts->index(i, 0), delta);
            return;
        }
    }
}
