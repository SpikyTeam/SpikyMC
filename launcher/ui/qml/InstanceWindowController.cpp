// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 */

#include "InstanceWindowController.h"

#include <QClipboard>
#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocale>
#include <QTimer>

#include "ResourceBrowserController.h"
#include "ui/GuiUtil.h"
#include "ui/dialogs/ExportToModListDialog.h"

#include "Application.h"
#include "DesktopServices.h"
#include "FileSystem.h"
#include "InstanceList.h"
#include "LaunchController.h"
#include "LaunchMode.h"
#include "MMCTime.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "minecraft/WorldList.h"
#include "minecraft/launch/MinecraftTarget.h"
#include "minecraft/mod/DataPackFolderModel.h"
#include "minecraft/mod/ModFolderModel.h"
#include "minecraft/mod/ResourceFolderModel.h"
#include "minecraft/mod/ResourcePackFolderModel.h"
#include "minecraft/mod/ShaderPackFolderModel.h"
#include "net/Mode.h"
#include "settings/SettingsObject.h"
#include "tasks/Task.h"

InstanceWindowController::InstanceWindowController(MinecraftInstance* instance, QWidget* window, QObject* parent)
    : QObject(parent), m_instance(instance), m_window(window)
{
    // The log model stays ready so output is captured even when the Log page
    // has not been opened yet.  Folder and world models are created on first
    // access by the lazily loaded pages.
    m_log = new InstanceLogModel(instance, this);
    m_logView = new QSortFilterProxyModel(this);
    m_logView->setSourceModel(m_log);
    m_logView->setFilterRole(InstanceLogModel::TextRole);
    m_logView->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_logView->setDynamicSortFilter(true);

    connect(instance, &BaseInstance::propertiesChanged, this, &InstanceWindowController::refreshInfo);
    connect(instance, &BaseInstance::statusChanged, this, [this] { emit infoChanged(); });
    connect(instance, &BaseInstance::profilerChanged, this, [this] { emit infoChanged(); });
    connect(instance, &BaseInstance::runningStatusChanged, this, [this](bool running) {
        emit runningChanged();
        if (!running && m_launching && !m_canAbort && m_restartQueued) {
            m_restartQueued = false;
            QTimer::singleShot(1500, this, [this] { launch(); });
        }
        emit launchChanged();
    });
    connect(instance, &BaseInstance::launchTaskChanged, this, [this](LaunchTask* task) { m_log->attachTask(task); });
    m_log->attachTask(instance->getLaunchTask());

    refreshInfo();

    if (APPLICATION->controllerForInstance(instance->id()))
        attachLaunchController();
}

QString InstanceWindowController::instanceId() const
{
    return m_instance ? m_instance->id() : QString();
}

QString InstanceWindowController::name() const
{
    return m_instance ? m_instance->name() : QString();
}

QString InstanceWindowController::iconKey() const
{
    return m_instance ? m_instance->iconKey() : QString();
}

QString InstanceWindowController::group() const
{
    return m_instance ? APPLICATION->instances()->getInstanceGroup(m_instance->id()) : QString();
}

bool InstanceWindowController::running() const
{
    return m_instance && m_instance->isRunning();
}

bool InstanceWindowController::canLaunch() const
{
    return m_instance && m_instance->canLaunch();
}

bool InstanceWindowController::broken() const
{
    return m_instance && m_instance->hasVersionBroken();
}

QString InstanceWindowController::playtimeText() const
{
    if (!m_instance || m_instance->totalTimePlayed() <= 0)
        return tr("Never played");
    return Time::prettifyDuration(m_instance->totalTimePlayed(), APPLICATION->settings()->get("ShowGameTimeWithoutDays").toBool());
}

QString InstanceWindowController::lastPlayedText() const
{
    if (!m_instance || m_instance->lastLaunch() <= 0)
        return tr("Never");

    const QDateTime played = QDateTime::fromMSecsSinceEpoch(m_instance->lastLaunch());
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

QString InstanceWindowController::runStatus() const
{
    if (m_launching && !m_launchStatus.isEmpty())
        return m_launchStatus;
    if (running())
        return tr("Game is running");
    if (broken())
        return tr("This instance is broken");
    return tr("Ready to play");
}

bool InstanceWindowController::canAbort() const
{
    return m_canAbort;
}

QString InstanceWindowController::notes() const
{
    return m_instance ? m_instance->notes() : QString();
}

QString InstanceWindowController::instanceRoot() const
{
    return m_instance ? m_instance->instanceRoot() : QString();
}

QString InstanceWindowController::gameRoot() const
{
    return m_instance ? m_instance->gameRoot() : QString();
}

ResourceListModel* InstanceWindowController::mods()
{
    if (!m_mods && m_instance)
        m_mods = makeResourceModel(QStringLiteral("mods"), m_instance->loaderModList());
    return m_mods;
}

ResourceListModel* InstanceWindowController::resourcePacks()
{
    if (!m_resourcePacks && m_instance)
        m_resourcePacks = makeResourceModel(QStringLiteral("resourcepacks"), m_instance->resourcePackList());
    return m_resourcePacks;
}

ResourceListModel* InstanceWindowController::shaderPacks()
{
    if (!m_shaderPacks && m_instance)
        m_shaderPacks = makeResourceModel(QStringLiteral("shaderpacks"), m_instance->shaderPackList());
    return m_shaderPacks;
}

ResourceListModel* InstanceWindowController::dataPacks()
{
    if (!m_dataPacks && m_instance) {
        if (auto* dataPacks = m_instance->dataPackList())
            m_dataPacks = makeResourceModel(QStringLiteral("datapacks"), dataPacks);
    }
    return m_dataPacks;
}

WorldListModel* InstanceWindowController::worlds()
{
    if (!m_worlds && m_instance) {
        if (auto* worldList = m_instance->worldList()) {
            worldList->startWatching();
            m_worlds = new WorldListModel(worldList, this);
            connect(m_worlds, &WorldListModel::operationFailed, this,
                    [this](const QString& reason) { emit errorOccurred(tr("World operation failed"), reason); });
            connect(m_worlds, &WorldListModel::operationFinished, this,
                    [this](const QString& message) { emit toastRequested(message); });
        }
    }
    return m_worlds;
}

ServerListModel* InstanceWindowController::servers()
{
    if (!m_servers && m_instance) {
        m_servers = new ServerListModel(FS::PathCombine(m_instance->gameRoot(), QStringLiteral("servers.dat")), this);
        connect(m_servers, &ServerListModel::operationFailed, this,
                [this](const QString& reason) { emit errorOccurred(tr("Cannot save server list"), reason); });
    }
    return m_servers;
}

ScreenshotListModel* InstanceWindowController::screenshots()
{
    if (!m_screenshots && m_instance)
        m_screenshots = new ScreenshotListModel(FS::PathCombine(m_instance->gameRoot(), QStringLiteral("screenshots")), this);
    return m_screenshots;
}

ResourceBrowserController* InstanceWindowController::resourceBrowser()
{
    if (!m_resourceBrowser && m_instance) {
        m_resourceBrowser = new ResourceBrowserController(m_instance, this);
        connect(m_resourceBrowser, &ResourceBrowserController::toastRequested, this,
                &InstanceWindowController::toastRequested);
        connect(m_resourceBrowser, &ResourceBrowserController::errorOccurred, this,
                &InstanceWindowController::errorOccurred);
        connect(m_resourceBrowser, &ResourceBrowserController::resourcesChanged, this,
                &InstanceWindowController::refreshResources);
        connect(m_resourceBrowser, &ResourceBrowserController::openRequested, this,
                &InstanceWindowController::resourceBrowserRequested);
    }
    return m_resourceBrowser;
}

void InstanceWindowController::launch()
{
    if (!m_instance)
        return;

    if (running()) {
        emit toastRequested(tr("The game is already running."));
        return;
    }
    if (!canLaunch()) {
        emit errorOccurred(tr("Cannot launch instance"),
                           tr("\"%1\" is broken or incomplete. Repair it in the instance settings.").arg(name()));
        return;
    }

    setLaunchState(true, tr("Preparing to launch…"));
    if (!APPLICATION->launch(m_instance)) {
        setLaunchState(false, QString());
        emit errorOccurred(tr("Cannot launch instance"), tr("The launcher could not start \"%1\".").arg(name()));
        return;
    }
    attachLaunchController();
}

void InstanceWindowController::stop()
{
    if (!m_instance)
        return;

    if (APPLICATION->kill(m_instance)) {
        setLaunchState(true, tr("Stopping…"));
        m_canAbort = false;
        emit launchChanged();
    } else {
        emit toastRequested(tr("The game is not running."));
    }
}

void InstanceWindowController::restart()
{
    if (!m_instance)
        return;

    if (running() || APPLICATION->controllerForInstance(m_instance->id())) {
        m_restartQueued = true;
        stop();
    } else {
        launch();
    }
}

void InstanceWindowController::openFolder()
{
    if (m_instance)
        DesktopServices::openPath(m_instance->instanceRoot());
}

void InstanceWindowController::openMinecraftFolder()
{
    if (m_instance)
        DesktopServices::openPath(m_instance->gameRoot(), true);
}

void InstanceWindowController::openLogsFolder()
{
    if (m_instance)
        DesktopServices::openPath(FS::PathCombine(m_instance->gameRoot(), QStringLiteral("logs")), true);
}

void InstanceWindowController::openScreenshotsFolder()
{
    if (m_instance)
        DesktopServices::openPath(FS::PathCombine(m_instance->gameRoot(), QStringLiteral("screenshots")), true);
}

void InstanceWindowController::copyLog()
{
    GuiUtil::setClipboardText(m_log->toPlainText());
    emit toastRequested(tr("Log copied to the clipboard"));
}

void InstanceWindowController::uploadLog()
{
    if (!m_log)
        return;
    const auto result = GuiUtil::uploadPaste(tr("Minecraft Log"), m_log->toPlainText(), m_window);
    if (result) {
        if (result->has_value())
            emit toastRequested(tr("Log shared"));
    } else if (!result.error().isEmpty()) {
        qWarning() << "Log upload failed:" << result.error();
    }
}

void InstanceWindowController::clearLog()
{
    m_log->clear();
}

void InstanceWindowController::setLogFilter(const QString& filter)
{
    m_logView->setFilterFixedString(filter.trimmed());
}

void InstanceWindowController::saveNotes(const QString& notes)
{
    if (!m_instance || m_instance->notes() == notes)
        return;
    m_instance->setNotes(notes);
    emit notesChanged();
}

void InstanceWindowController::refreshResources()
{
    // Only refresh models that have already been created; unvisited pages
    // load fresh data when they are opened for the first time.
    if (m_mods)
        m_mods->refresh();
    if (m_resourcePacks)
        m_resourcePacks->refresh();
    if (m_shaderPacks)
        m_shaderPacks->refresh();
    if (m_dataPacks)
        m_dataPacks->refresh();
}

void InstanceWindowController::exportModList(const QStringList& selectedFiles)
{
    auto* modsModel = mods();
    if (!m_instance || !modsModel || !modsModel->rowCount())
        return;
    auto* folder = m_instance->loaderModList();
    const QSet<QString> selected(selectedFiles.begin(), selectedFiles.end());
    QList<Resource::Ptr> mods;
    for (int i = 0; i < modsModel->rowCount(); ++i) {
        const auto source = modsModel->mapToSource(modsModel->index(i, 0));
        if (source.isValid() && (selected.isEmpty() || selected.contains(folder->at(source.row()).fileinfo().fileName())))
            mods.append(folder->resourceAt(source.row()));
    }
    if (!selected.isEmpty() && mods.size() != selected.size()) {
        emit errorOccurred(tr("Mod list changed"), tr("Refresh the list and select the mods again."));
        return;
    }
    ExportToModListDialog dialog(name(), std::move(mods), m_window);
    dialog.exec();
}

void InstanceWindowController::installResource(const QString& kind)
{
    if (kind == QStringLiteral("mods")) {
        if (auto* model = mods())
            model->installFromDisk();
    } else if (kind == QStringLiteral("resourcepacks")) {
        if (auto* model = resourcePacks())
            model->installFromDisk();
    } else if (kind == QStringLiteral("shaderpacks")) {
        if (auto* model = shaderPacks())
            model->installFromDisk();
    } else if (kind == QStringLiteral("datapacks")) {
        if (auto* model = dataPacks())
            model->installFromDisk();
    }
}

void InstanceWindowController::openResourceBrowser(const QString& kind)
{
    if (auto* browser = resourceBrowser())
        browser->openFor(kind);
}

void InstanceWindowController::joinServer(int row)
{
    if (!m_instance)
        return;

    auto* serversModel = servers();
    if (!serversModel)
        return;

    const QString address = serversModel->addressAt(row);
    if (address.isEmpty())
        return;

    if (running()) {
        emit toastRequested(tr("The game is already running."));
        return;
    }
    if (!canLaunch()) {
        emit errorOccurred(tr("Cannot launch instance"), tr("\"%1\" is broken or incomplete.").arg(name()));
        return;
    }

    auto target = std::make_shared<MinecraftTarget>(MinecraftTarget::parse(address, false));
    setLaunchState(true, tr("Joining %1…").arg(address));
    if (!APPLICATION->launch(m_instance, LaunchMode::Normal, std::move(target))) {
        setLaunchState(false, QString());
        emit errorOccurred(tr("Cannot launch instance"), tr("The launcher could not start \"%1\".").arg(name()));
        return;
    }
    attachLaunchController();
}

void InstanceWindowController::copyText(const QString& text)
{
    QGuiApplication::clipboard()->setText(text);
}

void InstanceWindowController::requestClose()
{
    emit closeRequested();
}

void InstanceWindowController::requestPage(const QString& pageId)
{
    QString page = pageId;
    if (page == QStringLiteral("console") || page == QStringLiteral("logs") || page.isEmpty())
        page = QStringLiteral("log");
    else if (page == QStringLiteral("resource_packs") || page == QStringLiteral("texturepacks"))
        page = QStringLiteral("resourcepacks");
    else if (page == QStringLiteral("shader_packs"))
        page = QStringLiteral("shaderpacks");
    else if (page == QStringLiteral("data_packs"))
        page = QStringLiteral("datapacks");

    m_pendingPage = page;
    emit pageRequested(page);
}

QString InstanceWindowController::takePendingPage()
{
    const QString page = m_pendingPage;
    m_pendingPage.clear();
    return page;
}

void InstanceWindowController::refreshInfo()
{
    if (!m_instance)
        return;

    QString loader = QStringLiteral("Vanilla");
    QString version = QStringLiteral("unknown");
    if (auto* profile = m_instance->getPackProfile()) {
        if (!profile->isLoaded()) {
            if (auto result = profile->reload(Net::Mode::Offline); !result)
                qWarning() << "Failed to load pack profile for" << m_instance->name() << ":" << result.error();
        }
        version = profile->getComponentVersion("net.minecraft");
        if (version.isEmpty())
            version = QStringLiteral("unknown");
        if (m_instance->isHorizon())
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

    m_iconRevision++;

    m_minecraftVersion = version;
    m_loader = loader;
    emit infoChanged();
}

void InstanceWindowController::attachLaunchController()
{
    auto* controller = APPLICATION->controllerForInstance(instanceId());
    if (!controller)
        return;

    detachLaunchController();
    m_launching = true;
    m_launchStatus = tr("Starting…");
    m_launchProgress = -1;
    m_canAbort = controller->canAbort();
    emit launchChanged();

    m_launchConnections << connect(controller, &Task::started, this, [this] {
        m_launchStatus = tr("Starting…");
        emit launchChanged();
    });
    m_launchConnections << connect(controller, &Task::status, this, [this](const QString& status) {
        if (status.isEmpty())
            return;
        m_launchStatus = status;
        emit launchChanged();
    });
    m_launchConnections << connect(controller, &Task::progress, this, [this](qint64 current, qint64 total) {
        m_launchProgress = total > 0 ? qBound(0.0, static_cast<double>(current) / static_cast<double>(total), 1.0) : -1.0;
        emit launchChanged();
    });
    m_launchConnections << connect(controller, &Task::abortStatusChanged, this, [this](bool canAbort) {
        m_canAbort = canAbort;
        emit launchChanged();
    });
    m_launchConnections << connect(controller, &Task::failed, this, [this](const QString& reason) {
        setLaunchState(false, tr("Launch failed"));
        emit errorOccurred(tr("Launch failed"), reason);
        if (m_restartQueued) {
            m_restartQueued = false;
            QTimer::singleShot(1500, this, [this] { launch(); });
        }
    });
    m_launchConnections << connect(controller, &Task::aborted, this, [this] {
        setLaunchState(false, tr("Launch cancelled"));
        if (m_restartQueued) {
            m_restartQueued = false;
            QTimer::singleShot(1500, this, [this] { launch(); });
        }
    });
    m_launchConnections << connect(controller, &Task::finished, this, [this] {
        m_launching = false;
        m_launchProgress = -1;
        m_canAbort = false;
        m_launchStatus = running() ? tr("Playing") : tr("Game closed");
        emit launchChanged();
        emit runningChanged();
        m_log->reload();
    });
}

void InstanceWindowController::detachLaunchController()
{
    for (const auto& connection : m_launchConnections)
        disconnect(connection);
    m_launchConnections.clear();
}

void InstanceWindowController::setLaunchState(bool launching, const QString& status)
{
    m_launching = launching;
    m_launchStatus = status;
    if (!launching)
        m_launchProgress = -1;
    emit launchChanged();
}

ResourceListModel* InstanceWindowController::makeResourceModel(const QString& kind, ResourceFolderModel* folder)
{
    return new ResourceListModel(folder, kind, this);
}
