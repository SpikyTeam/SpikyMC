// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML controller for browsing and selecting Modrinth/CurseForge modpacks.
 */

#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

#include "ModPlatformResultModel.h"
#include "QObjectPtr.h"
#include "modplatform/ModIndex.h"
#include "modplatform/ResourceAPI.h"
#include "tasks/Task.h"

class ModpackBrowserController : public QObject {
    Q_OBJECT

    Q_PROPERTY(ModPlatformResultModel* results READ results CONSTANT)
    Q_PROPERTY(QVariantList providers READ providers NOTIFY providersChanged)
    Q_PROPERTY(QString provider READ provider NOTIFY providerChanged)
    Q_PROPERTY(QVariantList sortOptions READ sortOptions NOTIFY sortChanged)
    Q_PROPERTY(int sortIndex READ sortIndex NOTIFY sortChanged)
    Q_PROPERTY(QString query READ query NOTIFY queryChanged)
    Q_PROPERTY(bool searching READ searching NOTIFY searchStateChanged)
    Q_PROPERTY(bool canLoadMore READ canLoadMore NOTIFY searchStateChanged)
    Q_PROPERTY(QString error READ error NOTIFY searchStateChanged)

    Q_PROPERTY(QString selectedAddonId READ selectedAddonId NOTIFY detailsChanged)
    Q_PROPERTY(QString selectedName READ selectedName NOTIFY detailsChanged)
    Q_PROPERTY(QString selectedAuthor READ selectedAuthor NOTIFY detailsChanged)
    Q_PROPERTY(QString selectedDescription READ selectedDescription NOTIFY detailsChanged)
    Q_PROPERTY(QString selectedBody READ selectedBody NOTIFY detailsChanged)
    Q_PROPERTY(QString selectedWebsiteUrl READ selectedWebsiteUrl NOTIFY detailsChanged)
    Q_PROPERTY(QString selectedIssuesUrl READ selectedIssuesUrl NOTIFY detailsChanged)
    Q_PROPERTY(QString selectedSourceUrl READ selectedSourceUrl NOTIFY detailsChanged)
    Q_PROPERTY(QString selectedWikiUrl READ selectedWikiUrl NOTIFY detailsChanged)
    Q_PROPERTY(QString selectedLogoUrl READ selectedLogoUrl NOTIFY detailsChanged)
    Q_PROPERTY(bool selectedArchived READ selectedArchived NOTIFY detailsChanged)
    Q_PROPERTY(bool infoLoading READ infoLoading NOTIFY detailsChanged)

    Q_PROPERTY(bool versionsLoading READ versionsLoading NOTIFY versionsChanged)
    Q_PROPERTY(QVariantList versions READ versions NOTIFY versionsChanged)
    Q_PROPERTY(int selectedVersionIndex READ selectedVersionIndex WRITE setSelectedVersionIndex NOTIFY selectedVersionChanged)
    Q_PROPERTY(QString selectedVersionName READ selectedVersionName NOTIFY selectedVersionChanged)
    Q_PROPERTY(QString selectedVersionId READ selectedVersionId NOTIFY selectedVersionChanged)
    Q_PROPERTY(QString selectedDownloadUrl READ selectedDownloadUrl NOTIFY selectedVersionChanged)
    Q_PROPERTY(QString selectedFileName READ selectedFileName NOTIFY selectedVersionChanged)
    Q_PROPERTY(bool canInstall READ canInstall NOTIFY selectedVersionChanged)
    Q_PROPERTY(QString iconPath READ iconPath NOTIFY selectedChanged)
    Q_PROPERTY(QString iconKey READ iconKey NOTIFY selectedChanged)
    Q_PROPERTY(QString iconInstallName READ iconInstallName NOTIFY selectedChanged)

   public:
    explicit ModpackBrowserController(QObject* parent = nullptr);
    ~ModpackBrowserController() override;

    ModPlatformResultModel* results() const { return m_results; }
    QVariantList providers() const { return m_providers; }
    QString provider() const { return m_provider; }
    QVariantList sortOptions() const;
    int sortIndex() const { return m_sortIndex; }
    QString query() const { return m_query; }
    bool searching() const { return m_searching; }
    bool canLoadMore() const { return m_canLoadMore; }
    QString error() const { return m_error; }

    QString selectedAddonId() const;
    QString selectedName() const;
    QString selectedAuthor() const;
    QString selectedDescription() const;
    QString selectedBody() const;
    QString selectedWebsiteUrl() const;
    QString selectedIssuesUrl() const;
    QString selectedSourceUrl() const;
    QString selectedWikiUrl() const;
    QString selectedLogoUrl() const;
    bool selectedArchived() const;
    bool infoLoading() const { return m_infoLoading; }

    bool versionsLoading() const { return m_versionsLoading; }
    QVariantList versions() const;
    int selectedVersionIndex() const { return m_selectedVersionIndex; }
    void setSelectedVersionIndex(int index);
    QString selectedVersionName() const;
    QString selectedVersionId() const;
    QString selectedDownloadUrl() const;
    QString selectedFileName() const;
    bool canInstall() const;
    QString iconPath() const { return m_iconPath; }
    QString iconKey() const;
    QString iconInstallName() const;

    Q_INVOKABLE void open();
    Q_INVOKABLE void close();
    Q_INVOKABLE void openProject(const QString& provider, const QString& addonId);
    Q_INVOKABLE void setProvider(const QString& providerId);
    Q_INVOKABLE void search(const QString& query);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setSortIndex(int index);
    Q_INVOKABLE void loadMore();
    Q_INVOKABLE void selectResult(const QString& addonId);
    Q_INVOKABLE void openSelectedWebsite();
    Q_INVOKABLE void openSelectedIssues();
    Q_INVOKABLE void openSelectedSource();
    Q_INVOKABLE void openSelectedWiki();

   signals:
    void providersChanged();
    void providerChanged();
    void sortChanged();
    void queryChanged();
    void searchStateChanged();
    void detailsChanged();
    void versionsChanged();
    void selectedVersionChanged();
    void selectedChanged();
    void errorOccurred(const QString& title, const QString& message);

   private:
    static QString providerId(ModPlatform::ResourceProvider provider);
    static const ResourceAPI* apiForProvider(const QString& id);
    static QString providerDisplayName(const QString& id);
    ModPlatform::IndexedVersion currentVersion() const;

    void abortTask(Task::Ptr& task);
    void releaseTask(Task::Ptr& task);
    void clearDetails();
    void updateSortMethods();
    void startSearch(bool reset);
    void fetchVersions(const ModPlatform::IndexedPack::Ptr& pack, quint64 generation);
    void fetchInfo(const ModPlatform::IndexedPack::Ptr& pack, quint64 generation);
    void startLogoDownload(const ModPlatform::IndexedPack::Ptr& pack);
    void applyVersions(const ModPlatform::IndexedPack::Ptr& pack, QList<ModPlatform::IndexedVersion> versions);
    void openUrl(const QString& url);

    ModPlatformResultModel* m_results = nullptr;
    QVariantList m_providers;
    QString m_provider = QStringLiteral("modrinth");
    QList<ResourceAPI::SortingMethod> m_sortMethods;
    int m_sortIndex = 0;
    QString m_query;
    QString m_error;
    bool m_searching = false;
    bool m_canLoadMore = false;
    int m_nextOffset = 0;
    quint64 m_searchGeneration = 0;

    ModPlatform::IndexedPack::Ptr m_currentPack;
    QList<ModPlatform::IndexedVersion> m_versions;
    int m_selectedVersionIndex = -1;
    bool m_versionsLoading = false;
    bool m_infoLoading = false;
    quint64 m_detailGeneration = 0;

    QString m_iconPath;
    QString m_iconSuffix;

    Task::Ptr m_searchTask;
    Task::Ptr m_versionsTask;
    Task::Ptr m_infoTask;
    Task::Ptr m_logoTask;
    QList<Task::Ptr> m_retiredTasks;

    bool m_destroying = false;
};
