// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML controller for browsing and installing Modrinth/CurseForge resources.
 */

#include "ResourceBrowserController.h"

#include <algorithm>
#include <utility>
#include <vector>

#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QPointer>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTimer>
#include <QUrl>

#include "Application.h"
#include "DesktopServices.h"
#include "Markdown.h"
#include "ResourceDownloadTask.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "minecraft/mod/DataPackFolderModel.h"
#include "minecraft/mod/ModFolderModel.h"
#include "minecraft/mod/ResourceFolderModel.h"
#include "minecraft/mod/ResourcePackFolderModel.h"
#include "minecraft/mod/ShaderPackFolderModel.h"
#include "minecraft/mod/tasks/GetModDependenciesTask.h"
#include "modplatform/flame/FlameAPI.h"
#include "modplatform/modrinth/ModrinthAPI.h"
#include "settings/SettingsObject.h"
#include "tasks/SequentialTask.h"

namespace {
QString plainText(const QString& text, bool markdown, bool multiline)
{
    if (text.isEmpty())
        return {};
    QString html = markdown ? markdownToHTML(text) : text;
    if (html.contains(QLatin1Char('<')) && html.contains(QLatin1Char('>'))) {
        QTextDocument doc;
        doc.setHtml(html);
        QString plain = doc.toPlainText();
        plain.remove(QChar(0xFFFC));
        return multiline ? plain.trimmed() : plain.simplified();
    }
    QString plain = text;
    plain.remove(QChar(0xFFFC));
    return multiline ? plain.trimmed() : plain.simplified();
}

QString firstAuthor(const ModPlatform::IndexedPack& pack)
{
    QStringList names;
    names.reserve(pack.authors.size());
    for (const auto& author : pack.authors) {
        if (!author.name.isEmpty())
            names.append(author.name);
    }
    return names.join(QStringLiteral(", "));
}

QString loaderDisplayName(ModPlatform::ModLoaderType type)
{
    switch (type) {
        case ModPlatform::NeoForge:
            return QStringLiteral("NeoForge");
        case ModPlatform::Forge:
            return QStringLiteral("Forge");
        case ModPlatform::Cauldron:
            return QStringLiteral("Cauldron");
        case ModPlatform::LiteLoader:
            return QStringLiteral("LiteLoader");
        case ModPlatform::Fabric:
            return QStringLiteral("Fabric");
        case ModPlatform::Quilt:
            return QStringLiteral("Quilt");
        case ModPlatform::DataPack:
            return QStringLiteral("Data Pack");
        case ModPlatform::Babric:
            return QStringLiteral("Babric");
        case ModPlatform::BTA:
            return QStringLiteral("BTA");
        case ModPlatform::LegacyFabric:
            return QStringLiteral("Legacy Fabric");
        case ModPlatform::Ornithe:
            return QStringLiteral("Ornithe");
        case ModPlatform::Rift:
            return QStringLiteral("Rift");
        default:
            return {};
    }
}

constexpr int kPageSize = 25;
}  // namespace

ResourceBrowserController::ResourceBrowserController(MinecraftInstance* instance, QObject* parent)
    : QObject(parent), m_instance(instance), m_results(new ModPlatformResultModel(this))
{
}

ResourceBrowserController::~ResourceBrowserController()
{
    m_destroying = true;
    ++m_searchGeneration;
    ++m_detailGeneration;
    for (Task::Ptr* slot : { &m_searchTask, &m_versionsTask, &m_infoTask, &m_depsTask, &m_installTask }) {
        auto old = *slot;
        slot->reset();
        if (old) {
            old->disconnect(this);
            if (old->isRunning())
                old->abort();
        }
    }
}

QString ResourceBrowserController::providerId(ModPlatform::ResourceProvider provider)
{
    return provider == ModPlatform::ResourceProvider::FLAME ? QStringLiteral("curseforge") : QStringLiteral("modrinth");
}

ModPlatform::ResourceProvider ResourceBrowserController::resourceProvider(const QString& id)
{
    return id == QStringLiteral("curseforge") ? ModPlatform::ResourceProvider::FLAME : ModPlatform::ResourceProvider::MODRINTH;
}

const ResourceAPI* ResourceBrowserController::apiForProvider(const QString& id)
{
    if (id == QStringLiteral("curseforge"))
        return &FlameAPI::get();
    return &ModrinthAPI::get();
}

QString ResourceBrowserController::providerDisplayName(const QString& id)
{
    return id == QStringLiteral("curseforge") ? QStringLiteral("CurseForge") : QStringLiteral("Modrinth");
}

QString ResourceBrowserController::instanceName() const
{
    return m_instance ? m_instance->name() : QString();
}

QString ResourceBrowserController::minecraftVersion() const
{
    if (!m_instance || !m_instance->getPackProfile())
        return {};
    return m_instance->getPackProfile()->getComponentVersion(QStringLiteral("net.minecraft"));
}

QString ResourceBrowserController::loaderLabel() const
{
    if (!m_instance || !m_instance->getPackProfile())
        return tr("Vanilla");
    const auto loaders = m_instance->getPackProfile()->getModLoadersList();
    QStringList names;
    for (const auto loader : loaders) {
        const QString name = loaderDisplayName(loader);
        if (!name.isEmpty() && !names.contains(name))
            names.append(name);
    }
    return names.isEmpty() ? tr("Vanilla") : names.join(QStringLiteral(" + "));
}

ModPlatform::ModLoaderTypes ResourceBrowserController::instanceLoaders() const
{
    if (!m_instance || !m_instance->getPackProfile())
        return {};
    return m_instance->getPackProfile()->getSupportedModLoaders().value_or(ModPlatform::ModLoaderTypes(0));
}

bool ResourceBrowserController::loadersSupported(const QString& providerIdValue, ModPlatform::ModLoaderTypes loaders) const
{
    if (providerIdValue == QStringLiteral("curseforge"))
        return FlameAPI::validateModLoaders(loaders);
    return ModrinthAPI::validateModLoaders(loaders);
}

QVariantList ResourceBrowserController::sortOptions() const
{
    QVariantList out;
    for (const auto& method : m_sortMethods) {
        QVariantMap map;
        map.insert(QStringLiteral("label"), method.readableName.isEmpty() ? method.name : method.readableName);
        map.insert(QStringLiteral("name"), method.name);
        map.insert(QStringLiteral("index"), method.index);
        out.append(map);
    }
    return out;
}

QString ResourceBrowserController::selectedAddonId() const
{
    return m_currentPack ? m_currentPack->addonId.toString() : QString();
}

QString ResourceBrowserController::selectedName() const
{
    return m_currentPack ? m_currentPack->name : QString();
}

QString ResourceBrowserController::selectedAuthor() const
{
    return m_currentPack ? firstAuthor(*m_currentPack) : QString();
}

QString ResourceBrowserController::selectedDescription() const
{
    return m_currentPack ? plainText(m_currentPack->description, false, false) : QString();
}

QString ResourceBrowserController::selectedBody() const
{
    if (!m_currentPack || m_currentPack->extraData.body.isEmpty())
        return {};
    return plainText(m_currentPack->extraData.body, m_provider != QStringLiteral("curseforge"), true);
}

QString ResourceBrowserController::selectedWebsiteUrl() const
{
    return m_currentPack ? m_currentPack->websiteUrl : QString();
}

QString ResourceBrowserController::selectedIssuesUrl() const
{
    return m_currentPack ? m_currentPack->extraData.issuesUrl : QString();
}

QString ResourceBrowserController::selectedSourceUrl() const
{
    return m_currentPack ? m_currentPack->extraData.sourceUrl : QString();
}

QString ResourceBrowserController::selectedWikiUrl() const
{
    return m_currentPack ? m_currentPack->extraData.wikiUrl : QString();
}

QString ResourceBrowserController::selectedLogoUrl() const
{
    return m_currentPack ? m_currentPack->logoUrl : QString();
}

bool ResourceBrowserController::selectedArchived() const
{
    return m_currentPack && m_currentPack->extraDataLoaded && m_currentPack->extraData.status == QStringLiteral("archived");
}

QVariantList ResourceBrowserController::versions() const
{
    QVariantList out;
    const QString addonId = selectedAddonId();
    const QString installedFileId = m_installedFileIds.value(addonId);
    for (int i = 0; i < m_versions.size(); ++i) {
        const auto& version = m_versions.at(i);
        QStringList gameVersions = version.mcVersion;
        gameVersions.removeDuplicates();
        QVariantMap map;
        map.insert(QStringLiteral("index"), i);
        map.insert(QStringLiteral("label"), version.getVersionDisplayString());
        map.insert(QStringLiteral("version"), version.version);
        map.insert(QStringLiteral("versionNumber"), version.versionNumber);
        map.insert(QStringLiteral("type"), version.versionType.isValid() ? version.versionType.toString() : QString());
        map.insert(QStringLiteral("gameVersions"), gameVersions.join(QStringLiteral(", ")));
        map.insert(QStringLiteral("fileName"), version.fileName);
        map.insert(QStringLiteral("date"), version.date);
        map.insert(QStringLiteral("changelog"), plainText(version.changelog, false, true));
        map.insert(QStringLiteral("fileId"), version.fileId.toString());
        map.insert(QStringLiteral("installed"), !installedFileId.isEmpty() && installedFileId == version.fileId.toString());
        out.append(map);
    }
    return out;
}

bool ResourceBrowserController::currentSelected() const
{
    if (!m_currentPack)
        return false;
    return m_selection.contains(selectionKey(m_provider, m_currentPack->addonId.toString()));
}

QVariantList ResourceBrowserController::selectedResources() const
{
    QVariantList out;
    for (const QString& key : m_selectionOrder) {
        auto it = m_selection.constFind(key);
        if (it == m_selection.constEnd())
            continue;
        const Selection& selection = it.value();
        if (!selection.pack)
            continue;
        QVariantMap map;
        map.insert(QStringLiteral("key"), selection.key);
        map.insert(QStringLiteral("provider"), selection.provider);
        map.insert(QStringLiteral("providerName"), providerDisplayName(selection.provider));
        map.insert(QStringLiteral("addonId"), selection.pack->addonId.toString());
        map.insert(QStringLiteral("name"), selection.pack->name);
        map.insert(QStringLiteral("author"), firstAuthor(*selection.pack));
        map.insert(QStringLiteral("logoUrl"), selection.pack->logoUrl);
        map.insert(QStringLiteral("version"), selectionVersionLabel(selection.version));
        map.insert(QStringLiteral("versionNumber"), selection.version.versionNumber);
        map.insert(QStringLiteral("fileName"), selection.version.fileName);
        map.insert(QStringLiteral("reason"), selection.reason);
        out.append(map);
    }
    return out;
}

QString ResourceBrowserController::selectionVersionLabel(const ModPlatform::IndexedVersion& version) const
{
    if (!version.version.isEmpty())
        return version.version;
    if (!version.versionNumber.isEmpty())
        return version.versionNumber;
    return version.fileName;
}

QString ResourceBrowserController::selectionKey(const QString& providerIdValue, const QString& addonId) const
{
    return providerIdValue + QLatin1Char(':') + addonId;
}

ModPlatform::IndexedVersion ResourceBrowserController::currentVersion() const
{
    if (m_selectedVersionIndex < 0 || m_selectedVersionIndex >= m_versions.size())
        return {};
    return m_versions.at(m_selectedVersionIndex);
}

void ResourceBrowserController::releaseTask(Task::Ptr& task)
{
    auto old = task;
    task.reset();
    if (old)
        QTimer::singleShot(0, this, [old]() mutable { old.reset(); });
}

void ResourceBrowserController::abortTask(Task::Ptr& task)
{
    auto old = task;
    task.reset();
    if (!old)
        return;
    old->disconnect(this);
    // Let the abandoned request finish on its own: aborting a task that has
    // been scheduled but has not started its first network action yet leaves
    // QtNetwork objects alive without a parent job.  The callbacks guard the
    // generation counters, so stale results are simply ignored.
    Task* raw = old.get();
    m_retiredTasks.append(old);
    connect(raw, &Task::finished, this, [this, raw] {
        for (int i = 0; i < m_retiredTasks.size(); ++i) {
            if (m_retiredTasks.at(i).get() == raw) {
                m_retiredTasks.removeAt(i);
                break;
            }
        }
    });
}

void ResourceBrowserController::resetTransientTasks()
{
    ++m_searchGeneration;
    ++m_detailGeneration;
    abortTask(m_searchTask);
    abortTask(m_versionsTask);
    abortTask(m_infoTask);
    m_searching = false;
    m_versionsLoading = false;
    m_infoLoading = false;
}

void ResourceBrowserController::clearCurrentDetails()
{
    ++m_detailGeneration;
    abortTask(m_versionsTask);
    abortTask(m_infoTask);
    m_versionsLoading = false;
    m_infoLoading = false;
    m_currentPack.reset();
    m_currentRow = -1;
    m_versions.clear();
    m_selectedVersionIndex = -1;
    detailsChanged();
    versionsChanged();
    selectedVersionChanged();
}

void ResourceBrowserController::resetSearchState()
{
    m_searching = false;
    m_canLoadMore = false;
    m_error.clear();
    m_nextOffset = 0;
    searchStateChanged();
}

void ResourceBrowserController::updateSortMethods()
{
    m_sortMethods = apiForProvider(m_provider)->getSortingMethods();
    std::sort(m_sortMethods.begin(), m_sortMethods.end(),
              [](const ResourceAPI::SortingMethod& a, const ResourceAPI::SortingMethod& b) { return a.index < b.index; });
    m_sortIndex = 0;
}

void ResourceBrowserController::setBusy(bool busy, const QString& text, double progress)
{
    if (m_busy == busy && m_busyText == text && qFuzzyCompare(m_progress + 1.0, progress + 1.0))
        return;
    m_busy = busy;
    m_busyText = text;
    m_progress = progress;
    busyChanged();
}

void ResourceBrowserController::reportError(const QString& title, const QString& message)
{
    errorOccurred(title, message.isEmpty() ? tr("An unknown error occurred.") : message);
}

ResourceFolderModel* ResourceBrowserController::targetModel() const
{
    if (!m_instance)
        return nullptr;
    if (m_kind == QStringLiteral("mods"))
        return m_instance->loaderModList();
    if (m_kind == QStringLiteral("resourcepacks"))
        return m_instance->resourcePackList();
    if (m_kind == QStringLiteral("shaderpacks"))
        return m_instance->shaderPackList();
    if (m_kind == QStringLiteral("datapacks"))
        return m_instance->dataPackList();
    return nullptr;
}

QString ResourceBrowserController::folderFilter() const
{
    if (m_kind == QStringLiteral("mods"))
        return tr("Mods (*.jar *.zip *.litemod *.nilmod)");
    return tr("Archives (*.zip)");
}

void ResourceBrowserController::updateSelectionInfo()
{
    QHash<QString, QString> selected;
    for (auto it = m_selection.constBegin(); it != m_selection.constEnd(); ++it) {
        const Selection& selection = it.value();
        if (selection.provider != m_provider || !selection.pack)
            continue;
        selected.insert(selection.pack->addonId.toString(), selectionVersionLabel(selection.version));
    }
    m_results->setSelectionInfo(selected);
}

void ResourceBrowserController::updateInstalledInfo()
{
    QHash<QString, QString> labels;
    m_installedFileIds.clear();
    if (m_instance) {
        if (auto* folder = targetModel()) {
            const auto provider = resourceProvider(m_provider);
            for (int i = 0; i < folder->rowCount(); ++i) {
                Resource& resource = folder->at(i);
                const auto meta = resource.metadata();
                if (!meta || meta->provider != provider)
                    continue;
                const QString addonId = meta->projectId.toString();
                if (addonId.isEmpty())
                    continue;
                const QString fileId = meta->version().toString();
                m_installedFileIds.insert(addonId, fileId);
                labels.insert(addonId, meta->versionNumber.isEmpty() ? fileId : meta->versionNumber);
            }
        }
    }
    m_results->setInstalledInfo(labels);
}

void ResourceBrowserController::clearSelection()
{
    m_selection.clear();
    m_selectionOrder.clear();
    updateSelectionInfo();
    selectionChanged();
}

void ResourceBrowserController::selectDefaultVersion()
{
    if (m_versions.isEmpty()) {
        m_selectedVersionIndex = -1;
        return;
    }
    int index = -1;
    if (m_currentPack) {
        const QString key = selectionKey(m_provider, m_currentPack->addonId.toString());
        auto it = m_selection.constFind(key);
        if (it != m_selection.constEnd() && !it.value().version.fileId.toString().isEmpty()) {
            const QString wantedFileId = it.value().version.fileId.toString();
            for (int i = 0; i < m_versions.size(); ++i) {
                if (m_versions.at(i).fileId.toString() == wantedFileId) {
                    index = i;
                    break;
                }
            }
        }
    }
    if (index < 0) {
        for (int i = 0; i < m_versions.size(); ++i) {
            if (m_versions.at(i).versionType.value() == ModPlatform::IndexedVersionTypeValue::Release) {
                index = i;
                break;
            }
        }
    }
    if (index < 0)
        index = 0;
    m_selectedVersionIndex = index;
}

void ResourceBrowserController::openFor(const QString& kind)
{
    if (m_busy) {
        reportError(tr("Download in progress"), tr("Wait for the current download to finish."));
        return;
    }
    if (!m_instance)
        return;

    if (kind == QStringLiteral("mods") && static_cast<quint16>(instanceLoaders()) == 0U) {
        reportError(tr("Mod loader required"),
                    tr("This instance has no mod loader installed. Add Fabric, Forge, NeoForge or Quilt before downloading mods."));
        return;
    }

    if (kind == QStringLiteral("mods")) {
        m_kind = kind;
        m_type = ModPlatform::ResourceType::Mod;
        m_label = tr("mods");
        m_singular = tr("mod");
    } else if (kind == QStringLiteral("resourcepacks")) {
        m_kind = kind;
        m_type = ModPlatform::ResourceType::ResourcePack;
        m_label = tr("resource packs");
        m_singular = tr("resource pack");
    } else if (kind == QStringLiteral("shaderpacks")) {
        m_kind = kind;
        m_type = ModPlatform::ResourceType::ShaderPack;
        m_label = tr("shader packs");
        m_singular = tr("shader pack");
    } else if (kind == QStringLiteral("datapacks")) {
        m_kind = kind;
        m_type = ModPlatform::ResourceType::DataPack;
        m_label = tr("data packs");
        m_singular = tr("data pack");
    } else {
        return;
    }

    resetTransientTasks();
    m_results->clear();
    m_selection.clear();
    m_selectionOrder.clear();
    m_pendingInstallItems.clear();
    clearCurrentDetails();

    m_providers.clear();
    {
        const auto loaders = instanceLoaders();
        bool includeModrinth = true;
        bool includeFlame = (APPLICATION->capabilities() & Application::SupportsFlame) != 0;
        if (m_type == ModPlatform::ResourceType::Mod && static_cast<quint16>(loaders) != 0U) {
            includeModrinth = ModrinthAPI::validateModLoaders(loaders);
            includeFlame = includeFlame && FlameAPI::validateModLoaders(loaders);
        }
        if (includeModrinth) {
            QVariantMap modrinth;
            modrinth.insert(QStringLiteral("id"), QStringLiteral("modrinth"));
            modrinth.insert(QStringLiteral("name"), QStringLiteral("Modrinth"));
            m_providers.append(modrinth);
        }
        if (includeFlame) {
            QVariantMap flame;
            flame.insert(QStringLiteral("id"), QStringLiteral("curseforge"));
            flame.insert(QStringLiteral("name"), QStringLiteral("CurseForge"));
            m_providers.append(flame);
        }
        if (m_providers.isEmpty()) {
            QVariantMap fallback;
            fallback.insert(QStringLiteral("id"), QStringLiteral("modrinth"));
            fallback.insert(QStringLiteral("name"), QStringLiteral("Modrinth"));
            m_providers.append(fallback);
        }
    }

    bool providerValid = false;
    for (const QVariant& entry : std::as_const(m_providers)) {
        if (entry.toMap().value(QStringLiteral("id")).toString() == m_provider) {
            providerValid = true;
            break;
        }
    }
    if (!providerValid && !m_providers.isEmpty())
        m_provider = m_providers.first().toMap().value(QStringLiteral("id")).toString();

    m_query.clear();
    m_error.clear();
    m_searching = false;
    m_canLoadMore = false;
    m_nextOffset = 0;
    updateSortMethods();
    updateInstalledInfo();
    updateSelectionInfo();

    resourceKindChanged();
    providersChanged();
    providerChanged();
    sortChanged();
    queryChanged();
    searchStateChanged();
    detailsChanged();
    versionsChanged();
    selectedVersionChanged();
    selectionChanged();

    openRequested();
    startSearch(true);
}

void ResourceBrowserController::close()
{
    resetTransientTasks();
    searchStateChanged();
    versionsChanged();
}

void ResourceBrowserController::setProvider(const QString& provider)
{
    if (provider == m_provider)
        return;
    bool valid = false;
    for (const QVariant& entry : std::as_const(m_providers)) {
        if (entry.toMap().value(QStringLiteral("id")).toString() == provider) {
            valid = true;
            break;
        }
    }
    if (!valid)
        return;

    ++m_searchGeneration;
    abortTask(m_searchTask);
    clearCurrentDetails();
    m_results->clear();
    m_provider = provider;
    m_error.clear();
    m_searching = false;
    m_canLoadMore = false;
    m_nextOffset = 0;
    updateSortMethods();
    updateInstalledInfo();
    updateSelectionInfo();
    providerChanged();
    sortChanged();
    searchStateChanged();
    selectionChanged();
    startSearch(true);
}

void ResourceBrowserController::search(const QString& query)
{
    const QString trimmed = query.trimmed();
    const bool same = trimmed == m_query;
    if (!same) {
        m_query = trimmed;
        queryChanged();
    }
    if (same && !m_error.isEmpty()) {
        startSearch(true);
        return;
    }
    if (same && !m_searching && m_results->count() > 0)
        return;
    startSearch(true);
}

void ResourceBrowserController::refresh()
{
    startSearch(true);
}

void ResourceBrowserController::setSortIndex(int index)
{
    if (index < 0 || index >= m_sortMethods.size() || index == m_sortIndex)
        return;
    m_sortIndex = index;
    sortChanged();
    startSearch(true);
}

void ResourceBrowserController::loadMore()
{
    if (m_searching || !m_canLoadMore)
        return;
    startSearch(false);
}

void ResourceBrowserController::startSearch(bool reset)
{
    if (!m_instance)
        return;
    if (m_searching && !reset)
        return;

    if (reset) {
        ++m_searchGeneration;
        abortTask(m_searchTask);
        clearCurrentDetails();
        m_results->clear();
        m_results->setInstalledInfo({});
        m_results->setSelectionInfo({});
        m_nextOffset = 0;
        m_error.clear();
        m_canLoadMore = false;
    }

    const ResourceAPI* api = apiForProvider(m_provider);
    if (!api)
        return;

    ResourceAPI::SearchArgs args;
    args.type = m_type;
    args.offset = m_nextOffset;
    if (!m_query.isEmpty())
        args.search = m_query;
    if (m_sortIndex >= 0 && m_sortIndex < m_sortMethods.size())
        args.sorting = m_sortMethods.at(m_sortIndex);

    const QString mcVersion = minecraftVersion();
    const bool hasMcVersion = !mcVersion.isEmpty();
    if (hasMcVersion)
        args.versions = std::vector<Version>{ Version(mcVersion) };
    if (m_type == ModPlatform::ResourceType::Mod) {
        const auto loaders = instanceLoaders();
        if (static_cast<quint16>(loaders) != 0U && loadersSupported(m_provider, loaders))
            args.loaders = loaders;
    } else if (m_type == ModPlatform::ResourceType::DataPack) {
        args.loaders = ModPlatform::ModLoaderType::DataPack;
    }

    m_searching = true;
    searchStateChanged();

    QPointer<ResourceBrowserController> self(this);
    const quint64 generation = m_searchGeneration;
    ResourceAPI::Callback<QList<ModPlatform::IndexedPack::Ptr>> callbacks;

    callbacks.onSucceed = [self, generation](QList<ModPlatform::IndexedPack::Ptr>& packs) {
        if (!self || self->m_destroying || generation != self->m_searchGeneration)
            return;
        self->m_searching = false;
        self->releaseTask(self->m_searchTask);
        self->m_nextOffset += static_cast<int>(packs.size());
        self->m_canLoadMore = packs.size() >= kPageSize;
        self->m_results->append(packs);
        self->updateInstalledInfo();
        self->updateSelectionInfo();
        self->searchStateChanged();
    };
    callbacks.onFail = [self, generation](const QString& reason, int) {
        if (!self || self->m_destroying || generation != self->m_searchGeneration)
            return;
        self->m_searching = false;
        self->m_canLoadMore = false;
        self->m_error = reason.isEmpty() ? tr("Could not load projects.") : reason;
        self->releaseTask(self->m_searchTask);
        self->searchStateChanged();
    };
    callbacks.onAbort = [self, generation]() {
        if (!self || self->m_destroying || generation != self->m_searchGeneration)
            return;
        self->m_searching = false;
        self->releaseTask(self->m_searchTask);
        self->searchStateChanged();
    };

    Task::Ptr task = api->searchProjects(args, callbacks);
    if (!task) {
        if (m_searching) {
            m_searching = false;
            if (m_error.isEmpty())
                m_error = tr("Could not start the search.");
            searchStateChanged();
        }
        return;
    }
    m_searchTask = task;
    task->start();
}

QList<ModPlatform::IndexedVersion> ResourceBrowserController::filterVersions(const QVector<ModPlatform::IndexedVersion>& raw) const
{
    QList<ModPlatform::IndexedVersion> out;
    const QString mcVersion = minecraftVersion();
    const auto loaders = (m_type == ModPlatform::ResourceType::Mod && loadersSupported(m_provider, instanceLoaders()))
                              ? instanceLoaders()
                              : ModPlatform::ModLoaderTypes(0);

    for (const auto& version : raw) {
        if (version.downloadUrl.isEmpty())
            continue;
        if (!mcVersion.isEmpty() && !version.mcVersion.isEmpty() && !version.mcVersion.contains(mcVersion))
            continue;
        if (static_cast<quint16>(loaders) != 0U && version.loaders != 0U && !version.loaders.testAnyFlags(loaders))
            continue;
        out.append(version);
    }
    return out;
}

void ResourceBrowserController::applyVersions(const ModPlatform::IndexedPack::Ptr& pack,
                                              QList<ModPlatform::IndexedVersion> versions)
{
    if (!pack)
        return;
    pack->versions = versions;
    pack->versionsLoaded = true;
    const int row = m_results->indexOfAddon(pack->addonId.toString());
    if (row >= 0)
        m_results->notifyRow(row);

    if (m_currentPack && m_currentPack->addonId == pack->addonId) {
        m_versions = std::move(versions);
        m_versionsLoading = false;
        selectDefaultVersion();
        versionsChanged();
        selectedVersionChanged();
    }
}

void ResourceBrowserController::fetchVersions(const ModPlatform::IndexedPack::Ptr& pack, quint64 generation)
{
    if (!pack)
        return;
    const ResourceAPI* api = apiForProvider(m_provider);
    if (!api)
        return;

    ResourceAPI::VersionSearchArgs args;
    args.pack = pack;
    args.resourceType = m_type;
    const QString mcVersion = minecraftVersion();
    if (!mcVersion.isEmpty())
        args.mcVersions = std::vector<Version>{ Version(mcVersion) };
    if (m_type == ModPlatform::ResourceType::Mod) {
        const auto loaders = instanceLoaders();
        if (static_cast<quint16>(loaders) != 0U && loadersSupported(m_provider, loaders))
            args.loaders = loaders;
    } else if (m_type == ModPlatform::ResourceType::DataPack) {
        args.loaders = ModPlatform::ModLoaderType::DataPack;
    }

    QPointer<ResourceBrowserController> self(this);
    ResourceAPI::Callback<QVector<ModPlatform::IndexedVersion>> callbacks;
    callbacks.onSucceed = [self, generation, pack](QVector<ModPlatform::IndexedVersion>& raw) {
        if (!self || self->m_destroying || generation != self->m_detailGeneration)
            return;
        self->releaseTask(self->m_versionsTask);
        const auto filtered = self->filterVersions(raw);
        self->applyVersions(pack, filtered);
    };
    callbacks.onFail = [self, generation, pack](const QString& reason, int) {
        if (!self || self->m_destroying || generation != self->m_detailGeneration)
            return;
        self->releaseTask(self->m_versionsTask);
        if (self->m_currentPack && self->m_currentPack->addonId == pack->addonId) {
            self->m_versionsLoading = false;
            self->m_versions.clear();
            self->m_selectedVersionIndex = -1;
            self->versionsChanged();
            self->selectedVersionChanged();
        }
        self->reportError(tr("Could not load versions"), reason);
    };
    callbacks.onAbort = [self, generation]() {
        if (!self || self->m_destroying || generation != self->m_detailGeneration)
            return;
        self->releaseTask(self->m_versionsTask);
    };

    Task::Ptr task = api->getProjectVersions(args, callbacks);
    if (!task) {
        if (m_currentPack && m_currentPack->addonId == pack->addonId) {
            m_versionsLoading = false;
            versionsChanged();
        }
        return;
    }
    m_versionsTask = task;
    task->start();
}

void ResourceBrowserController::fetchInfo(const ModPlatform::IndexedPack::Ptr& pack, quint64 generation)
{
    if (!pack)
        return;
    if (m_provider != QStringLiteral("modrinth") || pack->extraDataLoaded) {
        m_infoLoading = false;
        detailsChanged();
        return;
    }

    const ResourceAPI* api = apiForProvider(m_provider);
    if (!api)
        return;

    QPointer<ResourceBrowserController> self(this);
    ResourceAPI::Callback<ModPlatform::IndexedPack::Ptr> callbacks;
    callbacks.onSucceed = [self, generation, pack](ModPlatform::IndexedPack::Ptr&) {
        if (!self || self->m_destroying || generation != self->m_detailGeneration)
            return;
        self->releaseTask(self->m_infoTask);
        pack->extraDataLoaded = true;
        if (self->m_currentPack && self->m_currentPack->addonId == pack->addonId) {
            self->m_infoLoading = false;
            const int row = self->m_results->indexOfAddon(pack->addonId.toString());
            if (row >= 0)
                self->m_results->notifyRow(row);
            self->detailsChanged();
        }
    };
    callbacks.onFail = [self, generation, pack](const QString&, int) {
        if (!self || self->m_destroying || generation != self->m_detailGeneration)
            return;
        self->releaseTask(self->m_infoTask);
        if (self->m_currentPack && self->m_currentPack->addonId == pack->addonId) {
            self->m_infoLoading = false;
            self->detailsChanged();
        }
    };
    callbacks.onAbort = [self, generation]() {
        if (!self || self->m_destroying || generation != self->m_detailGeneration)
            return;
        self->releaseTask(self->m_infoTask);
    };

    ResourceAPI::ProjectInfoArgs args{ .pack = pack };
    Task::Ptr task = api->getProjectInfo(args, callbacks);
    if (!task) {
        m_infoLoading = false;
        detailsChanged();
        return;
    }
    m_infoTask = task;
    task->start();
}

void ResourceBrowserController::selectResult(const QString& addonId)
{
    const int row = m_results->indexOfAddon(addonId);
    if (row < 0)
        return;
    auto pack = m_results->packAt(row);
    if (!pack)
        return;
    if (m_currentPack && m_currentPack->addonId == pack->addonId)
        return;

    ++m_detailGeneration;
    const quint64 generation = m_detailGeneration;
    abortTask(m_versionsTask);
    abortTask(m_infoTask);

    m_currentPack = pack;
    m_currentRow = row;
    m_versionsLoading = !pack->versionsLoaded;
    m_infoLoading = (m_provider == QStringLiteral("modrinth") && !pack->extraDataLoaded);
    if (pack->versionsLoaded) {
        m_versions = pack->versions;
        selectDefaultVersion();
    } else {
        m_versions.clear();
        m_selectedVersionIndex = -1;
    }

    detailsChanged();
    versionsChanged();
    selectedVersionChanged();

    if (!pack->versionsLoaded)
        fetchVersions(pack, generation);
    if (m_infoLoading)
        fetchInfo(pack, generation);
}

void ResourceBrowserController::setSelectedVersionIndex(int index)
{
    if (index == m_selectedVersionIndex)
        return;
    if (index < 0) {
        if (m_versions.isEmpty())
            index = -1;
        else
            return;
    }
    if (index >= m_versions.size())
        return;
    m_selectedVersionIndex = index;
    if (m_currentPack) {
        const QString key = selectionKey(m_provider, m_currentPack->addonId.toString());
        auto it = m_selection.find(key);
        if (it != m_selection.end()) {
            it.value().version = m_versions.at(index);
            updateSelectionInfo();
            selectionChanged();
        }
    }
    selectedVersionChanged();
}

void ResourceBrowserController::toggleSelected()
{
    if (!m_currentPack || m_selectedVersionIndex < 0 || m_selectedVersionIndex >= m_versions.size())
        return;
    const QString key = selectionKey(m_provider, m_currentPack->addonId.toString());
    if (m_selection.contains(key)) {
        m_selection.remove(key);
        m_selectionOrder.removeAll(key);
    } else {
        Selection selection;
        selection.pack = m_currentPack;
        selection.version = m_versions.at(m_selectedVersionIndex);
        selection.provider = m_provider;
        selection.key = key;
        selection.reason = QStringLiteral("standalone");
        m_selection.insert(key, selection);
        m_selectionOrder.append(key);
    }
    updateSelectionInfo();
    selectionChanged();
}

void ResourceBrowserController::removeSelected(const QString& key)
{
    if (!m_selection.remove(key))
        return;
    m_selectionOrder.removeAll(key);
    updateSelectionInfo();
    selectionChanged();
}

void ResourceBrowserController::installFromDisk()
{
    if (m_busy)
        return;
    auto* folder = targetModel();
    if (!folder)
        return;
    const QStringList files = QFileDialog::getOpenFileNames(QApplication::activeWindow(),
                                                          tr("Add %1").arg(m_label),
                                                          folder->dir().absolutePath(), folderFilter());
    if (files.isEmpty())
        return;
    int installed = 0;
    for (const QString& path : files) {
        if (folder->installResource(path))
            ++installed;
    }
    if (installed > 0) {
        folder->update();
        resourcesChanged();
        toastRequested(tr("Added %n file(s) from disk", "", installed));
    }
}

void ResourceBrowserController::installSelected()
{
    if (m_busy || m_selectionOrder.isEmpty())
        return;
    auto* folder = targetModel();
    if (!folder) {
        reportError(tr("Cannot install"), tr("The target folder is not available."));
        return;
    }

    QList<Selection> items;
    for (const QString& key : m_selectionOrder) {
        auto it = m_selection.constFind(key);
        if (it != m_selection.constEnd())
            items.append(it.value());
    }
    if (items.isEmpty())
        return;

    const bool depsEnabled = m_kind == QStringLiteral("mods") &&
                             !APPLICATION->settings()->get("ModDependenciesDisabled").toBool() &&
                             m_instance && m_instance->getPackProfile() && !minecraftVersion().isEmpty();
    if (depsEnabled) {
        auto* modFolder = dynamic_cast<ModFolderModel*>(folder);
        if (modFolder) {
            QList<std::shared_ptr<GetModDependenciesTask::PackDependency>> selected;
            for (const auto& item : items)
                selected.append(std::make_shared<GetModDependenciesTask::PackDependency>(item.pack, item.version));

            auto deps = makeShared<GetModDependenciesTask>(m_instance, modFolder, selected);
            GetModDependenciesTask* raw = deps.get();
            m_depsTask = deps;
            m_pendingInstallItems = items;
            setBusy(true, tr("Resolving dependencies…"), -1.0);

            connect(raw, &Task::succeeded, this, [this, raw] {
                releaseTask(m_depsTask);
                QList<Selection> all = m_pendingInstallItems;
                m_pendingInstallItems.clear();
                for (const auto& dep : raw->getDependecies()) {
                    if (!dep || !dep->pack || dep->version.downloadUrl.isEmpty())
                        continue;
                    Selection selection;
                    selection.pack = dep->pack;
                    selection.version = dep->version;
                    selection.provider = providerId(dep->pack->provider);
                    selection.key = selection.provider + QLatin1Char(':') + dep->pack->addonId.toString();
                    selection.reason = QStringLiteral("dependency");
                    all.append(selection);
                }
                startDownloads(all);
            });
            connect(raw, &Task::failed, this, [this](const QString& reason) {
                releaseTask(m_depsTask);
                m_pendingInstallItems.clear();
                finishInstall(false, reason, 0);
            });
            raw->start();
            return;
        }
    }

    startDownloads(items);
}

void ResourceBrowserController::startDownloads(const QList<Selection>& items)
{
    auto* folder = targetModel();
    if (!folder || items.isEmpty()) {
        finishInstall(true, QString(), 0);
        return;
    }

    auto batch = makeShared<SequentialTask>(tr("Download resources"));
    const bool isIndexed = !APPLICATION->settings()->get("ModMetadataDisabled").toBool();
    int count = 0;
    for (const auto& item : items) {
        if (!item.pack || item.version.downloadUrl.isEmpty())
            continue;
        batch->addTask(makeShared<ResourceDownloadTask>(item.pack, item.version, folder, isIndexed, item.reason));
        ++count;
    }
    if (count == 0) {
        finishInstall(true, QString(), 0);
        return;
    }

    SequentialTask* raw = batch.get();
    m_installTask = batch;
    setBusy(true, tr("Downloading %n resource(s)…", "", count), -1.0);

    connect(raw, &Task::progress, this, [this](qint64 current, qint64 total) {
        if (total > 0)
            m_progress = static_cast<double>(current) / static_cast<double>(total);
        else
            m_progress = -1.0;
        busyChanged();
    });
    connect(raw, &Task::status, this, [this](const QString& status) {
        if (status.isEmpty())
            return;
        m_busyText = status;
        busyChanged();
    });
    connect(raw, &Task::succeeded, this, [this, count] {
        releaseTask(m_installTask);
        finishInstall(true, QString(), count);
    });
    connect(raw, &Task::failed, this, [this, count](const QString& reason) {
        releaseTask(m_installTask);
        finishInstall(false, reason, count);
    });
    raw->start();
}

void ResourceBrowserController::finishInstall(bool success, const QString& reason, int count)
{
    m_pendingInstallItems.clear();
    if (!success) {
        setBusy(false);
        reportError(tr("Download failed"),
                    reason.isEmpty() ? tr("The download could not be completed.") : reason);
        return;
    }
    setBusy(false);
    if (auto* folder = targetModel())
        folder->update();
    clearSelection();
    updateInstalledInfo();
    versionsChanged();
    resourcesChanged();
    installSucceeded();
    if (count > 0)
        toastRequested(tr("Installed %n resource(s)", "", count));
}

void ResourceBrowserController::cancelOperation()
{
    if (!m_depsTask && !m_installTask)
        return;
    if (m_depsTask) {
        auto task = m_depsTask;
        m_depsTask.reset();
        task->disconnect(this);
        if (task->isRunning())
            task->abort();
        QTimer::singleShot(0, this, [task]() mutable { task.reset(); });
    }
    if (m_installTask) {
        auto task = m_installTask;
        m_installTask.reset();
        task->disconnect(this);
        if (task->isRunning())
            task->abort();
        QTimer::singleShot(0, this, [task]() mutable { task.reset(); });
    }
    m_pendingInstallItems.clear();
    setBusy(false);
    toastRequested(tr("Download cancelled"));
}

void ResourceBrowserController::openUrl(const QString& urlText)
{
    const QUrl url(urlText);
    if (!url.isValid() || (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https")))
        return;
    DesktopServices::openUrl(url);
}

void ResourceBrowserController::openSelectedWebsite()
{
    if (m_currentPack)
        openUrl(m_currentPack->websiteUrl);
}

void ResourceBrowserController::openSelectedIssues()
{
    if (m_currentPack)
        openUrl(m_currentPack->extraData.issuesUrl);
}

void ResourceBrowserController::openSelectedSource()
{
    if (m_currentPack)
        openUrl(m_currentPack->extraData.sourceUrl);
}

void ResourceBrowserController::openSelectedWiki()
{
    if (m_currentPack)
        openUrl(m_currentPack->extraData.wikiUrl);
}
