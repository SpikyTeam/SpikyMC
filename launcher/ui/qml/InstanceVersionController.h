// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Controller for the QML "Version & loader" page of an instance.
 */

#pragma once

#include <QList>
#include <QMetaObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include "minecraft/Component.h"
#include "InstanceComponentModel.h"
#include "VersionListFilterModel.h"
#include "tasks/Task.h"

class MinecraftInstance;
class QWidget;
class PackProfile;

namespace Meta {
class VersionList;
}

class InstanceVersionController : public QObject {
    Q_OBJECT

    Q_PROPERTY(InstanceComponentModel* components READ components CONSTANT)
    Q_PROPERTY(VersionListFilterModel* versions READ versions CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString taskStatus READ taskStatus NOTIFY taskChanged)
    Q_PROPERTY(QString taskDetails READ taskDetails NOTIFY taskChanged)
    Q_PROPERTY(double taskProgress READ taskProgress NOTIFY taskChanged)
    Q_PROPERTY(QVariantList loaders READ loaders CONSTANT)
    Q_PROPERTY(bool loadingVersions READ loadingVersions NOTIFY versionsStateChanged)
    Q_PROPERTY(QString versionError READ versionError NOTIFY versionsStateChanged)
    Q_PROPERTY(QString versionsEmptyText READ versionsEmptyText NOTIFY versionsStateChanged)
    Q_PROPERTY(QString versionsErrorText READ versionsErrorText NOTIFY versionsStateChanged)
    Q_PROPERTY(QString pickerTitle READ pickerTitle NOTIFY versionContextChanged)
    Q_PROPERTY(QString currentVersion READ currentVersion NOTIFY versionContextChanged)
    Q_PROPERTY(bool loaderMode READ loaderMode NOTIFY versionContextChanged)
    Q_PROPERTY(QString loaderUid READ loaderUid NOTIFY loaderChanged)
    Q_PROPERTY(QString loaderName READ loaderName NOTIFY loaderChanged)
    Q_PROPERTY(bool loaderSupported READ loaderSupported NOTIFY loaderChanged)
    Q_PROPERTY(bool conflictActive READ conflictActive NOTIFY conflictChanged)
    Q_PROPERTY(QString conflictMessage READ conflictMessage NOTIFY conflictChanged)
    Q_PROPERTY(bool conflictCanDisable READ conflictCanDisable NOTIFY conflictChanged)
    Q_PROPERTY(bool conflictCanRemove READ conflictCanRemove NOTIFY conflictChanged)
    Q_PROPERTY(QString jsonError READ jsonError NOTIFY jsonErrorChanged)

   public:
    enum class Mode { None, ChangeVersion, InstallLoader };

    explicit InstanceVersionController(MinecraftInstance* instance, QWidget* window, QObject* parent = nullptr);

    InstanceComponentModel* components() const { return m_components; }
    VersionListFilterModel* versions() const { return m_versions; }
    bool busy() const { return m_busy; }
    QString taskStatus() const { return m_taskStatus; }
    QString taskDetails() const { return m_taskDetails; }
    double taskProgress() const { return m_taskProgress; }
    QVariantList loaders() const { return m_loaders; }

    bool loadingVersions() const { return m_loadingVersions; }
    QString versionError() const { return m_versionError; }
    QString versionsEmptyText() const { return m_versionsEmptyText; }
    QString versionsErrorText() const { return m_versionsErrorText; }
    QString pickerTitle() const { return m_pickerTitle; }
    QString currentVersion() const { return m_currentVersion; }

    bool loaderMode() const { return m_mode == Mode::InstallLoader; }
    QString loaderUid() const { return m_loaderUid; }
    QString loaderName() const { return m_loaderName; }
    bool loaderSupported() const { return m_loaderSupported; }

    bool conflictActive() const { return m_conflictActive; }
    QString conflictMessage() const { return m_conflictMessage; }
    bool conflictCanDisable() const { return m_conflictCanDisable; }
    bool conflictCanRemove() const { return m_conflictCanRemove; }
    QString jsonError() const { return m_jsonError; }

    Q_INVOKABLE QString uidAt(int row) const;
    Q_INVOKABLE int componentRow(const QString& uid) const;
    Q_INVOKABLE QVariantMap componentInfo(const QString& uid) const;
    Q_INVOKABLE bool componentExists(const QString& uid) const;
    Q_INVOKABLE QString suggestedUid(const QString& name) const;

    Q_INVOKABLE void initialize();
    Q_INVOKABLE void reload();

    Q_INVOKABLE bool beginChangeVersion(const QString& uid);
    Q_INVOKABLE bool beginInstallLoader();
    Q_INVOKABLE void selectLoader(const QString& uid);
    Q_INVOKABLE void refreshVersions();
    Q_INVOKABLE QString defaultVersion() const;
    Q_INVOKABLE void confirmChangeVersion(const QString& version);
    Q_INVOKABLE void confirmInstallLoader(const QString& version);
    Q_INVOKABLE void cancelVersionSelection();

    Q_INVOKABLE void resolveConflict(int action);
    Q_INVOKABLE void cancelConflictResolution();

    Q_INVOKABLE void setComponentEnabled(const QString& uid, bool enabled);
    Q_INVOKABLE void moveComponent(const QString& uid, bool up);
    Q_INVOKABLE void removeComponent(const QString& uid);
    Q_INVOKABLE void customizeComponent(const QString& uid);
    Q_INVOKABLE void editComponent(const QString& uid);
    Q_INVOKABLE QString readComponentJson(const QString& uid);
    Q_INVOKABLE bool saveComponentJson(const QString& uid, const QString& text);
    Q_INVOKABLE void revertComponent(const QString& uid);
    Q_INVOKABLE void addEmptyComponent(const QString& name, const QString& uid);
    Q_INVOKABLE void addJarMods();
    Q_INVOKABLE void replaceMinecraftJar();
    Q_INVOKABLE void importComponents();
    Q_INVOKABLE void addAgents();
    Q_INVOKABLE void openMinecraftFolder();
    Q_INVOKABLE void openLibrariesFolder();
    Q_INVOKABLE void downloadAll();

   signals:
    void busyChanged();
    void taskChanged();
    void packChanged();
    void versionsStateChanged();
    void versionContextChanged();
    void loaderChanged();
    void conflictChanged();
    void jsonErrorChanged();
    void jsonEditorRequested(const QString& uid);
    void toastRequested(const QString& message);
    void errorOccurred(const QString& title, const QString& message);

   private:
    void setJsonError(const QString& error);
    PackProfile* profile() const;
    int rowForUid(const QString& uid) const;
    ComponentPtr componentForUid(const QString& uid) const;

    void beginBusy(const QString& status);
    void attachTask(Task* task);
    void detachTask();
    void failBusy(const QString& title, const QString& error);
    void onResolveFinished(bool success, const QString& error);

    void loadList(Meta::VersionList* list, bool force);
    void configureChangeVersionFilters(Meta::VersionList* list, const QString& uid, const QString& currentVersion);
    void configureLoaderFilters(const QString& uid, const QString& minecraftVersion);
    void finishInstallLoader();
    void showCurrentConflict();

    MinecraftInstance* m_instance = nullptr;
    QWidget* m_window = nullptr;
    PackProfile* m_profile = nullptr;
    InstanceComponentModel* m_components = nullptr;
    VersionListFilterModel* m_versions = nullptr;

    bool m_busy = false;
    QString m_taskStatus;
    QString m_taskDetails;
    double m_taskProgress = -1;
    QString m_pendingSuccessMessage;
    QString m_pendingErrorTitle;
    quint64 m_taskGeneration = 0;
    QList<QMetaObject::Connection> m_taskConnections;
    Task::Ptr m_downloadTask;
    QList<QMetaObject::Connection> m_downloadConnections;

    Mode m_mode = Mode::None;
    Meta::VersionList* m_currentList = nullptr;
    QString m_pickerTitle;
    QString m_currentVersion;
    QString m_versionsEmptyText;
    QString m_versionsErrorText;
    QString m_versionError;
    bool m_loadingVersions = false;
    quint64 m_listRequestId = 0;
    Task::Ptr m_listTask;
    QList<QMetaObject::Connection> m_listConnections;

    QString m_changeUid;
    QString m_changeName;

    QVariantList m_loaders;
    QString m_loaderUid;
    QString m_loaderName;
    bool m_loaderSupported = true;

    QString m_installUid;
    QString m_installVersion;
    QString m_installLoaderName;
    QList<ComponentPtr> m_conflicts;
    int m_conflictIndex = -1;
    bool m_conflictActive = false;
    bool m_conflictModified = false;
    QString m_conflictMessage;
    bool m_conflictCanDisable = false;
    bool m_conflictCanRemove = false;
    QString m_jsonError;
};
