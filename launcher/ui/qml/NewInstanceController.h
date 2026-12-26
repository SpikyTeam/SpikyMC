// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Controller for the QML "new instance" flow (version + mod loader + icon).
 */

#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include "BaseVersion.h"
#include "tasks/Task.h"

#include "IconListModel.h"
#include "ModpackBrowserController.h"
#include "VersionListFilterModel.h"

class InstanceTask;

namespace Meta {
class VersionList;
}

class NewInstanceController : public QObject {
    Q_OBJECT

    Q_PROPERTY(VersionListFilterModel* versions READ versions CONSTANT)
    Q_PROPERTY(VersionListFilterModel* loaderVersions READ loaderVersions CONSTANT)
    Q_PROPERTY(IconListModel* icons READ icons CONSTANT)
    Q_PROPERTY(ModpackBrowserController* modpackBrowser READ modpackBrowser CONSTANT)
    Q_PROPERTY(QString mode READ mode NOTIFY modeChanged)
    Q_PROPERTY(QString importSource READ importSource WRITE setImportSource NOTIFY importSourceChanged)

    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString group READ group WRITE setGroup NOTIFY groupChanged)
    Q_PROPERTY(QString iconKey READ iconKey WRITE setIconKey NOTIFY iconKeyChanged)
    Q_PROPERTY(QString targetDir READ targetDir WRITE setTargetDir NOTIFY targetDirChanged)
    Q_PROPERTY(QVariantList instanceDirs READ instanceDirs NOTIFY instanceDirsChanged)
    Q_PROPERTY(QStringList groups READ groups NOTIFY groupsChanged)

    Q_PROPERTY(QString loader READ loader WRITE setLoader NOTIFY loaderChanged)
    Q_PROPERTY(QString minecraftVersion READ minecraftVersion NOTIFY minecraftVersionChanged)
    Q_PROPERTY(QString loaderVersion READ loaderVersion NOTIFY loaderVersionChanged)

    Q_PROPERTY(bool minecraftLoading READ minecraftLoading NOTIFY minecraftLoadingChanged)
    Q_PROPERTY(bool loaderLoading READ loaderLoading NOTIFY loaderLoadingChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool canCreate READ canCreate NOTIFY canCreateChanged)

   public:
    explicit NewInstanceController(QObject* parent = nullptr);
    ~NewInstanceController() override;

    VersionListFilterModel* versions() const { return m_versions; }
    VersionListFilterModel* loaderVersions() const { return m_loaderVersions; }
    IconListModel* icons() const { return m_icons; }
    ModpackBrowserController* modpackBrowser() const { return m_modpackBrowser; }
    QString mode() const { return m_mode; }
    QString importSource() const { return m_importSource; }
    void setImportSource(const QString& source);

    QString name() const { return m_name; }
    void setName(const QString& name);

    QString group() const { return m_group; }
    void setGroup(const QString& group);

    QString iconKey() const { return m_iconKey; }
    void setIconKey(const QString& key);

    QString targetDir() const { return m_targetDir; }
    void setTargetDir(const QString& dir);

    QVariantList instanceDirs() const { return m_instanceDirs; }
    QStringList groups() const;

    QString loader() const { return m_loader; }
    Q_INVOKABLE void setLoader(const QString& loader);

    QString minecraftVersion() const { return m_minecraftVersion; }
    QString loaderVersion() const { return m_loaderVersion; }

    bool minecraftLoading() const { return m_minecraftLoading; }
    bool loaderLoading() const { return m_loaderLoading; }
    QString error() const { return m_error; }
    bool canCreate() const;

    Q_INVOKABLE void reset();
    Q_INVOKABLE void load();
    Q_INVOKABLE void refreshMinecraft();
    Q_INVOKABLE void refreshLoader();
    Q_INVOKABLE void selectMinecraftVersion(const QString& version);
    Q_INVOKABLE void selectLoaderVersion(const QString& version);
    Q_INVOKABLE void setMode(const QString& mode);
    Q_INVOKABLE void browseImportFile();
    Q_INVOKABLE void openModpackProject(const QString& provider, const QString& addonId);

    /*! Builds the creation task for the current selection, or null when the
     *  form is incomplete.  The caller takes ownership. */
    InstanceTask* createTask();

   signals:
    void nameChanged();
    void groupChanged();
    void iconKeyChanged();
    void targetDirChanged();
    void instanceDirsChanged();
    void groupsChanged();
    void loaderChanged();
    void minecraftVersionChanged();
    void loaderVersionChanged();
    void minecraftLoadingChanged();
    void loaderLoadingChanged();
    void errorChanged();
    void canCreateChanged();
    void modeChanged();
    void importSourceChanged();

   private:
    static QString loaderUid(const QString& loader);
    static QString loaderLabel(const QString& loader);

    void reloadDirs();
    void updateSuggestedName();
    void updateImportSuggestedName();
    bool importSourceValid() const;
    void ensureMinecraftSelection();
    void ensureLoaderSelection();
    void configureLoader();
    void startMinecraftLoad(bool force);
    void startLoaderLoad(bool force);

    VersionListFilterModel* m_versions = nullptr;
    VersionListFilterModel* m_loaderVersions = nullptr;
    IconListModel* m_icons = nullptr;
    ModpackBrowserController* m_modpackBrowser = nullptr;

    Meta::VersionList* m_minecraftList = nullptr;
    Meta::VersionList* m_loaderList = nullptr;
    Task::Ptr m_minecraftTask;
    Task::Ptr m_loaderTask;

    QString m_name;
    QString m_group;
    QString m_iconKey = QStringLiteral("default");
    QString m_targetDir;
    QVariantList m_instanceDirs;

    QString m_mode = QStringLiteral("custom");
    QString m_importSource;

    QString m_loader;
    QString m_minecraftVersion;
    QString m_loaderVersion;

    bool m_nameEdited = false;
    bool m_minecraftLoading = false;
    bool m_loaderLoading = false;
    bool m_minecraftLoadPending = false;
    bool m_loaderLoadPending = false;
    QString m_error;
};
