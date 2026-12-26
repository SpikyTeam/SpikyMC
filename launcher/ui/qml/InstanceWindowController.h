// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Controller behind the Material 3 instance window.
 */

#pragma once

#include <QObject>
#include <QPointer>
#include <QSortFilterProxyModel>
#include <QString>

#include "InstanceLogModel.h"
#include "ResourceBrowserController.h"
#include "ResourceListModel.h"
#include "ScreenshotListModel.h"
#include "ServerListModel.h"
#include "WorldListModel.h"

class LaunchTask;
class MinecraftInstance;
class ResourceFolderModel;
class Task;
class QWidget;

class InstanceWindowController : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString instanceId READ instanceId CONSTANT)
    Q_PROPERTY(QString name READ name NOTIFY infoChanged)
    Q_PROPERTY(QString iconKey READ iconKey NOTIFY infoChanged)
    Q_PROPERTY(int iconRevision READ iconRevision NOTIFY infoChanged)
    Q_PROPERTY(QString minecraftVersion READ minecraftVersion NOTIFY infoChanged)
    Q_PROPERTY(QString loader READ loader NOTIFY infoChanged)
    Q_PROPERTY(QString group READ group NOTIFY infoChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(bool launching READ launching NOTIFY launchChanged)
    Q_PROPERTY(bool canLaunch READ canLaunch NOTIFY infoChanged)
    Q_PROPERTY(bool broken READ broken NOTIFY infoChanged)
    Q_PROPERTY(QString playtimeText READ playtimeText NOTIFY infoChanged)
    Q_PROPERTY(QString lastPlayedText READ lastPlayedText NOTIFY infoChanged)
    Q_PROPERTY(QString runStatus READ runStatus NOTIFY launchChanged)
    Q_PROPERTY(double launchProgress READ launchProgress NOTIFY launchChanged)
    Q_PROPERTY(bool canAbort READ canAbort NOTIFY launchChanged)
    Q_PROPERTY(QString notes READ notes NOTIFY notesChanged)
    Q_PROPERTY(QString instanceRoot READ instanceRoot CONSTANT)
    Q_PROPERTY(QString gameRoot READ gameRoot CONSTANT)

    Q_PROPERTY(InstanceLogModel* log READ log CONSTANT)
    Q_PROPERTY(QSortFilterProxyModel* logView READ logView CONSTANT)
    Q_PROPERTY(ResourceListModel* mods READ mods CONSTANT)
    Q_PROPERTY(ResourceListModel* resourcePacks READ resourcePacks CONSTANT)
    Q_PROPERTY(ResourceListModel* shaderPacks READ shaderPacks CONSTANT)
    Q_PROPERTY(ResourceListModel* dataPacks READ dataPacks CONSTANT)
    Q_PROPERTY(WorldListModel* worlds READ worlds CONSTANT)
    Q_PROPERTY(ServerListModel* servers READ servers CONSTANT)
    Q_PROPERTY(ScreenshotListModel* screenshots READ screenshots CONSTANT)
    Q_PROPERTY(ResourceBrowserController* resourceBrowser READ resourceBrowser CONSTANT)

   public:
    explicit InstanceWindowController(MinecraftInstance* instance, QWidget* window, QObject* parent = nullptr);

    QString instanceId() const;
    QString name() const;
    QString iconKey() const;
    int iconRevision() const { return m_iconRevision; }
    QString minecraftVersion() const { return m_minecraftVersion; }
    QString loader() const { return m_loader; }
    QString group() const;
    bool running() const;
    bool launching() const { return m_launching; }
    bool canLaunch() const;
    bool broken() const;
    QString playtimeText() const;
    QString lastPlayedText() const;
    QString runStatus() const;
    double launchProgress() const { return m_launchProgress; }
    bool canAbort() const;
    QString notes() const;
    QString instanceRoot() const;
    QString gameRoot() const;

    InstanceLogModel* log() const { return m_log; }
    QSortFilterProxyModel* logView() const { return m_logView; }
    ResourceListModel* mods() const { return m_mods; }
    ResourceListModel* resourcePacks() const { return m_resourcePacks; }
    ResourceListModel* shaderPacks() const { return m_shaderPacks; }
    ResourceListModel* dataPacks() const { return m_dataPacks; }
    WorldListModel* worlds() const { return m_worlds; }
    ServerListModel* servers() const { return m_servers; }
    ScreenshotListModel* screenshots() const { return m_screenshots; }
    ResourceBrowserController* resourceBrowser() const { return m_resourceBrowser; }

    Q_INVOKABLE void launch();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void restart();
    Q_INVOKABLE void openFolder();
    Q_INVOKABLE void openMinecraftFolder();
    Q_INVOKABLE void openLogsFolder();
    Q_INVOKABLE void openScreenshotsFolder();
    Q_INVOKABLE void copyLog();
    Q_INVOKABLE void uploadLog();
    Q_INVOKABLE void clearLog();
    Q_INVOKABLE void setLogFilter(const QString& filter);
    Q_INVOKABLE void saveNotes(const QString& notes);
    Q_INVOKABLE void refreshResources();
    Q_INVOKABLE void installResource(const QString& kind);
    Q_INVOKABLE void exportModList(const QStringList& selectedFiles);
    Q_INVOKABLE void openResourceBrowser(const QString& kind);
    Q_INVOKABLE void joinServer(int row);
    Q_INVOKABLE void copyText(const QString& text);
    Q_INVOKABLE void requestClose();

    // Called by the window when Application::showInstanceWindow() asks for a
    // particular page (the legacy id names are accepted as aliases).
    void requestPage(const QString& pageId);
    Q_INVOKABLE QString takePendingPage();
    void refreshInfo();

   signals:
    void infoChanged();
    void runningChanged();
    void launchChanged();
    void notesChanged();
    void pageRequested(const QString& pageId);
    void toastRequested(const QString& message);
    void errorOccurred(const QString& title, const QString& message);
    void closeRequested();

   private:
    void attachLaunchController();
    void detachLaunchController();
    void setLaunchState(bool launching, const QString& status);
    ResourceListModel* makeResourceModel(const QString& kind, ResourceFolderModel* folder);

    MinecraftInstance* m_instance = nullptr;
    QWidget* m_window = nullptr;

    QString m_minecraftVersion;
    QString m_loader;
    int m_iconRevision = 0;

    bool m_launching = false;
    bool m_restartQueued = false;
    QString m_launchStatus;
    double m_launchProgress = -1;
    bool m_canAbort = false;

    InstanceLogModel* m_log = nullptr;
    QSortFilterProxyModel* m_logView = nullptr;
    ResourceListModel* m_mods = nullptr;
    ResourceListModel* m_resourcePacks = nullptr;
    ResourceListModel* m_shaderPacks = nullptr;
    ResourceListModel* m_dataPacks = nullptr;
    WorldListModel* m_worlds = nullptr;
    ServerListModel* m_servers = nullptr;
    ScreenshotListModel* m_screenshots = nullptr;
    ResourceBrowserController* m_resourceBrowser = nullptr;

    QList<QMetaObject::Connection> m_launchConnections;
    QString m_pendingPage;
};
