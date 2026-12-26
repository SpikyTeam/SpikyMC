// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML controller for browsing and selecting Modrinth/CurseForge modpacks.
 */

#include "ModpackBrowserController.h"

#include <algorithm>
#include <vector>

#include <QFileInfo>
#include <QPointer>
#include <QTextDocument>
#include <QTimer>
#include <QUrl>

#include "Application.h"
#include "DesktopServices.h"
#include "Markdown.h"
#include "modplatform/flame/FlameAPI.h"
#include "modplatform/modrinth/ModrinthAPI.h"
#include "net/ApiRequest.h"
#include "net/NetJob.h"
#include "tasks/Task.h"

namespace {
QString plainText(const QString& text, bool markdown, bool multiline)
{
    if (text.isEmpty())
        return {};
    const QString html = markdown ? markdownToHTML(text) : text;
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

QString authorNames(const ModPlatform::IndexedPack& pack)
{
    QStringList names;
    names.reserve(pack.authors.size());
    for (const auto& author : pack.authors) {
        if (!author.name.isEmpty())
            names.append(author.name);
    }
    return names.join(QStringLiteral(", "));
}

bool allowedIconSuffix(const QString& suffix)
{
    static const QStringList suffixes = { QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
                                          QStringLiteral("bmp"), QStringLiteral("gif"), QStringLiteral("webp") };
    return suffixes.contains(suffix);
}

constexpr int kPageSize = 25;
}  // namespace

ModpackBrowserController::ModpackBrowserController(QObject* parent)
    : QObject(parent), m_results(new ModPlatformResultModel(this))
{
}

ModpackBrowserController::~ModpackBrowserController()
{
    m_destroying = true;
    ++m_searchGeneration;
    ++m_detailGeneration;
    for (Task::Ptr* slot : { &m_searchTask, &m_versionsTask, &m_infoTask, &m_logoTask }) {
        auto old = *slot;
        slot->reset();
        if (old) {
            old->disconnect(this);
            if (old->isRunning())
                old->abort();
        }
    }
}

QString ModpackBrowserController::providerId(ModPlatform::ResourceProvider provider)
{
    return provider == ModPlatform::ResourceProvider::FLAME ? QStringLiteral("curseforge") : QStringLiteral("modrinth");
}

const ResourceAPI* ModpackBrowserController::apiForProvider(const QString& id)
{
    if (id == QStringLiteral("curseforge"))
        return &FlameAPI::get();
    return &ModrinthAPI::get();
}

QString ModpackBrowserController::providerDisplayName(const QString& id)
{
    return id == QStringLiteral("curseforge") ? QStringLiteral("CurseForge") : QStringLiteral("Modrinth");
}

QVariantList ModpackBrowserController::sortOptions() const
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

QString ModpackBrowserController::selectedAddonId() const
{
    return m_currentPack ? m_currentPack->addonId.toString() : QString();
}

QString ModpackBrowserController::selectedName() const
{
    return m_currentPack ? m_currentPack->name : QString();
}

QString ModpackBrowserController::selectedAuthor() const
{
    return m_currentPack ? authorNames(*m_currentPack) : QString();
}

QString ModpackBrowserController::selectedDescription() const
{
    return m_currentPack ? plainText(m_currentPack->description, false, false) : QString();
}

QString ModpackBrowserController::selectedBody() const
{
    if (!m_currentPack || m_currentPack->extraData.body.isEmpty())
        return {};
    return plainText(m_currentPack->extraData.body, m_provider != QStringLiteral("curseforge"), true);
}

QString ModpackBrowserController::selectedWebsiteUrl() const
{
    return m_currentPack ? m_currentPack->websiteUrl : QString();
}

QString ModpackBrowserController::selectedIssuesUrl() const
{
    return m_currentPack ? m_currentPack->extraData.issuesUrl : QString();
}

QString ModpackBrowserController::selectedSourceUrl() const
{
    return m_currentPack ? m_currentPack->extraData.sourceUrl : QString();
}

QString ModpackBrowserController::selectedWikiUrl() const
{
    return m_currentPack ? m_currentPack->extraData.wikiUrl : QString();
}

QString ModpackBrowserController::selectedLogoUrl() const
{
    return m_currentPack ? m_currentPack->logoUrl : QString();
}

bool ModpackBrowserController::selectedArchived() const
{
    return m_currentPack && m_currentPack->extraDataLoaded && m_currentPack->extraData.status == QStringLiteral("archived");
}

QVariantList ModpackBrowserController::versions() const
{
    QVariantList out;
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
        out.append(map);
    }
    return out;
}

ModPlatform::IndexedVersion ModpackBrowserController::currentVersion() const
{
    if (m_selectedVersionIndex < 0 || m_selectedVersionIndex >= m_versions.size())
        return {};
    return m_versions.at(m_selectedVersionIndex);
}

QString ModpackBrowserController::selectedVersionName() const
{
    const auto version = currentVersion();
    if (!version.version.isEmpty())
        return version.version;
    if (!version.versionNumber.isEmpty())
        return version.versionNumber;
    return version.fileName;
}

QString ModpackBrowserController::selectedVersionId() const
{
    return currentVersion().fileId.toString();
}

QString ModpackBrowserController::selectedDownloadUrl() const
{
    return currentVersion().downloadUrl;
}

QString ModpackBrowserController::selectedFileName() const
{
    return currentVersion().fileName;
}

bool ModpackBrowserController::canInstall() const
{
    return m_currentPack && m_selectedVersionIndex >= 0 && m_selectedVersionIndex < m_versions.size() &&
           !m_versions.at(m_selectedVersionIndex).downloadUrl.isEmpty();
}

QString ModpackBrowserController::iconKey() const
{
    if (!m_currentPack)
        return {};
    return QStringLiteral("modpack_%1_%2").arg(m_provider, m_currentPack->addonId.toString());
}

QString ModpackBrowserController::iconInstallName() const
{
    if (!m_currentPack || m_iconPath.isEmpty())
        return {};
    const QString suffix = m_iconSuffix.isEmpty() ? QStringLiteral("png") : m_iconSuffix;
    return iconKey() + QLatin1Char('.') + suffix;
}

void ModpackBrowserController::releaseTask(Task::Ptr& task)
{
    auto old = task;
    task.reset();
    if (old)
        QTimer::singleShot(0, this, [old]() mutable { old.reset(); });
}

void ModpackBrowserController::abortTask(Task::Ptr& task)
{
    auto old = task;
    task.reset();
    if (!old)
        return;
    old->disconnect(this);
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

void ModpackBrowserController::clearDetails()
{
    ++m_detailGeneration;
    abortTask(m_versionsTask);
    abortTask(m_infoTask);
    abortTask(m_logoTask);
    m_versionsLoading = false;
    m_infoLoading = false;
    m_currentPack.reset();
    m_versions.clear();
    m_selectedVersionIndex = -1;
    m_iconPath.clear();
    m_iconSuffix.clear();
    detailsChanged();
    versionsChanged();
    selectedVersionChanged();
    selectedChanged();
}

void ModpackBrowserController::updateSortMethods()
{
    m_sortMethods = apiForProvider(m_provider)->getSortingMethods();
    if (m_provider == QStringLiteral("curseforge")) {
        m_sortMethods.removeIf([](const ResourceAPI::SortingMethod& method) { return method.index > 6U; });
    }
    std::sort(m_sortMethods.begin(), m_sortMethods.end(),
              [](const ResourceAPI::SortingMethod& a, const ResourceAPI::SortingMethod& b) { return a.index < b.index; });
    m_sortIndex = 0;
}

void ModpackBrowserController::open()
{
    ++m_searchGeneration;
    ++m_detailGeneration;
    abortTask(m_searchTask);
    abortTask(m_versionsTask);
    abortTask(m_infoTask);
    abortTask(m_logoTask);
    m_searching = false;
    m_canLoadMore = false;
    m_nextOffset = 0;
    m_error.clear();
    m_query.clear();
    m_results->clear();

    m_providers.clear();
    {
        QVariantMap modrinth;
        modrinth.insert(QStringLiteral("id"), QStringLiteral("modrinth"));
        modrinth.insert(QStringLiteral("name"), QStringLiteral("Modrinth"));
        m_providers.append(modrinth);
        if (APPLICATION->capabilities() & Application::SupportsFlame) {
            QVariantMap flame;
            flame.insert(QStringLiteral("id"), QStringLiteral("curseforge"));
            flame.insert(QStringLiteral("name"), QStringLiteral("CurseForge"));
            m_providers.append(flame);
        }
    }
    if (m_provider != QStringLiteral("modrinth") && m_provider != QStringLiteral("curseforge"))
        m_provider = QStringLiteral("modrinth");
    if (m_provider == QStringLiteral("curseforge") && !(APPLICATION->capabilities() & Application::SupportsFlame))
        m_provider = QStringLiteral("modrinth");

    clearDetails();
    updateSortMethods();
    providersChanged();
    providerChanged();
    sortChanged();
    queryChanged();
    searchStateChanged();
    startSearch(true);
}

void ModpackBrowserController::close()
{
    ++m_searchGeneration;
    ++m_detailGeneration;
    abortTask(m_searchTask);
    abortTask(m_versionsTask);
    abortTask(m_infoTask);
    abortTask(m_logoTask);
    m_searching = false;
    m_versionsLoading = false;
    m_infoLoading = false;
    searchStateChanged();
    versionsChanged();
    detailsChanged();
}

void ModpackBrowserController::openProject(const QString& provider, const QString& addonId)
{
    if (addonId.trimmed().isEmpty())
        return;
    const QString requested = provider.trimmed().toLower();
    QString target = QStringLiteral("modrinth");
    if (requested == QStringLiteral("curseforge") || requested == QStringLiteral("flame")) {
        if (APPLICATION->capabilities() & Application::SupportsFlame)
            target = QStringLiteral("curseforge");
    }

    ++m_searchGeneration;
    abortTask(m_searchTask);
    clearDetails();
    m_results->clear();
    m_provider = target;
    m_query.clear();
    m_error.clear();
    m_searching = true;
    m_canLoadMore = false;
    m_nextOffset = 0;
    updateSortMethods();
    emit providerChanged();
    emit sortChanged();
    emit queryChanged();
    emit searchStateChanged();

    auto pack = std::make_shared<ModPlatform::IndexedPack>();
    pack->addonId = addonId.trimmed();
    pack->provider = target == QStringLiteral("curseforge") ? ModPlatform::ResourceProvider::FLAME
                                                           : ModPlatform::ResourceProvider::MODRINTH;
    pack->resourceType = ModPlatform::ResourceType::Modpack;

    const ResourceAPI* api = apiForProvider(m_provider);
    if (!api) {
        m_searching = false;
        m_error = tr("The selected provider is not available.");
        searchStateChanged();
        return;
    }

    QPointer<ModpackBrowserController> self(this);
    const quint64 generation = m_searchGeneration;
    ResourceAPI::Callback<ModPlatform::IndexedPack::Ptr> callbacks;
    callbacks.onSucceed = [self, generation, addonId](ModPlatform::IndexedPack::Ptr& result) {
        if (!self || self->m_destroying || generation != self->m_searchGeneration)
            return;
        self->m_searching = false;
        self->releaseTask(self->m_searchTask);
        self->m_results->clear();
        self->m_results->append({ result });
        self->searchStateChanged();
        self->selectResult(addonId);
    };
    callbacks.onFail = [self, generation](const QString& reason, int) {
        if (!self || self->m_destroying || generation != self->m_searchGeneration)
            return;
        self->m_searching = false;
        self->m_error = reason.isEmpty() ? tr("Could not load the modpack.") : reason;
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

    Task::Ptr task = api->getProjectInfo({ .pack = pack }, callbacks, false);
    if (!task) {
        if (m_searching) {
            m_searching = false;
            if (m_error.isEmpty())
                m_error = tr("Could not load the modpack.");
            searchStateChanged();
        }
        return;
    }
    m_searchTask = task;
    task->start();
}

void ModpackBrowserController::setProvider(const QString& provider)
{
    if (provider == m_provider)
        return;
    if (provider != QStringLiteral("modrinth") && provider != QStringLiteral("curseforge"))
        return;
    if (provider == QStringLiteral("curseforge") && !(APPLICATION->capabilities() & Application::SupportsFlame))
        return;
    ++m_searchGeneration;
    abortTask(m_searchTask);
    clearDetails();
    m_results->clear();
    m_provider = provider;
    m_error.clear();
    m_searching = false;
    m_canLoadMore = false;
    m_nextOffset = 0;
    updateSortMethods();
    providerChanged();
    sortChanged();
    searchStateChanged();
    startSearch(true);
}

void ModpackBrowserController::search(const QString& query)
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

void ModpackBrowserController::refresh()
{
    startSearch(true);
}

void ModpackBrowserController::setSortIndex(int index)
{
    if (index < 0 || index >= m_sortMethods.size() || index == m_sortIndex)
        return;
    m_sortIndex = index;
    sortChanged();
    startSearch(true);
}

void ModpackBrowserController::loadMore()
{
    if (m_searching || !m_canLoadMore)
        return;
    startSearch(false);
}

void ModpackBrowserController::startSearch(bool reset)
{
    if (m_searching && !reset)
        return;
    if (reset) {
        ++m_searchGeneration;
        abortTask(m_searchTask);
        clearDetails();
        m_results->clear();
        m_nextOffset = 0;
        m_error.clear();
        m_canLoadMore = false;
    }

    const ResourceAPI* api = apiForProvider(m_provider);
    if (!api)
        return;

    ResourceAPI::SearchArgs args;
    args.type = ModPlatform::ResourceType::Modpack;
    args.offset = m_nextOffset;
    if (!m_query.isEmpty())
        args.search = m_query;
    if (m_sortIndex >= 0 && m_sortIndex < m_sortMethods.size())
        args.sorting = m_sortMethods.at(m_sortIndex);

    m_searching = true;
    searchStateChanged();

    QPointer<ModpackBrowserController> self(this);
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
        self->searchStateChanged();
    };
    callbacks.onFail = [self, generation](const QString& reason, int) {
        if (!self || self->m_destroying || generation != self->m_searchGeneration)
            return;
        self->m_searching = false;
        self->m_canLoadMore = false;
        self->m_error = reason.isEmpty() ? tr("Could not load modpacks.") : reason;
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

void ModpackBrowserController::fetchVersions(const ModPlatform::IndexedPack::Ptr& pack, quint64 generation)
{
    if (!pack)
        return;
    const ResourceAPI* api = apiForProvider(m_provider);
    if (!api)
        return;

    ResourceAPI::VersionSearchArgs args;
    args.pack = pack;
    args.resourceType = ModPlatform::ResourceType::Modpack;

    QPointer<ModpackBrowserController> self(this);
    ResourceAPI::Callback<QVector<ModPlatform::IndexedVersion>> callbacks;
    callbacks.onSucceed = [self, generation, pack](QVector<ModPlatform::IndexedVersion>& raw) {
        if (!self || self->m_destroying || generation != self->m_detailGeneration)
            return;
        self->releaseTask(self->m_versionsTask);
        QList<ModPlatform::IndexedVersion> filtered;
        for (const auto& version : raw) {
            if (!version.downloadUrl.isEmpty())
                filtered.append(version);
        }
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
            self->selectedChanged();
        }
        self->errorOccurred(tr("Could not load versions"), reason);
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

void ModpackBrowserController::fetchInfo(const ModPlatform::IndexedPack::Ptr& pack, quint64 generation)
{
    if (!pack)
        return;
    if (m_provider != QStringLiteral("modrinth") || pack->extraDataLoaded) {
        m_infoLoading = false;
        detailsChanged();
        return;
    }
    const ResourceAPI* api = apiForProvider(m_provider);
    if (!api) {
        m_infoLoading = false;
        detailsChanged();
        return;
    }

    QPointer<ModpackBrowserController> self(this);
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

void ModpackBrowserController::startLogoDownload(const ModPlatform::IndexedPack::Ptr& pack)
{
    abortTask(m_logoTask);
    m_iconPath.clear();
    m_iconSuffix.clear();
    if (!pack || pack->logoUrl.isEmpty())
        return;

    QString suffix = QFileInfo(QUrl(pack->logoUrl).path()).suffix().toLower();
    if (!allowedIconSuffix(suffix))
        suffix = QStringLiteral("png");
    m_iconSuffix = suffix;

    const QString key = QStringLiteral("modpack-logos/%1_%2.%3")
                            .arg(providerId(pack->provider), pack->addonId.toString(), suffix);
    auto entry = APPLICATION->metacache()->resolveEntry(QStringLiteral("SpikyMC"), key);
    auto job = makeShared<NetJob>(tr("Download modpack icon"), APPLICATION->network());
    job->setAskRetry(false);
    job->addNetAction(Net::ApiRequest::makeCached(QUrl(pack->logoUrl), entry));
    const QString fullPath = QFileInfo(entry->getFullPath()).absoluteFilePath();

    NetJob* raw = job.get();
    m_logoTask = job;
    QPointer<ModpackBrowserController> self(this);
    const quint64 generation = m_detailGeneration;
    connect(raw, &Task::finished, this, [self, generation, pack, fullPath]() {
        if (!self || self->m_destroying || generation != self->m_detailGeneration)
            return;
        auto job = self->m_logoTask;
        self->releaseTask(self->m_logoTask);
        if (job && job->wasSuccessful() && QFileInfo::exists(fullPath)) {
            if (self->m_currentPack && self->m_currentPack->addonId == pack->addonId) {
                self->m_iconPath = fullPath;
                self->selectedChanged();
            }
        }
    });
    raw->start();
}

void ModpackBrowserController::applyVersions(const ModPlatform::IndexedPack::Ptr& pack,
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
        m_selectedVersionIndex = -1;
        for (int i = 0; i < m_versions.size(); ++i) {
            if (m_versions.at(i).versionType.value() == ModPlatform::IndexedVersionTypeValue::Release) {
                m_selectedVersionIndex = i;
                break;
            }
        }
        if (m_selectedVersionIndex < 0 && !m_versions.isEmpty())
            m_selectedVersionIndex = 0;
        versionsChanged();
        selectedVersionChanged();
        selectedChanged();
    }
}

void ModpackBrowserController::selectResult(const QString& addonId)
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
    abortTask(m_logoTask);

    m_currentPack = pack;
    m_versionsLoading = !pack->versionsLoaded;
    m_infoLoading = (m_provider == QStringLiteral("modrinth") && !pack->extraDataLoaded);
    m_iconPath.clear();
    m_iconSuffix.clear();
    if (pack->versionsLoaded) {
        m_versions = pack->versions;
        m_selectedVersionIndex = -1;
        for (int i = 0; i < m_versions.size(); ++i) {
            if (m_versions.at(i).versionType.value() == ModPlatform::IndexedVersionTypeValue::Release) {
                m_selectedVersionIndex = i;
                break;
            }
        }
        if (m_selectedVersionIndex < 0 && !m_versions.isEmpty())
            m_selectedVersionIndex = 0;
    } else {
        m_versions.clear();
        m_selectedVersionIndex = -1;
    }
    startLogoDownload(pack);

    detailsChanged();
    versionsChanged();
    selectedVersionChanged();
    selectedChanged();

    if (!pack->versionsLoaded)
        fetchVersions(pack, generation);
    if (m_infoLoading)
        fetchInfo(pack, generation);
}

void ModpackBrowserController::setSelectedVersionIndex(int index)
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
    selectedVersionChanged();
    selectedChanged();
}

void ModpackBrowserController::openUrl(const QString& urlText)
{
    const QUrl url(urlText);
    if (!url.isValid() || (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https")))
        return;
    DesktopServices::openUrl(url);
}

void ModpackBrowserController::openSelectedWebsite()
{
    if (m_currentPack)
        openUrl(m_currentPack->websiteUrl);
}

void ModpackBrowserController::openSelectedIssues()
{
    if (m_currentPack)
        openUrl(m_currentPack->extraData.issuesUrl);
}

void ModpackBrowserController::openSelectedSource()
{
    if (m_currentPack)
        openUrl(m_currentPack->extraData.sourceUrl);
}

void ModpackBrowserController::openSelectedWiki()
{
    if (m_currentPack)
        openUrl(m_currentPack->extraData.wikiUrl);
}
