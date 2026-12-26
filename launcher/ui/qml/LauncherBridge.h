// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Facade between the launcher's C++ core and the Material 3 QML interface.
 */

#pragma once

#include <QList>
#include <QMap>
#include <QMetaObject>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVariant>

#include "InstanceExportController.h"
#include "NewInstanceController.h"

class AccountController;
class AccountListModel;
class GlobalSettingsController;
class IconListModel;
class InstanceFilterModel;
class MinecraftInstance;
class Task;
class QWidget;

class LauncherBridge : public QObject {
    Q_OBJECT

    Q_PROPERTY(InstanceFilterModel* instances READ instances CONSTANT)
    Q_PROPERTY(AccountListModel* accounts READ accounts CONSTANT)
    Q_PROPERTY(AccountController* accountController READ accountController CONSTANT)
    Q_PROPERTY(NewInstanceController* newInstance READ newInstance CONSTANT)
    Q_PROPERTY(GlobalSettingsController* globalSettings READ globalSettings CONSTANT)
    Q_PROPERTY(IconListModel* icons READ icons CONSTANT)
    Q_PROPERTY(InstanceExportController* exportController READ exportController CONSTANT)

    Q_PROPERTY(QString selectedInstanceId READ selectedInstanceId WRITE setSelectedInstanceId NOTIFY selectedInstanceIdChanged)
    Q_PROPERTY(bool updatesAllowed READ updatesAllowed NOTIFY updatesAllowedChanged)
    Q_PROPERTY(bool canUndoDelete READ canUndoDelete NOTIFY canUndoDeleteChanged)
    Q_PROPERTY(int iconRevision READ iconRevision NOTIFY iconRevisionChanged)
    Q_PROPERTY(int instanceRevision READ instanceRevision NOTIFY instanceRevisionChanged)

    Q_PROPERTY(QString themeMode READ themeMode WRITE setThemeMode NOTIFY themeModeChanged)

    Q_PROPERTY(QString launcherName READ launcherName CONSTANT)
    Q_PROPERTY(QString launcherVersion READ launcherVersion CONSTANT)
    Q_PROPERTY(QString launcherDisplayName READ launcherDisplayName CONSTANT)

    Q_PROPERTY(QString launchInstanceId READ launchInstanceId NOTIFY launchInfoChanged)
    Q_PROPERTY(QString launchInstanceName READ launchInstanceName NOTIFY launchInfoChanged)
    Q_PROPERTY(QString launchStatus READ launchStatus NOTIFY launchInfoChanged)
    Q_PROPERTY(QString launchDetails READ launchDetails NOTIFY launchInfoChanged)
    Q_PROPERTY(double launchProgress READ launchProgress NOTIFY launchInfoChanged)
    Q_PROPERTY(bool launchBusy READ launchBusy NOTIFY launchInfoChanged)
    Q_PROPERTY(bool launchCanAbort READ launchCanAbort NOTIFY launchInfoChanged)

    Q_PROPERTY(bool operationBusy READ operationBusy NOTIFY operationChanged)
    Q_PROPERTY(QString operationStatus READ operationStatus NOTIFY operationChanged)
    Q_PROPERTY(double operationProgress READ operationProgress NOTIFY operationChanged)

    Q_PROPERTY(bool hasAccounts READ hasAccounts NOTIFY accountsChanged)
    Q_PROPERTY(QString defaultAccountName READ defaultAccountName NOTIFY accountsChanged)
    Q_PROPERTY(bool defaultAccountHasFace READ defaultAccountHasFace NOTIFY accountsChanged)
    Q_PROPERTY(QString defaultAccountId READ defaultAccountId NOTIFY accountsChanged)
    Q_PROPERTY(QStringList groups READ groups NOTIFY groupsChanged)
    Q_PROPERTY(bool editOnDoubleClick READ editOnDoubleClick WRITE setEditOnDoubleClick NOTIFY settingsChanged)

    Q_PROPERTY(int maxMemory READ maxMemory WRITE setMaxMemory NOTIFY settingsChanged)
    Q_PROPERTY(int minMemory READ minMemory WRITE setMinMemory NOTIFY settingsChanged)
    Q_PROPERTY(int memoryLimit READ memoryLimit NOTIFY settingsChanged)
    Q_PROPERTY(QString jvmArgs READ jvmArgs WRITE setJvmArgs NOTIFY settingsChanged)
    Q_PROPERTY(QString javaPath READ javaPath WRITE setJavaPath NOTIFY settingsChanged)
    Q_PROPERTY(bool showConsole READ showConsole WRITE setShowConsole NOTIFY settingsChanged)
    Q_PROPERTY(bool closeAfterLaunch READ closeAfterLaunch WRITE setCloseAfterLaunch NOTIFY settingsChanged)
    Q_PROPERTY(bool showGameTime READ showGameTime WRITE setShowGameTime NOTIFY settingsChanged)
    Q_PROPERTY(bool automaticJavaDownload READ automaticJavaDownload WRITE setAutomaticJavaDownload NOTIFY settingsChanged)
    Q_PROPERTY(QString instanceDir READ instanceDir NOTIFY settingsChanged)
    Q_PROPERTY(QString totalPlaytime READ totalPlaytime NOTIFY settingsChanged)
    Q_PROPERTY(QString consoleFont READ consoleFont NOTIFY settingsChanged)
    Q_PROPERTY(int consoleFontSize READ consoleFontSize NOTIFY settingsChanged)

   public:
    explicit LauncherBridge(QWidget* parentWidget, QObject* parent = nullptr);
    ~LauncherBridge() override;

    InstanceFilterModel* instances() const { return m_instances; }
    AccountListModel* accounts() const { return m_accounts; }
    AccountController* accountController() const { return m_accountController; }
    NewInstanceController* newInstance();
    GlobalSettingsController* globalSettings() const { return m_globalSettings; }
    IconListModel* icons();
    InstanceExportController* exportController();

    QString selectedInstanceId() const { return m_selectedInstanceId; }
    void setSelectedInstanceId(const QString& id);

    bool updatesAllowed() const { return m_updatesAllowed; }
    bool canUndoDelete() const;
    int iconRevision() const { return m_iconRevision; }
    int instanceRevision() const { return m_instanceRevision; }

    QString themeMode() const;
    void setThemeMode(const QString& mode);

    QString launcherName() const;
    QString launcherVersion() const;
    QString launcherDisplayName() const;

    QString launchInstanceId() const { return m_launchInstanceId; }
    QString launchInstanceName() const;
    QString launchStatus() const { return m_launchStatus; }
    QString launchDetails() const { return m_launchDetails; }
    double launchProgress() const { return m_launchProgress; }
    bool launchBusy() const { return m_launchBusy; }
    bool launchCanAbort() const { return m_launchCanAbort; }

    bool operationBusy() const { return m_operationBusy; }
    QString operationStatus() const { return m_operationStatus; }
    double operationProgress() const { return m_operationProgress; }

    bool hasAccounts() const;
    QString defaultAccountName() const;
    bool defaultAccountHasFace() const;
    QString defaultAccountId() const;
    QStringList groups() const;
    bool editOnDoubleClick() const;
    void setEditOnDoubleClick(bool value);

    int maxMemory() const;
    void setMaxMemory(int value);
    int minMemory() const;
    void setMinMemory(int value);
    int memoryLimit() const;
    QString jvmArgs() const;
    void setJvmArgs(const QString& value);
    QString javaPath() const;
    void setJavaPath(const QString& value);
    bool showConsole() const;
    void setShowConsole(bool value);
    bool closeAfterLaunch() const;
    void setCloseAfterLaunch(bool value);
    bool showGameTime() const;
    void setShowGameTime(bool value);
    bool automaticJavaDownload() const;
    void setAutomaticJavaDownload(bool value);
    QString instanceDir() const;
    QString totalPlaytime() const;
    QString consoleFont() const;
    int consoleFontSize() const;

    // Instance actions
    Q_INVOKABLE void launch(const QString& instanceId, const QString& mode = QStringLiteral("normal"));
    Q_INVOKABLE void stop(const QString& instanceId);
    Q_INVOKABLE void refreshInstances();
    Q_INVOKABLE void createInstance();
    Q_INVOKABLE void beginNewInstance();
    Q_INVOKABLE bool commitNewInstance();
    Q_INVOKABLE void importInstance();
    Q_INVOKABLE void importUrl(const QString& url);
    Q_INVOKABLE void editInstance(const QString& instanceId);
    Q_INVOKABLE void openInstanceConsole(const QString& instanceId);
    Q_INVOKABLE void openInstanceFolder(const QString& instanceId);
    Q_INVOKABLE void openMinecraftFolder(const QString& instanceId);
    Q_INVOKABLE void renameInstance(const QString& instanceId, const QString& name);
    Q_INVOKABLE void setInstanceIcon(const QString& instanceId, const QString& iconKey);
    Q_INVOKABLE void createShortcut(const QString& instanceId);
    Q_INVOKABLE QVariantMap instanceCopyInfo(const QString& instanceId) const;
    Q_INVOKABLE bool copyInstanceWithOptions(const QString& instanceId, const QString& name, const QString& group,
                                             const QString& iconKey, const QVariantMap& options);
    Q_INVOKABLE void deleteInstance(const QString& instanceId);
    Q_INVOKABLE void undoDelete();
    Q_INVOKABLE void clearLaunchInfo();
    Q_INVOKABLE void cancelOperation();

    // Account actions
    Q_INVOKABLE void manageAccounts();
    Q_INVOKABLE void addOfflineAccount(const QString& name);
    Q_INVOKABLE void setDefaultAccount(const QString& internalId);
    Q_INVOKABLE void refreshAccount(const QString& internalId);

    // Shell / misc actions
    Q_INVOKABLE void openGlobalSettings(const QString& page = QString());
    void showGlobalSettings(const QString& page = QString());
    Q_INVOKABLE void openLauncherFolder(const QString& which);
    Q_INVOKABLE void showLauncherLogWindow();
    Q_INVOKABLE QString launcherLogTail(int maxLines = 400) const;
    Q_INVOKABLE void copyLauncherLog();
    Q_INVOKABLE void uploadLauncherLog();
    Q_INVOKABLE void openUrl(const QString& url);
    Q_INVOKABLE void copyToClipboard(const QString& text);
    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE QString formatPlaytime(qint64 seconds) const;
    Q_INVOKABLE QString formatLastPlayed(qint64 epochMs) const;
    Q_INVOKABLE QVariantMap instanceInfo(const QString& instanceId) const;

   signals:
    void selectedInstanceIdChanged();
    void updatesAllowedChanged();
    void canUndoDeleteChanged();
    void iconRevisionChanged();
    void instanceRevisionChanged();
    void themeModeChanged();
    void launchInfoChanged();
    void operationChanged();
    void accountsChanged();
    void settingsChanged();
    void groupsChanged();

    void toastRequested(const QString& message);
    void errorOccurred(const QString& title, const QString& message);
    void instanceDeleted(const QString& name);
    void newInstanceRequested();
    void globalSettingsRequested(const QString& page);

   private slots:
    void applyTheme();
    void onGlobalSettingsApplied();

   private:
    MinecraftInstance* findInstance(const QString& instanceId) const;
    void attachLaunchController(const QString& instanceId);
    void detachLaunchController();
    void resetLaunchState();
    void runInstanceTask(Task* task, const QString& label);
    void beginNewInstanceImport(const QString& source = QString());
    void notifyError(const QString& title, const QString& message);

    QWidget* m_parentWidget = nullptr;

    InstanceFilterModel* m_instances = nullptr;
    AccountListModel* m_accounts = nullptr;
    AccountController* m_accountController = nullptr;
    NewInstanceController* m_newInstance = nullptr;
    GlobalSettingsController* m_globalSettings = nullptr;
    IconListModel* m_icons = nullptr;
    InstanceExportController* m_exportController = nullptr;

    QString m_selectedInstanceId;
    bool m_updatesAllowed = true;
    int m_iconRevision = 0;
    int m_instanceRevision = 0;

    QString m_launchInstanceId;
    QString m_launchStatus;
    QString m_launchDetails;
    double m_launchProgress = -1;
    bool m_launchBusy = false;
    bool m_launchCanAbort = false;
    QList<QMetaObject::Connection> m_launchConnections;

    bool m_operationBusy = false;
    QString m_operationStatus;
    double m_operationProgress = -1;
    QPointer<Task> m_operationTask;
    QList<QMetaObject::Connection> m_operationConnections;
};
