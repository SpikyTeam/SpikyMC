// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML controller for browsing and installing Modrinth/CurseForge resources
 * (mods, resource packs, shader packs and data packs) into an instance.
 */

#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

#include "ModPlatformResultModel.h"
#include "QObjectPtr.h"
#include "modplatform/ModIndex.h"
#include "modplatform/ResourceAPI.h"
#include "tasks/Task.h"

class MinecraftInstance;
class ResourceFolderModel;

class ResourceBrowserController : public QObject {
    Q_OBJECT

    Q_PROPERTY(ModPlatformResultModel* results READ results CONSTANT)
    Q_PROPERTY(QString resourceKind READ resourceKind NOTIFY resourceKindChanged)
    Q_PROPERTY(QString resourceLabel READ resourceLabel NOTIFY resourceKindChanged)
    Q_PROPERTY(QString resourceSingular READ resourceSingular NOTIFY resourceKindChanged)
    Q_PROPERTY(QString instanceName READ instanceName NOTIFY resourceKindChanged)
    Q_PROPERTY(QString minecraftVersion READ minecraftVersion NOTIFY resourceKindChanged)
    Q_PROPERTY(QString loaderLabel READ loaderLabel NOTIFY resourceKindChanged)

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

    Q_PROPERTY(bool currentSelected READ currentSelected NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList selectedResources READ selectedResources NOTIFY selectionChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY selectionChanged)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString busyText READ busyText NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY busyChanged)

   public:
    explicit ResourceBrowserController(MinecraftInstance* instance, QObject* parent = nullptr);
    ~ResourceBrowserController() override;

    ModPlatformResultModel* results() const { return m_results; }
    QString resourceKind() const { return m_kind; }
    QString resourceLabel() const { return m_label; }
    QString resourceSingular() const { return m_singular; }
    QString instanceName() const;
    QString minecraftVersion() const;
    QString loaderLabel() const;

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

    bool currentSelected() const;
    QVariantList selectedResources() const;
    int selectedCount() const { return static_cast<int>(m_selectionOrder.size()); }

    bool busy() const { return m_busy; }
    QString busyText() const { return m_busyText; }
    double progress() const { return m_progress; }

    Q_INVOKABLE void openFor(const QString& kind);
    Q_INVOKABLE void close();
    Q_INVOKABLE void setProvider(const QString& providerId);
    Q_INVOKABLE void search(const QString& query);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setSortIndex(int index);
    Q_INVOKABLE void loadMore();
    Q_INVOKABLE void selectResult(const QString& addonId);
    Q_INVOKABLE void toggleSelected();
    Q_INVOKABLE void removeSelected(const QString& key);
    Q_INVOKABLE void installSelected();
    Q_INVOKABLE void installFromDisk();
    Q_INVOKABLE void cancelOperation();
    Q_INVOKABLE void openSelectedWebsite();
    Q_INVOKABLE void openSelectedIssues();
    Q_INVOKABLE void openSelectedSource();
    Q_INVOKABLE void openSelectedWiki();
    Q_INVOKABLE void openUrl(const QString& url);

   signals:
    void openRequested();
    void resourceKindChanged();
    void providersChanged();
    void providerChanged();
    void sortChanged();
    void queryChanged();
    void searchStateChanged();
    void detailsChanged();
    void versionsChanged();
    void selectedVersionChanged();
    void selectionChanged();
    void busyChanged();
    void toastRequested(const QString& message);
    void errorOccurred(const QString& title, const QString& message);
    void installSucceeded();
    void resourcesChanged();

   private:
    struct Selection {
        ModPlatform::IndexedPack::Ptr pack;
        ModPlatform::IndexedVersion version;
        QString provider;
        QString key;
        QString reason;
    };

    static QString providerId(ModPlatform::ResourceProvider provider);
    static ModPlatform::ResourceProvider resourceProvider(const QString& id);
    static const ResourceAPI* apiForProvider(const QString& id);
    static QString providerDisplayName(const QString& id);

    QString selectionKey(const QString& providerId, const QString& addonId) const;
    ModPlatform::IndexedVersion currentVersion() const;

    void resetTransientTasks();
    void clearCurrentDetails();
    void abortTask(Task::Ptr& task);
    void releaseTask(Task::Ptr& task);
    void resetSearchState();
    void startSearch(bool reset);
    void updateSortMethods();
    ModPlatform::ModLoaderTypes instanceLoaders() const;
    bool loadersSupported(const QString& providerId, ModPlatform::ModLoaderTypes loaders) const;
    void fetchVersions(const ModPlatform::IndexedPack::Ptr& pack, quint64 generation);
    void fetchInfo(const ModPlatform::IndexedPack::Ptr& pack, quint64 generation);
    QList<ModPlatform::IndexedVersion> filterVersions(const QVector<ModPlatform::IndexedVersion>& raw) const;
    void applyVersions(const ModPlatform::IndexedPack::Ptr& pack, QList<ModPlatform::IndexedVersion> versions);
    void updateSelectionInfo();
    void updateInstalledInfo();
    void clearSelection();
    void selectDefaultVersion();
    void setBusy(bool busy, const QString& text = QString(), double progress = -1.0);
    void startDownloads(const QList<Selection>& items);
    void finishInstall(bool success, const QString& reason, int count);
    void reportError(const QString& title, const QString& message);
    ResourceFolderModel* targetModel() const;
    QString folderFilter() const;
    QString selectionVersionLabel(const ModPlatform::IndexedVersion& version) const;

    MinecraftInstance* m_instance = nullptr;
    ModPlatformResultModel* m_results = nullptr;

    QString m_kind;
    ModPlatform::ResourceType m_type = ModPlatform::ResourceType::Mod;
    QString m_label;
    QString m_singular;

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
    int m_currentRow = -1;
    QList<ModPlatform::IndexedVersion> m_versions;
    int m_selectedVersionIndex = -1;
    bool m_versionsLoading = false;
    bool m_infoLoading = false;
    quint64 m_detailGeneration = 0;

    QHash<QString, Selection> m_selection;
    QStringList m_selectionOrder;
    QHash<QString, QString> m_installedFileIds;
    QList<Selection> m_pendingInstallItems;

    Task::Ptr m_searchTask;
    Task::Ptr m_versionsTask;
    Task::Ptr m_infoTask;
    Task::Ptr m_depsTask;
    Task::Ptr m_installTask;
    QList<Task::Ptr> m_retiredTasks;

    bool m_busy = false;
    QString m_busyText;
    double m_progress = -1.0;
    bool m_destroying = false;
};
