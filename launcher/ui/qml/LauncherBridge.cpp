// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Facade between the launcher's C++ core and the Material 3 QML interface.
 */

#include "LauncherBridge.h"

#include <algorithm>

#include <QClipboard>
#include <QDate>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QPalette>
#include <QRegularExpression>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <QVersionNumber>

#include "AccountController.h"
#include "AccountListModel.h"
#include "Application.h"
#include "BuildConfig.h"
#include "DesktopServices.h"
#include "FileSystem.h"
#include "GlobalSettingsController.h"
#include "HardwareInfo.h"
#include "InstanceFilterModel.h"
#include "InstanceList.h"
#include "InstanceDirUpdate.h"
#include "LaunchController.h"
#include "LaunchMode.h"
#include "MMCTime.h"
#include "Md3Theme.h"
#include "NewInstanceController.h"
#include "QmlPromptDialog.h"
#include "QmlTypes.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "ui/dialogs/CreateShortcutDialog.h"
#include "minecraft/PackProfile.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "net/ApiRequest.h"
#include "net/NetJob.h"
#include "ui/GuiUtil.h"
#include "settings/SettingsObject.h"
#include "tasks/Task.h"

#include "InstanceCopyTask.h"
#include "InstanceTask.h"

namespace {
QString settingString(SettingsObject* settings, const QString& key)
{
    return settings->getOrRegisterSetting(key)->get().toString();
}

bool settingBool(SettingsObject* settings, const QString& key, bool fallback = false)
{
    const auto setting = settings->getOrRegisterSetting(key, fallback);
    return setting->get().toBool();
}

int settingInt(SettingsObject* settings, const QString& key, int fallback = 0)
{
    const auto setting = settings->getOrRegisterSetting(key, fallback);
    return setting->get().toInt();
}
}  // namespace

LauncherBridge::LauncherBridge(QWidget* parentWidget, QObject* parent) : QObject(parent), m_parentWidget(parentWidget)
{
    auto* settings = APPLICATION->settings();

    m_instances = new InstanceFilterModel(APPLICATION->instances(), this);
    m_accounts = new AccountListModel(APPLICATION->accounts(), this);
    m_accountController = new AccountController(m_parentWidget, this);
    connect(m_accountController, &AccountController::toastRequested, this, &LauncherBridge::toastRequested);
    connect(m_accountController, &AccountController::errorOccurred, this, &LauncherBridge::errorOccurred);
    m_globalSettings = new GlobalSettingsController(m_parentWidget, this);
    connect(m_globalSettings, &GlobalSettingsController::saved, this, [this] {
        emit toastRequested(tr("Settings saved"));
    });
    connect(m_globalSettings, &GlobalSettingsController::applied, this, [] {
        APPLICATION->notifyGlobalSettingsApplied();
    });

    m_selectedInstanceId = settingString(settings, "SelectedInstance");

    connect(APPLICATION, &Application::updateAllowedChanged, this, [this](bool allowed) {
        if (m_updatesAllowed == allowed)
            return;
        m_updatesAllowed = allowed;
        emit updatesAllowedChanged();
    });
    m_updatesAllowed = true;

    connect(APPLICATION->icons(), &IconList::iconUpdated, this, [this] {
        m_iconRevision++;
        emit iconRevisionChanged();
    });

    connect(APPLICATION->instances(), &InstanceList::instancesChanged, this, [this] {
        emit canUndoDeleteChanged();
        emit selectedInstanceIdChanged();
        emit groupsChanged();
    });
    connect(APPLICATION->instances(), &InstanceList::groupsChanged, this, &LauncherBridge::groupsChanged);
    connect(APPLICATION->instances(), &InstanceList::dataIsInvalid, this, [this] {
        emit canUndoDeleteChanged();
    });

    const auto bumpRevision = [this] {
        m_instanceRevision++;
        emit instanceRevisionChanged();
    };
    // The QML detail panel only observes the selected instance.  Ignoring
    // property changes of other instances avoids rebuilding its info map on
    // unrelated launches, renames or playtime updates.
    connect(APPLICATION->instances(), &QAbstractItemModel::dataChanged, this,
            [this, bumpRevision](const QModelIndex& topLeft, const QModelIndex& bottomRight, const QList<int>&) {
                if (m_selectedInstanceId.isEmpty() || !topLeft.isValid())
                    return;
                auto* list = APPLICATION->instances();
                const int first = std::max(0, topLeft.row());
                const int last = std::min(list->count() - 1, bottomRight.row());
                for (int row = first; row <= last; ++row) {
                    auto* instance = list->at(row);
                    if (instance && instance->id() == m_selectedInstanceId) {
                        bumpRevision();
                        return;
                    }
                }
            });
    connect(APPLICATION->instances(), &QAbstractItemModel::rowsInserted, this, bumpRevision);
    connect(APPLICATION->instances(), &QAbstractItemModel::rowsRemoved, this, bumpRevision);
    connect(APPLICATION->instances(), &QAbstractItemModel::modelReset, this, bumpRevision);

    connect(APPLICATION->accounts(), &AccountList::listChanged, this, &LauncherBridge::accountsChanged);
    connect(APPLICATION->accounts(), &AccountList::defaultAccountChanged, this, &LauncherBridge::accountsChanged);
    connect(APPLICATION->accounts(), &AccountList::listActivityChanged, this, &LauncherBridge::accountsChanged);
    connect(APPLICATION->accounts(), &AccountList::activityChanged, this, &LauncherBridge::accountsChanged);
    connect(APPLICATION->accounts(), &QAbstractItemModel::dataChanged, this, &LauncherBridge::accountsChanged);

    connect(APPLICATION, &Application::globalSettingsApplied, this, &LauncherBridge::onGlobalSettingsApplied);

    applyTheme();
}

NewInstanceController* LauncherBridge::newInstance()
{
    // The new-instance dialog is loaded lazily, so build its controller only
    // when the dialog (or the import/create actions) actually need it.
    if (!m_newInstance)
        m_newInstance = new NewInstanceController(this);
    return m_newInstance;
}

IconListModel* LauncherBridge::icons()
{
    if (!m_icons)
        m_icons = new IconListModel(APPLICATION->icons(), this);
    return m_icons;
}

InstanceExportController* LauncherBridge::exportController()
{
    if (!m_exportController) {
        m_exportController = new InstanceExportController(m_parentWidget, this);
        connect(m_exportController, &InstanceExportController::toastRequested, this, &LauncherBridge::toastRequested);
        connect(m_exportController, &InstanceExportController::errorOccurred, this, &LauncherBridge::errorOccurred);
    }
    return m_exportController;
}

LauncherBridge::~LauncherBridge()
{
    detachLaunchController();
}

MinecraftInstance* LauncherBridge::findInstance(const QString& instanceId) const
{
    if (instanceId.isEmpty())
        return nullptr;
    return APPLICATION->instances()->getInstanceById(instanceId);
}

void LauncherBridge::setSelectedInstanceId(const QString& id)
{
    if (m_selectedInstanceId == id)
        return;
    m_selectedInstanceId = id;
    APPLICATION->settings()->set("SelectedInstance", id);
    emit selectedInstanceIdChanged();
}

bool LauncherBridge::canUndoDelete() const
{
    return APPLICATION->instances()->trashedSomething();
}

QString LauncherBridge::themeMode() const
{
    QString mode = settingString(APPLICATION->settings(), "ThemeMode");
    if (mode.isEmpty())
        mode = QStringLiteral("system");
    return mode;
}

void LauncherBridge::setThemeMode(const QString& mode)
{
    if (themeMode() == mode)
        return;
    APPLICATION->settings()->getOrRegisterSetting("ThemeMode", QStringLiteral("system"))->set(mode);
    applyTheme();
    emit themeModeChanged();
}

void LauncherBridge::applyTheme()
{
    applyMd3ThemeFromSettings();
    emit themeModeChanged();
}

QString LauncherBridge::launcherName() const
{
    return BuildConfig.LAUNCHER_NAME;
}

QString LauncherBridge::launcherVersion() const
{
    return BuildConfig.printableVersionString();
}

QString LauncherBridge::launcherDisplayName() const
{
    return BuildConfig.LAUNCHER_DISPLAYNAME;
}

QString LauncherBridge::launchInstanceName() const
{
    auto* instance = findInstance(m_launchInstanceId);
    return instance ? instance->name() : QString();
}

bool LauncherBridge::hasAccounts() const
{
    return APPLICATION->accounts()->count() > 0;
}

QString LauncherBridge::defaultAccountName() const
{
    const auto account = APPLICATION->accounts()->defaultAccount();
    return account ? account->profileName() : QString();
}

bool LauncherBridge::defaultAccountHasFace() const
{
    const auto account = APPLICATION->accounts()->defaultAccount();
    return account && account->hasFace();
}

QString LauncherBridge::defaultAccountId() const
{
    const auto account = APPLICATION->accounts()->defaultAccount();
    return account ? account->internalId() : QString();
}

QStringList LauncherBridge::groups() const
{
    return APPLICATION->instances()->getGroups();
}

bool LauncherBridge::editOnDoubleClick() const
{
    return settingBool(APPLICATION->settings(), "EditInstanceOnDoubleClick", false);
}

void LauncherBridge::setEditOnDoubleClick(bool value)
{
    if (editOnDoubleClick() == value)
        return;
    APPLICATION->settings()->getOrRegisterSetting("EditInstanceOnDoubleClick", false)->set(value);
    emit settingsChanged();
}

int LauncherBridge::maxMemory() const
{
    return settingInt(APPLICATION->settings(), "MaxMemAlloc", 4096);
}

void LauncherBridge::setMaxMemory(int value)
{
    const int rounded = ((value + 255) / 512) * 512;
    const int bounded = qBound(minMemory(), rounded, memoryLimit());
    if (maxMemory() == bounded)
        return;
    APPLICATION->settings()->getOrRegisterSetting("MaxMemAlloc", 4096)->set(bounded);
    emit settingsChanged();
}

int LauncherBridge::minMemory() const
{
    return settingInt(APPLICATION->settings(), "MinMemAlloc", 512);
}

void LauncherBridge::setMinMemory(int value)
{
    const int rounded = ((value + 128) / 256) * 256;
    const int bounded = qBound(256, rounded, maxMemory());
    if (minMemory() == bounded)
        return;
    APPLICATION->settings()->getOrRegisterSetting("MinMemAlloc", 512)->set(bounded);
    emit settingsChanged();
}

int LauncherBridge::memoryLimit() const
{
    const auto total = HardwareInfo::totalRamMiB();
    if (total == 0)
        return 16384;
    const auto limit = (total / 512) * 512;
    return static_cast<int>(qBound<uint64_t>(4096, limit, 262144));
}

QString LauncherBridge::jvmArgs() const
{
    return settingString(APPLICATION->settings(), "JvmArgs");
}

void LauncherBridge::setJvmArgs(const QString& value)
{
    if (jvmArgs() == value)
        return;
    APPLICATION->settings()->getOrRegisterSetting("JvmArgs", QString())->set(value);
    emit settingsChanged();
}

QString LauncherBridge::javaPath() const
{
    return settingString(APPLICATION->settings(), "JavaPath");
}

void LauncherBridge::setJavaPath(const QString& value)
{
    if (javaPath() == value)
        return;
    APPLICATION->settings()->getOrRegisterSetting("JavaPath", QString())->set(value);
    emit settingsChanged();
}

bool LauncherBridge::showConsole() const
{
    return settingBool(APPLICATION->settings(), "ShowConsole", false);
}

void LauncherBridge::setShowConsole(bool value)
{
    if (showConsole() == value)
        return;
    APPLICATION->settings()->getOrRegisterSetting("ShowConsole", false)->set(value);
    emit settingsChanged();
}

bool LauncherBridge::closeAfterLaunch() const
{
    return settingBool(APPLICATION->settings(), "CloseAfterLaunch", false);
}

void LauncherBridge::setCloseAfterLaunch(bool value)
{
    if (closeAfterLaunch() == value)
        return;
    APPLICATION->settings()->getOrRegisterSetting("CloseAfterLaunch", false)->set(value);
    emit settingsChanged();
}

bool LauncherBridge::showGameTime() const
{
    return settingBool(APPLICATION->settings(), "ShowGameTime", true);
}

void LauncherBridge::setShowGameTime(bool value)
{
    if (showGameTime() == value)
        return;
    APPLICATION->settings()->getOrRegisterSetting("ShowGameTime", true)->set(value);
    emit settingsChanged();
}

bool LauncherBridge::automaticJavaDownload() const
{
    return settingBool(APPLICATION->settings(), "AutomaticJavaDownload", false);
}

void LauncherBridge::setAutomaticJavaDownload(bool value)
{
    if (automaticJavaDownload() == value)
        return;
    APPLICATION->settings()->getOrRegisterSetting("AutomaticJavaDownload", false)->set(value);
    emit settingsChanged();
}

QString LauncherBridge::instanceDir() const
{
    return QDir(APPLICATION->settings()->get("InstanceDir").toString()).absolutePath();
}

QString LauncherBridge::totalPlaytime() const
{
    const auto seconds = APPLICATION->playtimeSettings()->get("TotalPlayTime").toLongLong();
    return formatPlaytime(seconds);
}

QString LauncherBridge::consoleFont() const
{
    const auto font = APPLICATION->settings()->get("ConsoleFont").toString();
    return font.isEmpty() ? QStringLiteral("monospace") : font;
}

int LauncherBridge::consoleFontSize() const
{
    return qBound(6, settingInt(APPLICATION->settings(), "ConsoleFontSize", 11), 72);
}

void LauncherBridge::launch(const QString& instanceId, const QString& mode)
{
    auto* instance = findInstance(instanceId);
    if (!instance) {
        notifyError(tr("Instance not found"), tr("This instance no longer exists."));
        return;
    }

    if (instance->isRunning()) {
        setSelectedInstanceId(instanceId);
        return;
    }

    if (!instance->canLaunch()) {
        notifyError(tr("Cannot launch instance"), tr("\"%1\" is broken or incomplete. Open its settings to repair it.").arg(instance->name()));
        return;
    }

    LaunchMode launchMode = LaunchMode::Normal;
    if (mode == QStringLiteral("offline"))
        launchMode = LaunchMode::Offline;
    else if (mode == QStringLiteral("demo"))
        launchMode = LaunchMode::Demo;

    detachLaunchController();
    m_launchInstanceId = instanceId;
    m_launchStatus = tr("Preparing to launch...");
    m_launchDetails.clear();
    m_launchProgress = -1;
    m_launchBusy = true;
    m_launchCanAbort = false;
    emit launchInfoChanged();

    if (!APPLICATION->launch(instance, launchMode)) {
        resetLaunchState();
        notifyError(tr("Cannot launch instance"), tr("The launcher could not start \"%1\".").arg(instance->name()));
        return;
    }

    setSelectedInstanceId(instanceId);
    attachLaunchController(instanceId);
}

void LauncherBridge::attachLaunchController(const QString& instanceId)
{
    auto* controller = APPLICATION->controllerForInstance(instanceId);
    auto* instance = findInstance(instanceId);

    if (controller) {
        m_launchConnections << connect(controller, &Task::started, this, [this] {
            m_launchStatus = tr("Starting...");
            emit launchInfoChanged();
        });
        m_launchConnections << connect(controller, &Task::status, this, [this](const QString& status) {
            if (status.isEmpty())
                return;
            m_launchStatus = status;
            emit launchInfoChanged();
        });
        m_launchConnections << connect(controller, &Task::details, this, [this](const QString& details) {
            m_launchDetails = details;
            emit launchInfoChanged();
        });
        m_launchConnections << connect(controller, &Task::progress, this, [this](qint64 current, qint64 total) {
            m_launchProgress = total > 0 ? qBound(0.0, static_cast<double>(current) / static_cast<double>(total), 1.0) : -1.0;
            emit launchInfoChanged();
        });
        m_launchConnections << connect(controller, &Task::abortStatusChanged, this, [this](bool canAbort) {
            m_launchCanAbort = canAbort;
            emit launchInfoChanged();
        });
        m_launchConnections << connect(controller, &Task::failed, this, [this](const QString& reason) {
            m_launchStatus = tr("Launch failed");
            m_launchDetails = reason;
            m_launchBusy = false;
            m_launchCanAbort = false;
            emit launchInfoChanged();
            notifyError(tr("Launch failed"), reason);
        });
        m_launchConnections << connect(controller, &Task::aborted, this, [this] {
            m_launchStatus = tr("Launch cancelled");
            m_launchBusy = false;
            m_launchCanAbort = false;
            emit launchInfoChanged();
        });
        m_launchConnections << connect(controller, &Task::finished, this, [this, instanceId] {
            if (m_launchInstanceId == instanceId) {
                m_launchBusy = false;
                m_launchProgress = -1;
                m_launchCanAbort = false;
                if (m_launchStatus != tr("Launch failed") && m_launchStatus != tr("Launch cancelled"))
                    m_launchStatus = tr("Game closed");
                emit launchInfoChanged();
                QTimer::singleShot(6000, this, [this, instanceId] {
                    if (m_launchInstanceId == instanceId && !m_launchBusy)
                        resetLaunchState();
                });
            }
        });
        m_launchCanAbort = controller->canAbort();
    }

    if (instance) {
        m_launchConnections << connect(instance, &BaseInstance::runningStatusChanged, this, [this, instanceId](bool running) {
            if (m_launchInstanceId != instanceId)
                return;
            m_launchBusy = false;
            m_launchProgress = -1;
            m_launchStatus = running ? tr("Playing") : tr("Game closed");
            m_launchCanAbort = running;
            emit launchInfoChanged();
        });
    }

    emit launchInfoChanged();
}

void LauncherBridge::detachLaunchController()
{
    for (const auto& connection : m_launchConnections)
        disconnect(connection);
    m_launchConnections.clear();
}

void LauncherBridge::resetLaunchState()
{
    detachLaunchController();
    m_launchInstanceId.clear();
    m_launchStatus.clear();
    m_launchDetails.clear();
    m_launchProgress = -1;
    m_launchBusy = false;
    m_launchCanAbort = false;
    emit launchInfoChanged();
}

void LauncherBridge::stop(const QString& instanceId)
{
    auto* instance = findInstance(instanceId);
    if (!instance || !instance->isRunning()) {
        // The game may still be preparing; ask the controller to abort.
        if (auto* controller = APPLICATION->controllerForInstance(instanceId)) {
            controller->abort();
            return;
        }
        return;
    }

    if (APPLICATION->kill(instance)) {
        m_launchStatus = tr("Stopping...");
        m_launchBusy = true;
        emit launchInfoChanged();
    }
}

void LauncherBridge::refreshInstances()
{
    APPLICATION->instances()->loadList();
    emit canUndoDeleteChanged();
}

void LauncherBridge::beginNewInstanceImport(const QString& source)
{
    auto* controller = newInstance();
    controller->reset();
    controller->setMode(QStringLiteral("import"));
    if (!source.isEmpty())
        controller->setImportSource(source);
    controller->load();
    emit newInstanceRequested();
}

void LauncherBridge::createInstance()
{
    beginNewInstance();
}

void LauncherBridge::beginNewInstance()
{
    auto* controller = newInstance();
    controller->reset();
    controller->load();
    emit newInstanceRequested();
}

bool LauncherBridge::commitNewInstance()
{
    auto* controller = newInstance();

    if (!controller->canCreate()) {
        if (controller->mode() == QStringLiteral("modpack")) {
            notifyError(tr("Modpack is incomplete"),
                        tr("Select a modpack version and enter an instance name first."));
        } else if (controller->mode() == QStringLiteral("import")) {
            notifyError(tr("Import is incomplete"),
                        tr("Choose a .zip or .mrpack file or enter a direct link and an instance name first."));
        } else {
            notifyError(tr("Instance is incomplete"),
                        tr("Choose a Minecraft version, a name and (if selected) a mod loader version first."));
        }
        return false;
    }

    InstanceTask* creationTask = controller->createTask();
    if (!creationTask) {
        notifyError(tr("Could not create the instance"), tr("The selected versions are no longer available. Refresh the list and try again."));
        return false;
    }

    if (!QDir(controller->targetDir()).exists()) {
        notifyError(tr("Instance folder is unavailable"),
                    tr("The folder \"%1\" does not exist. Pick another folder and try again.").arg(controller->targetDir()));
        return false;
    }

    APPLICATION->settings()->set("LastUsedGroupForNewInstance", controller->group());
    APPLICATION->settings()->set("LastUsedInstDirForNewInstance", controller->targetDir());

    runInstanceTask(APPLICATION->instances()->wrapInstanceTask(creationTask), tr("Creating instance..."));
    return true;
}

void LauncherBridge::importInstance()
{
    beginNewInstanceImport();
}

void LauncherBridge::importUrl(const QString& url)
{
    if (url.trimmed().isEmpty())
        return;

    QUrl parsed = QUrl::fromUserInput(url.trimmed());
    beginNewInstanceImport(parsed.isLocalFile() ? parsed.toLocalFile() : parsed.toString());
}

void LauncherBridge::runInstanceTask(Task* task, const QString& label)
{
    if (!task)
        return;

    if (m_operationBusy) {
        task->deleteLater();
        emit toastRequested(tr("Please wait for the current operation to finish."));
        return;
    }

    m_operationTask = task;
    m_operationBusy = true;
    m_operationStatus = label;
    m_operationProgress = -1;
    emit operationChanged();

    m_operationConnections << connect(task, &Task::status, this, [this](const QString& status) {
        if (status.isEmpty())
            return;
        m_operationStatus = status;
        emit operationChanged();
    });
    m_operationConnections << connect(task, &Task::progress, this, [this](qint64 current, qint64 total) {
        m_operationProgress = total > 0 ? qBound(0.0, static_cast<double>(current) / static_cast<double>(total), 1.0) : -1.0;
        emit operationChanged();
    });
    m_operationConnections << connect(task, &Task::failed, this, [this, label](const QString& reason) {
        m_operationStatus = label;
        emit operationChanged();
        notifyError(tr("Operation failed"), reason);
    });
    m_operationConnections << connect(task, &Task::finished, this, [this, task] {
        const bool success = task->wasSuccessful();
        for (const auto& connection : m_operationConnections)
            disconnect(connection);
        m_operationConnections.clear();
        m_operationBusy = false;
        m_operationStatus.clear();
        m_operationProgress = -1;
        m_operationTask = nullptr;
        task->deleteLater();
        emit operationChanged();
        if (success)
            emit toastRequested(tr("Done"));
        refreshInstances();
    });

    QMetaObject::invokeMethod(task, &Task::start, Qt::QueuedConnection);
}

void LauncherBridge::editInstance(const QString& instanceId)
{
    if (auto* instance = findInstance(instanceId)) {
        if (instance->canEdit())
            APPLICATION->showInstanceWindow(instance);
        else
            notifyError(tr("Cannot edit instance"), tr("\"%1\" is broken or too old to edit.").arg(instance->name()));
    }
}

void LauncherBridge::openInstanceConsole(const QString& instanceId)
{
    if (auto* instance = findInstance(instanceId))
        APPLICATION->showInstanceWindow(instance, "console");
}

void LauncherBridge::openInstanceFolder(const QString& instanceId)
{
    if (auto* instance = findInstance(instanceId))
        DesktopServices::openPath(instance->instanceRoot());
}

void LauncherBridge::openMinecraftFolder(const QString& instanceId)
{
    if (auto* instance = findInstance(instanceId))
        DesktopServices::openPath(instance->gameRoot(), true);
}

void LauncherBridge::renameInstance(const QString& instanceId, const QString& name)
{
    auto* instance = findInstance(instanceId);
    if (!instance)
        return;

    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        notifyError(tr("Invalid name"), tr("The instance name cannot be empty."));
        return;
    }
    if (instance->name() == trimmed)
        return;

    const auto oldName = instance->name();
    const auto oldId = instance->id();
    instance->setName(trimmed);
    instance->saveNow();
    const auto newRoot = askToUpdateInstanceDirName(instance, oldName, trimmed, m_parentWidget);
    if (!newRoot.isEmpty()) {
        auto* instances = APPLICATION->instances();
        const auto newId = QFileInfo(newRoot).fileName();
        const auto group = instances->getInstanceGroup(oldId);
        const bool selected = m_selectedInstanceId == oldId;
        if (!group.isEmpty())
            instances->setInstanceGroup(oldId, {});
        instances->loadList();
        if (!group.isEmpty())
            instances->setInstanceGroup(newId, group);
        if (selected)
            setSelectedInstanceId(newId);
    }
    emit toastRequested(tr("Instance renamed to \"%1\"").arg(trimmed));
}

void LauncherBridge::setInstanceIcon(const QString& instanceId, const QString& iconKey)
{
    auto* instance = findInstance(instanceId);
    if (!instance || iconKey.isEmpty())
        return;
    if (instance->iconKey() == iconKey)
        return;
    instance->setIconKey(iconKey);
    emit iconRevisionChanged();
    emit toastRequested(tr("Instance icon updated"));
}

void LauncherBridge::createShortcut(const QString& instanceId)
{
    if (auto* instance = findInstance(instanceId)) {
        CreateShortcutDialog dialog(instance, m_parentWidget);
        dialog.exec();
    }
}

QVariantMap LauncherBridge::instanceCopyInfo(const QString& instanceId) const
{
    QVariantMap info;
    auto* instance = findInstance(instanceId);
    if (!instance)
        return info;

    const auto fsType = FS::statFS(instance->instanceRoot()).fsType;
    info.insert(QStringLiteral("instanceId"), instance->id());
    info.insert(QStringLiteral("name"), instance->name());
    info.insert(QStringLiteral("group"), APPLICATION->instances()->getInstanceGroup(instance->id()));
    info.insert(QStringLiteral("iconKey"), instance->iconKey());
    info.insert(QStringLiteral("canClone"), FS::canCloneOnFS(fsType));
    info.insert(QStringLiteral("canLink"), FS::canLinkOnFS(fsType));
    info.insert(QStringLiteral("filesystem"), FS::getFilesystemTypeName(fsType));
    return info;
}

bool LauncherBridge::copyInstanceWithOptions(const QString& instanceId, const QString& name, const QString& group,
                                             const QString& iconKey, const QVariantMap& options)
{
    auto* instance = findInstance(instanceId);
    if (!instance)
        return false;

    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        notifyError(tr("Invalid name"), tr("The instance name cannot be empty."));
        return false;
    }

    const auto fsType = FS::statFS(instance->instanceRoot()).fsType;
    const bool canClone = FS::canCloneOnFS(fsType);
    const bool canLink = FS::canLinkOnFS(fsType);
    const bool useClone = options.value(QStringLiteral("useClone"), false).toBool() && canClone;
    const bool useSymLinks = !useClone && options.value(QStringLiteral("useSymLinks"), false).toBool() && canLink;
    const bool useHardLinks = !useClone && !useSymLinks &&
                              options.value(QStringLiteral("useHardLinks"), false).toBool() && canLink;
    const bool linksInUse = useSymLinks || useHardLinks;

    InstanceCopyPrefs prefs;
    prefs.enableCopySaves(options.value(QStringLiteral("copySaves"), true).toBool());
    prefs.enableKeepPlaytime(options.value(QStringLiteral("keepPlaytime"), true).toBool());
    prefs.enableCopyGameOptions(options.value(QStringLiteral("copyGameOptions"), true).toBool());
    prefs.enableCopyResourcePacks(options.value(QStringLiteral("copyResourcePacks"), true).toBool());
    prefs.enableCopyShaderPacks(options.value(QStringLiteral("copyShaderPacks"), true).toBool());
    prefs.enableCopyServers(options.value(QStringLiteral("copyServers"), true).toBool());
    prefs.enableCopyMods(options.value(QStringLiteral("copyMods"), true).toBool());
    prefs.enableCopyScreenshots(options.value(QStringLiteral("copyScreenshots"), true).toBool());
    prefs.enableUseClone(useClone);
    prefs.enableUseSymLinks(useSymLinks);
    prefs.enableUseHardLinks(useHardLinks);
    prefs.enableLinkRecursively(useSymLinks && options.value(QStringLiteral("linkRecursively"), false).toBool());
    prefs.enableDontLinkSaves(linksInUse && options.value(QStringLiteral("dontLinkSaves"), false).toBool());

    auto* copyTask = new InstanceCopyTask(instance, prefs);
    copyTask->setName(trimmed);
    copyTask->setGroup(group.trimmed());
    copyTask->setIcon(iconKey.isEmpty() ? instance->iconKey() : iconKey);
    runInstanceTask(APPLICATION->instances()->wrapInstanceTask(copyTask), tr("Copying instance..."));
    return true;
}

void LauncherBridge::deleteInstance(const QString& instanceId)
{
    auto* instance = findInstance(instanceId);
    if (!instance)
        return;

    if (instance->isRunning()) {
        notifyError(tr("Cannot delete a running instance"), tr("Stop \"%1\" before deleting it.").arg(instance->name()));
        return;
    }

    const QString name = instance->name();
    if (APPLICATION->instanceInUse(instanceId)) {
        notifyError(tr("Instance in use"), tr("Close the instance window and finish any launch before deleting \"%1\".").arg(name));
        return;
    }
    if (!checkLinkedInstances(instanceId, m_parentWidget, tr("Deleting")) || findInstance(instanceId) != instance ||
        instance->isRunning() || APPLICATION->instanceInUse(instanceId))
        return;
    if (APPLICATION->instances()->trashInstance(instanceId)) {
        if (m_selectedInstanceId == instanceId)
            setSelectedInstanceId(QString());
        emit instanceDeleted(name);
        emit canUndoDeleteChanged();
    } else {
        notifyError(tr("Could not move instance to trash"), tr("Check the permissions for \"%1\" and try again.").arg(name));
    }
}

void LauncherBridge::undoDelete()
{
    if (APPLICATION->instances()->undoTrashInstance()) {
        emit toastRequested(tr("Instance restored"));
        emit canUndoDeleteChanged();
    } else {
        emit toastRequested(tr("Nothing to undo"));
    }
}

void LauncherBridge::clearLaunchInfo()
{
    if (m_launchBusy)
        return;
    resetLaunchState();
}

void LauncherBridge::cancelOperation()
{
    if (m_operationTask && m_operationTask->canAbort())
        m_operationTask->abort();
}

void LauncherBridge::manageAccounts()
{
    // The account manager now lives in QML; the global settings overlay opens
    // the same AccountsPage, where sign-in and management actions are available.
    APPLICATION->ShowGlobalSettings(m_parentWidget, QStringLiteral("accounts"));
}

void LauncherBridge::addOfflineAccount(const QString& name)
{
    m_accountController->addOfflineAccount(name);
}

void LauncherBridge::setDefaultAccount(const QString& internalId)
{
    m_accountController->setDefaultAccount(internalId);
}

void LauncherBridge::refreshAccount(const QString& internalId)
{
    m_accountController->refreshAccount(internalId);
}

void LauncherBridge::openGlobalSettings(const QString& page)
{
    APPLICATION->requestGlobalSettings(page);
}

void LauncherBridge::showGlobalSettings(const QString& page)
{
    emit globalSettingsRequested(page);
}

void LauncherBridge::openLauncherFolder(const QString& which)
{
    auto* settings = APPLICATION->settings();
    QString path;
    if (which == QStringLiteral("root"))
        path = QDir::currentPath();
    else if (which == QStringLiteral("instances"))
        path = settings->get("InstanceDir").toString();
    else if (which == QStringLiteral("mods"))
        path = settings->get("CentralModsDir").toString();
    else if (which == QStringLiteral("icons"))
        path = settings->get("IconsDir").toString();
    else if (which == QStringLiteral("java"))
        path = settings->get("JavaDir").toString();
    else if (which == QStringLiteral("skins"))
        path = settings->get("SkinsDir").toString();
    else if (which == QStringLiteral("logs"))
        path = QStringLiteral("logs");
    else
        return;

    DesktopServices::openPath(path, true);
}

void LauncherBridge::showLauncherLogWindow()
{
    APPLICATION->showLogWindow();
}

QString LauncherBridge::launcherLogTail(int maxLines) const
{
    const QString path = QDir(QStringLiteral("logs")).filePath(QStringLiteral("%1-0.log").arg(BuildConfig.LAUNCHER_NAME));
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return tr("No launcher log is available yet.");

    const QByteArray data = file.read(2 * 1024 * 1024);
    file.close();

    QStringList lines = QString::fromUtf8(data).split(QLatin1Char('\n'));
    if (maxLines > 0 && lines.size() > maxLines)
        lines = lines.mid(lines.size() - maxLines);
    return lines.join(QLatin1Char('\n'));
}

void LauncherBridge::openUrl(const QString& url)
{
    DesktopServices::openUrl(QUrl(url));
}

void LauncherBridge::copyToClipboard(const QString& text)
{
    QGuiApplication::clipboard()->setText(text);
    emit toastRequested(tr("Copied to clipboard"));
}

void LauncherBridge::copyLauncherLog()
{
    GuiUtil::setClipboardText(launcherLogTail(0));
    emit toastRequested(tr("Log copied to the clipboard"));
}

void LauncherBridge::uploadLauncherLog()
{
    const auto result = GuiUtil::uploadPaste(tr("Launcher Log"), launcherLogTail(0), m_parentWidget);
    if (result) {
        if (result->has_value())
            emit toastRequested(tr("Log shared"));
    } else if (!result.error().isEmpty()) {
        qWarning() << "Log upload failed:" << result.error();
    }
}

void LauncherBridge::checkForUpdates()
{
    if (APPLICATION->updaterEnabled() && APPLICATION->updater()) {
        APPLICATION->triggerUpdateCheck();
        return;
    }

    // Unpackaged builds can check releases even without a platform-specific installer.
    const QUrl repository(BuildConfig.UPDATER_GITHUB_REPO);
    if (repository.host() != "github.com" || repository.path().isEmpty()) {
        notifyError(tr("Updates unavailable"), tr("This build has no release repository configured."));
        return;
    }
    const auto path = repository.adjusted(QUrl::StripTrailingSlash).path();
    const auto title = tr("Launcher updates");
    auto job = makeShared<NetJob>(tr("Check for launcher updates"), APPLICATION->network());
    auto [request, response] = Net::ApiRequest::makeByteArray(QUrl("https://api.github.com/repos" + path + "/releases/latest"));
    job->addNetAction(request);
    if (!QmlPromptDialog::runTask(m_parentWidget, job.get(), tr("Checking for updates…"), tr("Cancel"))) {
        if (job->getState() == Task::State::Failed)
            QmlPromptDialog::information(m_parentWidget, title, tr("Could not check for updates.\n\n%1").arg(job->failReason()));
        return;
    }
    const auto tag = QJsonDocument::fromJson(*response).object().value("tag_name").toString();
    static const QRegularExpression releaseTag(QStringLiteral("^v?(\\d+\\.\\d+(?:\\.\\d+)?)$"), QRegularExpression::CaseInsensitiveOption);
    const auto latest = QVersionNumber::fromString(releaseTag.match(tag).captured(1));
    if (latest.isNull()) {
        QmlPromptDialog::information(m_parentWidget, title, tr("Could not determine the latest release version."));
        return;
    }
    const auto current = QVersionNumber::fromString(BuildConfig.versionString()).normalized();
    if (latest.normalized() <= current) {
        QmlPromptDialog::information(m_parentWidget, title, tr("No newer stable version is available.\n\nInstalled: %1").arg(launcherVersion()));
        return;
    }
    if (QmlPromptDialog::confirm(m_parentWidget, title,
                                 tr("SpikyMC %1 is available.\n\nInstalled: %2").arg(latest.toString(), launcherVersion()),
                                 tr("Open release page"), tr("Later")))
        QDesktopServices::openUrl(QUrl("https://github.com" + path + "/releases/latest"));
}

QString LauncherBridge::formatPlaytime(qint64 seconds) const
{
    if (seconds <= 0)
        return tr("Never played");
    return Time::prettifyDuration(seconds, APPLICATION->settings()->get("ShowGameTimeWithoutDays").toBool());
}

QString LauncherBridge::formatLastPlayed(qint64 epochMs) const
{
    if (epochMs <= 0)
        return tr("Never");

    const QDateTime played = QDateTime::fromMSecsSinceEpoch(epochMs);
    const QDate today = QDate::currentDate();
    const int days = played.date().daysTo(today);

    if (days == 0)
        return tr("Today at %1").arg(QLocale().toString(played.time(), QLocale::ShortFormat));
    if (days == 1)
        return tr("Yesterday");
    if (days > 1 && days < 7)
        return QLocale().toString(played.date(), QStringLiteral("dddd"));
    return QLocale().toString(played.date(), QLocale::ShortFormat);
}

QVariantMap LauncherBridge::instanceInfo(const QString& instanceId) const
{
    QVariantMap info;
    auto* instance = findInstance(instanceId);
    if (!instance)
        return info;

    // Builds the description first: it makes sure the pack profile has been
    // read from disk, so the version and loader below are not "unknown".
    const QString description = instance->getStatusbarDescription();

    QString loader = QStringLiteral("Vanilla");
    QString mcVersion = QStringLiteral("unknown");
    if (auto* profile = instance->getPackProfile()) {
        mcVersion = profile->getComponentVersion("net.minecraft");
        if (mcVersion.isEmpty())
            mcVersion = QStringLiteral("unknown");
        if (instance->isHorizon())
            loader = QStringLiteral("Horizon");
        else if (!profile->getComponentVersion("org.quiltmc.quilt-loader").isEmpty())
            loader = QStringLiteral("Quilt");
        else if (!profile->getComponentVersion("net.fabricmc.fabric-loader").isEmpty())
            loader = QStringLiteral("Fabric");
        else if (!profile->getComponentVersion("net.neoforged").isEmpty())
            loader = QStringLiteral("NeoForge");
        else if (!profile->getComponentVersion("net.minecraftforge").isEmpty())
            loader = QStringLiteral("Forge");
    }

    info.insert(QStringLiteral("id"), instance->id());
    info.insert(QStringLiteral("name"), instance->name());
    info.insert(QStringLiteral("group"), APPLICATION->instances()->getInstanceGroup(instance->id()));
    info.insert(QStringLiteral("version"), mcVersion);
    info.insert(QStringLiteral("loader"), loader);
    info.insert(QStringLiteral("iconKey"), instance->iconKey());
    info.insert(QStringLiteral("running"), instance->isRunning());
    info.insert(QStringLiteral("canLaunch"), instance->canLaunch());
    info.insert(QStringLiteral("broken"), instance->hasVersionBroken());
    info.insert(QStringLiteral("description"), description);
    info.insert(QStringLiteral("lastPlayed"), instance->lastLaunch());
    info.insert(QStringLiteral("playtime"), static_cast<qlonglong>(instance->totalTimePlayed()));
    info.insert(QStringLiteral("root"), instance->instanceRoot());
    info.insert(QStringLiteral("gameRoot"), instance->gameRoot());
    return info;
}

void LauncherBridge::notifyError(const QString& title, const QString& message)
{
    emit errorOccurred(title, message);
}

void LauncherBridge::onGlobalSettingsApplied()
{
    applyTheme();
    emit settingsChanged();
    emit accountsChanged();
    refreshInstances();
}
