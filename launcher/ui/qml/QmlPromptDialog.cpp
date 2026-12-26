// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Material 3 replacement for the blocking launch-time dialogs.
 */

#include "QmlPromptDialog.h"

#include <QDebug>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickWidget>
#include <QRegularExpression>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariantMap>

#include "Application.h"
#include "Json.h"
#include "QmlTypes.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "minecraft/auth/Parsers.h"
#include "net/RawHeaderProxy.h"
#include "tasks/Task.h"

namespace {
QString kindName(QmlPromptDialog::Kind kind)
{
    switch (kind) {
        case QmlPromptDialog::Kind::Information:
            return QStringLiteral("information");
        case QmlPromptDialog::Kind::Confirm:
            return QStringLiteral("confirm");
        case QmlPromptDialog::Kind::Text:
            return QStringLiteral("text");
        case QmlPromptDialog::Kind::Account:
            return QStringLiteral("account");
        case QmlPromptDialog::Kind::Progress:
            return QStringLiteral("progress");
        case QmlPromptDialog::Kind::OptionalMods:
            return QStringLiteral("optionalMods");
        case QmlPromptDialog::Kind::Untrusted:
            return QStringLiteral("untrusted");
        case QmlPromptDialog::Kind::ProfileSetup:
            return QStringLiteral("profileSetup");
        case QmlPromptDialog::Kind::Acknowledgement:
            return QStringLiteral("acknowledge");
    }
    return QString();
}
}  // namespace

QmlPromptDialog::QmlPromptDialog(Kind kind, QWidget* parent) : QDialog(parent), m_kind(kind)
{
    setWindowModality(Qt::WindowModal);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    if (m_kind == Kind::Progress)
        setWindowFlags(windowFlags() & ~Qt::WindowCloseButtonHint);
    m_checkTimer.setSingleShot(true);
    connect(&m_checkTimer, &QTimer::timeout, this, &QmlPromptDialog::startProfileCheck);
}

QmlPromptDialog::~QmlPromptDialog()
{
    delete m_quick;
    cancelProfileTasks();
}

QString QmlPromptDialog::kind() const
{
    return kindName(m_kind);
}

bool QmlPromptDialog::textValid() const
{
    return !m_text.trimmed().isEmpty();
}

bool QmlPromptDialog::confirmEnabled() const
{
    switch (m_kind) {
        case Kind::Account:
            return !m_selectedAccountId.isEmpty();
        case Kind::Text:
            return textValid();
        case Kind::Progress:
            return false;
        case Kind::Untrusted:
        case Kind::Acknowledgement:
            return m_acknowledged;
        case Kind::ProfileSetup:
            return m_profileState == QStringLiteral("available") && !m_profileWorking;
        case Kind::OptionalMods:
        case Kind::Information:
        case Kind::Confirm:
            return true;
    }
    return true;
}

bool QmlPromptDialog::cancelEnabled() const
{
    if (m_kind == Kind::ProfileSetup && m_profileWorking)
        return false;
    return true;
}

void QmlPromptDialog::setUseAsDefault(bool value)
{
    if (m_useAsDefault == value)
        return;
    m_useAsDefault = value;
    emit useAsDefaultChanged();
}

void QmlPromptDialog::setText(const QString& value)
{
    if (m_text == value)
        return;
    m_text = value;
    emit textChanged();
    if (m_kind == Kind::ProfileSetup)
        scheduleProfileCheck();
    emit confirmEnabledChanged();
}

void QmlPromptDialog::chooseAccount(const QString& internalId)
{
    if (m_selectedAccountId == internalId)
        return;
    m_selectedAccountId = internalId;
    emit selectedAccountChanged();
    emit confirmEnabledChanged();
}

void QmlPromptDialog::setAcknowledged(bool value)
{
    if (m_acknowledged == value)
        return;
    m_acknowledged = value;
    emit acknowledgedChanged();
    emit confirmEnabledChanged();
}

void QmlPromptDialog::setOptionChecked(int index, bool checked)
{
    if (index < 0 || index >= m_options.size())
        return;
    auto map = m_options.at(index).toMap();
    if (map.value(QStringLiteral("checked")).toBool() == checked)
        return;
    map.insert(QStringLiteral("checked"), checked);
    m_options[index] = map;
    emit optionsChanged();
}

void QmlPromptDialog::setAllOptionsChecked(bool checked)
{
    bool changed = false;
    for (int i = 0; i < m_options.size(); ++i) {
        auto map = m_options.at(i).toMap();
        if (map.value(QStringLiteral("checked")).toBool() == checked)
            continue;
        map.insert(QStringLiteral("checked"), checked);
        m_options[i] = map;
        changed = true;
    }
    if (changed)
        emit optionsChanged();
}

void QmlPromptDialog::confirmPrompt()
{
    if (m_kind == Kind::Progress || !confirmEnabled())
        return;
    if (m_kind == Kind::ProfileSetup) {
        setupProfileRequest();
        return;
    }
    accept();
}

void QmlPromptDialog::chooseAlternative()
{
    if (!m_alternativeText.isEmpty())
        done(static_cast<int>(Choice::Alternative));
}

void QmlPromptDialog::cancelPrompt()
{
    if (m_kind == Kind::Progress) {
        abortTask();
        return;
    }
    reject();
}

void QmlPromptDialog::abortTask()
{
    if (!m_task || m_task->isFinished() || !m_task->canAbort())
        return;
    if (m_canAbort) {
        m_canAbort = false;
        emit abortChanged();
    }
    m_task->abort();
}

void QmlPromptDialog::reject()
{
    if (m_kind == Kind::ProfileSetup && m_profileWorking)
        return;
    cancelProfileTasks();
    if (m_task && !m_task->isFinished())
        m_task->abort();
    QDialog::reject();
}

void QmlPromptDialog::setProgress(qint64 current, qint64 total)
{
    m_progressValue = total > 0 ? static_cast<double>(current) / static_cast<double>(total) : -1;
    emit progressChanged();
}

void QmlPromptDialog::updateTaskStatus(const QString& status)
{
    if (status.isEmpty() || m_progressText == status)
        return;
    m_progressText = status;
    emit progressChanged();
}

void QmlPromptDialog::populateAccounts()
{
    auto* list = APPLICATION->accounts();
    if (!list)
        return;

    QString defaultId;
    if (const auto defaultAccount = list->defaultAccount())
        defaultId = defaultAccount->internalId();

    for (int i = 0; i < list->count(); ++i) {
        const auto account = list->at(i);
        if (!account)
            continue;
        QVariantMap entry;
        entry.insert(QStringLiteral("internalId"), account->internalId());
        entry.insert(QStringLiteral("name"), account->profileName());
        entry.insert(QStringLiteral("typeLabel"), account->typeString());
        entry.insert(QStringLiteral("hasFace"), account->hasFace());
        entry.insert(QStringLiteral("isDefault"), account->internalId() == defaultId);
        m_accounts.append(entry);
        if (m_selectedAccountId.isEmpty())
            m_selectedAccountId = account->internalId();
    }
    if (!defaultId.isEmpty())
        m_selectedAccountId = defaultId;
}

void QmlPromptDialog::buildUi()
{
    setWindowTitle(m_title);

    registerMd3Types();

    m_quick = new QQuickWidget(this);
    m_quick->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quick->setClearColor(Qt::transparent);
    configureMd3Engine(m_quick->engine());
    m_quick->rootContext()->setContextProperty(QStringLiteral("prompt"), this);

    connect(m_quick, &QQuickWidget::statusChanged, this, [this](QQuickWidget::Status status) {
        if (status != QQuickWidget::Error)
            return;
        for (const auto& error : m_quick->errors())
            qWarning().noquote() << "QML error:" << error.toString();
    });

    m_quick->setSource(QUrl(QStringLiteral("qrc:/qml/LaunchPrompt.qml")));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_quick);

    switch (m_kind) {
        case Kind::Account:
            resize(520, 460);
            break;
        case Kind::Text:
            resize(500, 340);
            break;
        case Kind::Progress:
            resize(480, 220);
            break;
        case Kind::OptionalMods:
            resize(560, 480);
            break;
        case Kind::Untrusted:
            resize(600, 440);
            break;
        case Kind::ProfileSetup:
            resize(560, 380);
            break;
        case Kind::Acknowledgement:
            resize(520, 330);
            break;
        case Kind::Information:
        case Kind::Confirm:
            resize(520, m_message.size() > 300 || m_message.count('\n') > 5 ? 420 : 260);
            break;
    }
}

QmlPromptDialog::AccountResult QmlPromptDialog::selectAccount(QWidget* parent, const QString& title, const QString& message)
{
    QmlPromptDialog dialog(Kind::Account, parent);
    dialog.m_title = title;
    dialog.m_message = message;
    dialog.m_acceptText = tr("OK");
    dialog.m_cancelText = tr("Cancel");
    dialog.populateAccounts();
    dialog.buildUi();

    AccountResult result;
    if (dialog.exec() == QDialog::Accepted) {
        result.accepted = true;
        result.accountId = dialog.m_selectedAccountId;
        result.useAsDefault = dialog.m_useAsDefault;
    }
    return result;
}

bool QmlPromptDialog::askText(QWidget* parent, const QString& title, const QString& message, const QString& label,
                              const QString& placeholder, const QString& initial, QString* out)
{
    QmlPromptDialog dialog(Kind::Text, parent);
    dialog.m_title = title;
    dialog.m_message = message;
    dialog.m_label = label;
    dialog.m_placeholder = placeholder;
    dialog.m_text = initial;
    dialog.m_acceptText = tr("OK");
    dialog.m_cancelText = tr("Cancel");
    dialog.buildUi();

    if (dialog.exec() != QDialog::Accepted)
        return false;
    if (out)
        *out = dialog.m_text;
    return true;
}

bool QmlPromptDialog::confirm(QWidget* parent, const QString& title, const QString& message, const QString& acceptText,
                              const QString& cancelText, bool destructive)
{
    QmlPromptDialog dialog(Kind::Confirm, parent);
    dialog.m_title = title;
    dialog.m_message = message;
    dialog.m_acceptText = acceptText;
    dialog.m_cancelText = cancelText;
    dialog.m_destructive = destructive;
    dialog.buildUi();
    return dialog.exec() == QDialog::Accepted;
}

QmlPromptDialog::Choice QmlPromptDialog::choose(QWidget* parent, const QString& title, const QString& message,
                                               const QString& acceptText, const QString& alternativeText,
                                               const QString& cancelText, bool* remember)
{
    QmlPromptDialog dialog(Kind::Confirm, parent);
    dialog.m_title = title;
    dialog.m_message = message;
    dialog.m_acceptText = acceptText;
    dialog.m_alternativeText = alternativeText;
    dialog.m_cancelText = cancelText;
    if (remember)
        dialog.m_acknowledgeText = tr("Remember my choice");
    dialog.buildUi();
    dialog.resize(640, 420);
    const auto choice = static_cast<Choice>(dialog.exec());
    if (remember)
        *remember = choice != Choice::Cancel && dialog.m_acknowledged;
    return choice;
}

void QmlPromptDialog::information(QWidget* parent, const QString& title, const QString& message)
{
    QmlPromptDialog dialog(Kind::Information, parent);
    dialog.m_title = title;
    dialog.m_message = message;
    dialog.m_acceptText = tr("OK");
    dialog.buildUi();
    dialog.exec();
}

bool QmlPromptDialog::selectOptionalMods(QWidget* parent, const QStringList& mods, QStringList* selected)
{
    QmlPromptDialog dialog(Kind::OptionalMods, parent);
    dialog.m_title = tr("Select Optional Mods");
    dialog.m_message = tr("Unchecked mods will be disabled.");
    dialog.m_acceptText = tr("OK");
    dialog.m_cancelText = tr("Cancel");
    for (const QString& mod : mods) {
        QVariantMap entry;
        entry.insert(QStringLiteral("text"), mod);
        entry.insert(QStringLiteral("checked"), false);
        dialog.m_options.append(entry);
    }
    dialog.buildUi();
    if (dialog.exec() != QDialog::Accepted)
        return false;
    if (selected) {
        selected->clear();
        for (const auto& option : dialog.m_options) {
            const auto map = option.toMap();
            if (map.value(QStringLiteral("checked")).toBool())
                selected->append(map.value(QStringLiteral("text")).toString());
        }
    }
    return true;
}

bool QmlPromptDialog::confirmUntrustedMods(QWidget* parent, const QStringList& paths)
{
    QmlPromptDialog dialog(Kind::Untrusted, parent);
    dialog.m_title = tr("Easy There!");
    dialog.m_message = tr("The modpack you are installing includes mods which are not hosted on Modrinth or CurseForge:");
    dialog.m_acceptText = tr("OK");
    dialog.m_cancelText = tr("Cancel");
    dialog.m_acknowledgeText = tr("I trust this modpack and wish to proceed regardless");
    for (const QString& path : paths) {
        QVariantMap entry;
        entry.insert(QStringLiteral("text"), path);
        dialog.m_options.append(entry);
    }
    dialog.buildUi();
    return dialog.exec() == QDialog::Accepted && dialog.m_acknowledged;
}

bool QmlPromptDialog::acknowledge(QWidget* parent, const QString& title, const QString& message, const QString& checkboxText)
{
    QmlPromptDialog dialog(Kind::Acknowledgement, parent);
    dialog.m_title = title;
    dialog.m_message = message;
    dialog.m_acceptText = tr("Launch");
    dialog.m_acknowledgeText = checkboxText;
    dialog.buildUi();
    return dialog.exec() == QDialog::Accepted && dialog.m_acknowledged;
}

bool QmlPromptDialog::setupProfile(QWidget* parent, const MinecraftAccountPtr& account)
{
    QmlPromptDialog dialog(Kind::ProfileSetup, parent);
    dialog.m_title = tr("Choose Minecraft name");
    dialog.m_message = tr("You just need to take one more step to be able to play Minecraft on this account.\n\nChoose your name carefully:");
    dialog.m_label = tr("Minecraft name");
    dialog.m_placeholder = tr("Profile name");
    dialog.m_acceptText = tr("OK");
    dialog.m_cancelText = tr("Cancel");
    dialog.m_accountToSetup = account;
    dialog.buildUi();
    return dialog.exec() == QDialog::Accepted;
}

void QmlPromptDialog::cancelProfileTasks()
{
    m_checkTimer.stop();
    if (m_checkTask) {
        m_checkTask->disconnect(this);
        if (m_checkTask->isRunning())
            m_checkTask->abort();
        m_checkTask.reset();
    }
    if (m_profileTask) {
        m_profileTask->disconnect(this);
        if (m_profileTask->isRunning())
            m_profileTask->abort();
        m_profileTask.reset();
    }
    m_profileChecking = false;
}

void QmlPromptDialog::setProfileState(const QString& state, const QString& message)
{
    if (m_profileState == state && m_profileMessage == message)
        return;
    m_profileState = state;
    m_profileMessage = message;
    emit profileStateChanged();
    emit confirmEnabledChanged();
}

void QmlPromptDialog::scheduleProfileCheck()
{
    static const QRegularExpression validName(QStringLiteral("^[A-Za-z0-9_]{3,16}$"));
    m_checkTimer.stop();
    if (!validName.match(m_text).hasMatch()) {
        m_pendingProfileName.clear();
        setProfileState(QStringLiteral("notSet"),
                        m_text.isEmpty() ? QString() : tr("Name is too short - must be between 3 and 16 characters long."));
        return;
    }
    m_pendingProfileName = m_text;
    setProfileState(QStringLiteral("pending"), QString());
    m_checkTimer.start(1000);
}

void QmlPromptDialog::startProfileCheck()
{
    if (m_profileChecking || m_pendingProfileName.isEmpty())
        return;
    if (!m_accountToSetup) {
        setProfileState(QStringLiteral("error"), tr("Failed to check name availability."));
        return;
    }
    m_profileChecking = true;
    m_currentProfileName = m_pendingProfileName;

    QUrl url(QStringLiteral("https://api.minecraftservices.com/minecraft/profile/name/%1/available").arg(m_currentProfileName));
    QList<Net::HeaderPair> headers{ { "Content-Type", "application/json" },
                                    { "Accept", "application/json" },
                                    { "Authorization", QStringLiteral("Bearer %1").arg(m_accountToSetup->accessToken()).toUtf8() } };

    if (m_checkTask) {
        m_checkTask->disconnect(this);
        if (m_checkTask->isRunning())
            m_checkTask->abort();
    }
    auto [task, response] = Net::Request::makeByteArray(url);
    m_checkTask = task;
    m_checkTask->addHeaderProxy(std::make_unique<Net::RawHeaderProxy>(headers));
    connect(m_checkTask.get(), &Task::finished, this, [this, response] { profileCheckFinished(response); });
    m_checkTask->setNetwork(APPLICATION->network());
    m_checkTask->start();
}

void QmlPromptDialog::profileCheckFinished(QByteArray* response)
{
    m_profileChecking = false;
    if (!m_checkTask)
        return;
    if (m_checkTask->error() == QNetworkReply::NoError) {
        auto doc = Json::requireDocument(*response);
        if (!doc) {
            setProfileState(QStringLiteral("error"), tr("Unhandled profile name status: %1").arg(doc.error()));
        } else {
            auto root = doc->object();
            auto statusValue = root.value(QStringLiteral("status")).toString(QStringLiteral("INVALID"));
            if (statusValue == QStringLiteral("AVAILABLE")) {
                setProfileState(QStringLiteral("available"), QString());
            } else if (statusValue == QStringLiteral("DUPLICATE")) {
                setProfileState(QStringLiteral("exists"),
                                tr("Minecraft profile with name %1 already exists.").arg(m_currentProfileName));
            } else if (statusValue == QStringLiteral("NOT_ALLOWED")) {
                setProfileState(QStringLiteral("exists"), tr("The name %1 is not allowed.").arg(m_currentProfileName));
            } else {
                setProfileState(QStringLiteral("error"),
                                tr("Unhandled profile name status: %1").arg(statusValue));
            }
        }
    } else {
        setProfileState(QStringLiteral("error"), tr("Failed to check name availability."));
    }

    if (!m_pendingProfileName.isEmpty() && m_pendingProfileName != m_currentProfileName)
        scheduleProfileCheck();
}

void QmlPromptDialog::setupProfileRequest()
{
    if (m_profileWorking || !m_accountToSetup)
        return;
    m_profileWorking = true;
    setProfileState(QStringLiteral("working"), tr("Setting up your Minecraft profile..."));

    QByteArray payload = QStringLiteral("{\"profileName\":\"%1\"}").arg(m_currentProfileName).toUtf8();
    QUrl url(QStringLiteral("https://api.minecraftservices.com/minecraft/profile"));
    QList<Net::HeaderPair> headers{ { "Content-Type", "application/json" },
                                    { "Accept", "application/json" },
                                    { "Authorization", QStringLiteral("Bearer %1").arg(m_accountToSetup->accessToken()).toUtf8() } };

    if (m_profileTask) {
        m_profileTask->disconnect(this);
        if (m_profileTask->isRunning())
            m_profileTask->abort();
    }
    auto [task, response] = Net::Request::makeByteArray(url, payload);
    m_profileTask = task;
    m_profileTask->addHeaderProxy(std::make_unique<Net::RawHeaderProxy>(headers));
    connect(m_profileTask.get(), &Task::finished, this, [this, response] { setupProfileFinished(response); });
    m_profileTask->setNetwork(APPLICATION->network());
    m_profileTask->start();
}

void QmlPromptDialog::setupProfileFinished(QByteArray* response)
{
    m_profileWorking = false;
    if (!m_profileTask)
        return;
    if (m_profileTask->error() == QNetworkReply::NoError) {
        accept();
        return;
    }

    QString errorMessage = tr("Network Error: %1\nHTTP Status: %2")
                               .arg(m_profileTask->errorString(), QString::number(m_profileTask->replyStatusCode()));
    QJsonParseError parseError;
    const auto errorDoc = QJsonDocument::fromJson(*response, &parseError);
    QString path, error, errorDetail;
    bool fullyParsed = (parseError.error == QJsonParseError::NoError) && errorDoc.isObject();
    if (fullyParsed) {
        const auto object = errorDoc.object();
        fullyParsed &= Parsers::getString(object.value(QStringLiteral("path")), path);
        fullyParsed &= Parsers::getString(object.value(QStringLiteral("error")), error);
        fullyParsed &= Parsers::getString(object.value(QStringLiteral("errorMessage")), errorDetail);
    }
    if (fullyParsed) {
        errorMessage += QStringLiteral("\nPath: ") + path;
        errorMessage += QStringLiteral("\nError: ") + error;
        errorMessage += QStringLiteral("\nMessage: ") + errorDetail;
    } else {
        errorMessage += QStringLiteral("\nFailed to parse error from Mojang API: ") + parseError.errorString();
        errorMessage += QStringLiteral("\nLog:\n") + QString::fromUtf8(*response);
    }
    qDebug() << "Profile setup failed:" << *response;
    setProfileState(QStringLiteral("error"),
                    tr("The server responded with the following error:") + QStringLiteral("\n\n") + errorMessage);
}

bool QmlPromptDialog::runTask(QWidget* parent, Task* task, const QString& title, const QString& abortText)
{
    if (!task)
        return false;
    if (task->isFinished())
        return task->wasSuccessful();

    QmlPromptDialog dialog(Kind::Progress, parent);
    dialog.m_title = title;
    dialog.m_abortText = abortText;
    dialog.m_canAbort = task->canAbort();
    dialog.m_progressText = task->getStatus();
    dialog.m_progressValue = task->getTotalProgress() > 0
                                 ? static_cast<double>(task->getProgress()) / static_cast<double>(task->getTotalProgress())
                                 : -1;
    dialog.m_task = task;

    QObject::connect(task, &Task::progress, &dialog, [&dialog](qint64 current, qint64 total) {
        dialog.setProgress(current, total);
    });
    QObject::connect(task, &Task::status, &dialog, [&dialog](const QString& status) {
        dialog.updateTaskStatus(status);
    });
    QObject::connect(task, &Task::details, &dialog, [&dialog](const QString& details) {
        dialog.updateTaskStatus(details);
    });
    QObject::connect(task, &Task::abortStatusChanged, &dialog, [&dialog](bool canAbort) {
        dialog.m_canAbort = canAbort;
        emit dialog.abortChanged();
    });
    QObject::connect(task, &Task::abortButtonTextChanged, &dialog, [&dialog](const QString& text) {
        if (text.isEmpty())
            return;
        dialog.m_abortText = text;
        emit dialog.abortChanged();
    });
    QObject::connect(task, &Task::finished, &dialog, [&dialog]() {
        dialog.m_task = nullptr;
        dialog.accept();
    });

    dialog.buildUi();

    if (!task->isRunning())
        QMetaObject::invokeMethod(task, &Task::start, Qt::QueuedConnection);

    dialog.exec();
    return task->wasSuccessful();
}
