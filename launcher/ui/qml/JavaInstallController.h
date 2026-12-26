// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for downloading and installing managed Java runtimes.
 */

#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <memory>

#include "java/JavaMetadata.h"
#include "meta/Version.h"
#include "tasks/Task.h"

class MinecraftInstance;

namespace Meta {
class VersionList;
}

namespace Java {
class VersionList;
}

class JavaInstallController : public QObject {
    Q_OBJECT

    Q_PROPERTY(QVariantList providers READ providers CONSTANT)
    Q_PROPERTY(int providerIndex READ providerIndex NOTIFY changed)
    Q_PROPERTY(QVariantList majorVersions READ majorVersions NOTIFY majorsChanged)
    Q_PROPERTY(int majorIndex READ majorIndex NOTIFY changed)
    Q_PROPERTY(QVariantList versions READ versions NOTIFY versionsChanged)
    Q_PROPERTY(int versionIndex READ versionIndex NOTIFY changed)
    Q_PROPERTY(bool recommendedOnly READ recommendedOnly NOTIFY changed)
    Q_PROPERTY(bool loadingList READ loadingList NOTIFY changed)
    Q_PROPERTY(bool loadingVersions READ loadingVersions NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString errorText READ errorText NOTIFY changed)
    Q_PROPERTY(QString statusText READ statusText NOTIFY changed)
    Q_PROPERTY(double progressValue READ progressValue NOTIFY changed)
    Q_PROPERTY(bool canAbort READ canAbort NOTIFY changed)
    Q_PROPERTY(QString targetPath READ targetPath NOTIFY changed)
    Q_PROPERTY(bool canDownload READ canDownload NOTIFY changed)

   public:
    explicit JavaInstallController(MinecraftInstance* instance, QObject* parent = nullptr,
                                   const QString& initialUid = QString());
    ~JavaInstallController() override;

    QVariantList providers() const { return m_providers; }
    int providerIndex() const { return m_providerIndex; }
    QVariantList majorVersions() const { return m_majorVariants; }
    int majorIndex() const { return m_selectedMajorIndex; }
    QVariantList versions() const { return m_versionVariants; }
    int versionIndex() const { return m_selectedVersionIndex; }
    bool recommendedOnly() const { return m_recommendedOnly; }
    bool loadingList() const { return m_loadingList; }
    bool loadingVersions() const { return m_loadingVersions; }
    bool busy() const { return m_busy; }
    QString errorText() const { return m_errorText; }
    QString statusText() const { return m_statusText; }
    double progressValue() const { return m_progressValue; }
    bool canAbort() const { return m_canAbort; }
    QString targetPath() const;
    bool canDownload() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void selectProvider(int index);
    Q_INVOKABLE void selectMajor(int index);
    Q_INVOKABLE void selectVersion(int index);
    Q_INVOKABLE void setRecommendedOnly(bool enabled);
    Q_INVOKABLE void startDownload();
    Q_INVOKABLE void abortDownload();
    Q_INVOKABLE void cancel();

    bool succeeded() const { return m_succeeded; }
    QString installedPath() const { return m_installedPath; }

   signals:
    void changed();
    void majorsChanged();
    void versionsChanged();
    void acceptRequested();
    void cancelRequested();

   private:
    struct MajorEntry {
        Meta::Version::Ptr version;
        QString key;
        QString label;
        bool recommended = false;
    };

    void loadRecommended();
    void fillRecommended(const std::shared_ptr<Meta::VersionList>& list);
    void loadProviderList(bool forceReload);
    void rebuildMajors();
    void loadSelectedMajor();
    void cancelMajorLoad();
    void buildVersions(const Meta::Version::Ptr& major);
    void rebuildMajorVariants();
    void rebuildVersionVariants();

    MinecraftInstance* m_instance = nullptr;
    bool m_started = false;
    bool m_recommendedLoaded = false;
    QVariantList m_providers;
    int m_providerIndex = 0;
    QString m_uid;
    bool m_recommendedOnly = true;
    QStringList m_recommendedMajors;
    Task::Ptr m_recommendedTask;

    std::shared_ptr<Meta::VersionList> m_list;
    Task::Ptr m_listTask;
    int m_generation = 0;
    bool m_loadingList = false;

    QList<MajorEntry> m_allMajors;
    QList<MajorEntry> m_majors;
    QVariantList m_majorVariants;
    int m_selectedMajorIndex = -1;
    Task::Ptr m_majorTask;
    int m_majorGeneration = 0;
    bool m_loadingVersions = false;

    std::unique_ptr<Java::VersionList> m_versionList;
    QList<Java::MetadataPtr> m_versions;
    QVariantList m_versionVariants;
    int m_selectedVersionIndex = -1;

    bool m_busy = false;
    bool m_canAbort = false;
    bool m_succeeded = false;
    QString m_errorText;
    QString m_statusText;
    double m_progressValue = -1;
    QString m_installPath;
    QString m_installedPath;
    Task::Ptr m_downloadTask;
};
