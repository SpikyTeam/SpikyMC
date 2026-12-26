// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for downloading and installing managed Java runtimes.
 */

#include "JavaInstallController.h"

#include <QDir>
#include <QFileInfo>
#include <QUrl>
#include <algorithm>
#include <utility>

#include "Application.h"
#include "FileSystem.h"
#include "java/download/ArchiveDownloadTask.h"
#include "java/download/ManifestDownloadTask.h"
#include "meta/Index.h"
#include "meta/VersionList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "tasks/SequentialTask.h"
#include "tasks/Task.h"
#include "ui/java/VersionList.h"

#if defined(Q_OS_MACOS)
#include "java/download/SymlinkTask.h"
#endif

namespace {
QString majorLabel(const QString& version)
{
    if (version.startsWith(QStringLiteral("java")))
        return QStringLiteral("Java %1").arg(version.mid(4));
    return version;
}
}  // namespace

JavaInstallController::JavaInstallController(MinecraftInstance* instance, QObject* parent,
                                             const QString& initialUid)
    : QObject(parent), m_instance(instance)
{
    m_providers = {
        QVariantMap{
            {QStringLiteral("uid"), QStringLiteral("net.minecraft.java")},
            {QStringLiteral("label"), tr("Mojang")},
            {QStringLiteral("icon"), QStringLiteral("public")},
        },
        QVariantMap{
            {QStringLiteral("uid"), QStringLiteral("net.adoptium.java")},
            {QStringLiteral("label"), tr("Adoptium")},
            {QStringLiteral("icon"), QStringLiteral("verified")},
        },
        QVariantMap{
            {QStringLiteral("uid"), QStringLiteral("com.azul.java")},
            {QStringLiteral("label"), tr("Azul Zulu")},
            {QStringLiteral("icon"), QStringLiteral("memory")},
        },
        QVariantMap{
            {QStringLiteral("uid"), QStringLiteral("com.ibm.java")},
            {QStringLiteral("label"), tr("IBM Semeru Open")},
            {QStringLiteral("icon"), QStringLiteral("cloud")},
        },
    };

    if (!initialUid.isEmpty()) {
        for (int i = 0; i < m_providers.size(); ++i) {
            if (m_providers.at(i).toMap().value(QStringLiteral("uid")).toString() == initialUid) {
                m_providerIndex = i;
                break;
            }
        }
    }
    m_uid = m_providers.at(m_providerIndex).toMap().value(QStringLiteral("uid")).toString();

    if (m_instance) {
        auto* profile = m_instance->getPackProfile();
        if (profile) {
            if (!profile->isLoaded()) {
                if (auto result = profile->reload(Net::Mode::Offline); !result)
                    qWarning() << "Cannot determine compatible Java versions:" << result.error();
            }
            if (auto mc = profile->getComponent(QStringLiteral("net.minecraft"))) {
                if (auto file = mc->getVersionFile()) {
                    for (int major : file->compatibleJavaMajors)
                        m_recommendedMajors.append(QStringLiteral("Java %1").arg(major));
                }
            }
        }
        m_recommendedLoaded = true;
    }
}

JavaInstallController::~JavaInstallController()
{
    ++m_generation;
    cancelMajorLoad();
    if (m_downloadTask) {
        disconnect(m_downloadTask.get(), nullptr, this, nullptr);
        if (m_downloadTask->isRunning() && m_downloadTask->canAbort())
            m_downloadTask->abort();
        if (!m_installPath.isEmpty())
            FS::deletePath(m_installPath);
    }
}

QString JavaInstallController::targetPath() const
{
    if (m_selectedVersionIndex < 0 || m_selectedVersionIndex >= m_versions.size())
        return {};
    const auto meta = m_versions.at(m_selectedVersionIndex);
    if (!meta || APPLICATION->javaPath().trimmed().isEmpty() || meta->m_name.trimmed().isEmpty()
        || meta->m_name == "." || meta->m_name == ".." || meta->m_name.contains('/') || meta->m_name.contains('\\')
        || meta->m_name.contains(':') || meta->m_name.contains(QChar::Null))
        return {};
    return QDir(APPLICATION->javaPath()).absoluteFilePath(meta->m_name);
}

bool JavaInstallController::canDownload() const
{
    return !m_busy && !m_loadingList && !m_loadingVersions && m_selectedVersionIndex >= 0
           && m_selectedVersionIndex < m_versions.size();
}

void JavaInstallController::start()
{
    if (m_started)
        return;
    m_started = true;
    loadProviderList(false);
}

void JavaInstallController::refresh()
{
    if (m_busy)
        return;
    if (!m_instance && m_recommendedMajors.isEmpty())
        m_recommendedLoaded = false;
    loadProviderList(true);
}

void JavaInstallController::selectProvider(int index)
{
    if (m_busy || index < 0 || index >= m_providers.size() || index == m_providerIndex)
        return;
    m_providerIndex = index;
    m_uid = m_providers.at(index).toMap().value(QStringLiteral("uid")).toString();
    loadProviderList(false);
}

void JavaInstallController::selectMajor(int index)
{
    if (m_busy || index < 0 || index >= m_majors.size() || index == m_selectedMajorIndex)
        return;
    m_selectedMajorIndex = index;
    m_errorText.clear();
    loadSelectedMajor();
}

void JavaInstallController::selectVersion(int index)
{
    if (m_busy || index < 0 || index >= m_versions.size() || index == m_selectedVersionIndex)
        return;
    m_selectedVersionIndex = index;
    m_errorText.clear();
    emit changed();
}

void JavaInstallController::setRecommendedOnly(bool enabled)
{
    if (m_busy || m_recommendedOnly == enabled)
        return;
    m_recommendedOnly = enabled;
    m_errorText.clear();
    if (!m_loadingList)
        rebuildMajors();
    else
        emit changed();
}

void JavaInstallController::abortDownload()
{
    if (!m_busy || !m_downloadTask || !m_downloadTask->canAbort())
        return;
    m_downloadTask->abort();
}

void JavaInstallController::cancel()
{
    emit cancelRequested();
}

void JavaInstallController::loadRecommended()
{
    if (m_recommendedLoaded)
        return;
    auto versions = APPLICATION->metadataIndex()->get(QStringLiteral("net.minecraft.java"));
    if (!versions) {
        m_recommendedLoaded = true;
        return;
    }
    if (versions->isLoaded()) {
        fillRecommended(versions);
        m_recommendedLoaded = true;
        return;
    }
    Task::Ptr task = versions->getLoadTask();
    if (!task) {
        fillRecommended(versions);
        m_recommendedLoaded = true;
        return;
    }
    m_recommendedTask = task;
    connect(task.get(), &Task::succeeded, this, [this, versions] {
        fillRecommended(versions);
        m_recommendedLoaded = true;
        if (!m_busy && !m_loadingList && m_list)
            rebuildMajors();
    });
    connect(task.get(), &Task::failed, this, [this] {
        m_recommendedLoaded = true;
        if (!m_busy && !m_loadingList && m_list)
            rebuildMajors();
    });
    if (!task->isRunning())
        task->start();
}

void JavaInstallController::fillRecommended(const std::shared_ptr<Meta::VersionList>& list)
{
    m_recommendedMajors.clear();
    if (!list)
        return;
    for (const auto& ver : list->versions()) {
        if (!ver)
            continue;
        const QString label = majorLabel(ver->version());
        if (!m_recommendedMajors.contains(label))
            m_recommendedMajors.append(label);
    }
}

void JavaInstallController::loadProviderList(bool forceReload)
{
    cancelMajorLoad();
    ++m_generation;

    m_loadingList = true;
    m_errorText.clear();
    m_statusText = tr("Loading Java version list…");
    m_progressValue = -1;
    m_canAbort = false;
    m_list.reset();
    m_allMajors.clear();
    m_majors.clear();
    m_majorVariants.clear();
    m_versions.clear();
    m_versionVariants.clear();
    m_versionList.reset();
    m_selectedMajorIndex = -1;
    m_selectedVersionIndex = -1;
    emit majorsChanged();
    emit versionsChanged();
    emit changed();

    auto list = APPLICATION->metadataIndex()->get(m_uid);
    m_list = list;
    Task::Ptr task = list->getLoadTask(forceReload);
    if (!task) {
        m_loadingList = false;
        m_statusText.clear();
        m_errorText = tr("Couldn't load the Java version lists!");
        emit changed();
        return;
    }
    m_listTask = task;
    const int gen = m_generation;

    connect(task.get(), &Task::status, this, [this, gen](const QString& status) {
        if (gen != m_generation || status.isEmpty())
            return;
        m_statusText = status;
        emit changed();
    });
    connect(task.get(), &Task::failed, this, [this, gen](const QString& reason) {
        if (gen != m_generation)
            return;
        m_loadingList = false;
        m_statusText.clear();
        m_errorText = tr("Couldn't load or download the Java version lists!\n%1").arg(reason);
        emit changed();
    });
    connect(task.get(), &Task::aborted, this, [this, gen] {
        if (gen != m_generation)
            return;
        m_loadingList = false;
        m_statusText.clear();
        emit changed();
    });
    connect(task.get(), &Task::succeeded, this, [this, gen] {
        if (gen != m_generation)
            return;
        m_loadingList = false;
        m_statusText.clear();
        if (!m_recommendedLoaded)
            loadRecommended();
        rebuildMajors();
    });

    if (!task->isRunning())
        task->start();
}

void JavaInstallController::rebuildMajors()
{
    if (m_loadingList || !m_list) {
        m_majors.clear();
        m_majorVariants.clear();
        m_selectedMajorIndex = -1;
        emit changed();
        return;
    }

    QString previousKey;
    if (m_selectedMajorIndex >= 0 && m_selectedMajorIndex < m_majors.size())
        previousKey = m_majors.at(m_selectedMajorIndex).key;

    m_allMajors.clear();
    for (const auto& ver : m_list->versions()) {
        if (!ver)
            continue;
        MajorEntry entry;
        entry.version = ver;
        entry.key = ver->version();
        entry.label = majorLabel(entry.key);
        entry.recommended = m_recommendedMajors.contains(entry.label);
        m_allMajors.append(entry);
    }
    std::sort(m_allMajors.begin(), m_allMajors.end(), [](const MajorEntry& a, const MajorEntry& b) {
        if (a.version->rawTime() != b.version->rawTime())
            return a.version->rawTime() > b.version->rawTime();
        return a.key > b.key;
    });

    m_majors.clear();
    for (const auto& entry : m_allMajors) {
        if (m_recommendedOnly && !m_recommendedMajors.isEmpty() && !m_recommendedMajors.contains(entry.label))
            continue;
        m_majors.append(entry);
    }

    int selected = -1;
    if (!previousKey.isEmpty()) {
        for (int i = 0; i < m_majors.size(); ++i) {
            if (m_majors.at(i).key == previousKey) {
                selected = i;
                break;
            }
        }
    }
    if (selected < 0 && !m_majors.isEmpty())
        selected = 0;
    m_selectedMajorIndex = selected;
    rebuildMajorVariants();
    emit majorsChanged();

    const bool keepVersions = selected >= 0 && previousKey == m_majors.at(selected).key && !m_versions.isEmpty();
    if (keepVersions) {
        emit changed();
        return;
    }
    loadSelectedMajor();
}

void JavaInstallController::rebuildMajorVariants()
{
    m_majorVariants.clear();
    m_majorVariants.reserve(m_majors.size());
    for (int i = 0; i < m_majors.size(); ++i) {
        const auto& entry = m_majors.at(i);
        m_majorVariants.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("key"), entry.key},
            {QStringLiteral("label"), entry.label},
            {QStringLiteral("recommended"), entry.recommended},
        });
    }
}

void JavaInstallController::rebuildVersionVariants()
{
    m_versionVariants.clear();
    m_versionVariants.reserve(m_versions.size());
    for (int i = 0; i < m_versions.size(); ++i) {
        const auto& meta = m_versions.at(i);
        if (!meta)
            continue;
        QString date;
        if (meta->releaseTime.isValid())
            date = meta->releaseTime.date().toString(Qt::ISODate);
        m_versionVariants.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("name"), meta->name()},
            {QStringLiteral("version"), meta->version.toString()},
            {QStringLiteral("packageType"), meta->packageType},
            {QStringLiteral("releaseDate"), date},
            {QStringLiteral("runtimeOS"), meta->runtimeOS},
        });
    }
}

void JavaInstallController::cancelMajorLoad()
{
    ++m_majorGeneration;
    if (m_majorTask) {
        Task::Ptr old = m_majorTask;
        m_majorTask.reset();
        if (old->isRunning() && old->canAbort())
            old->abort();
    }
    m_loadingVersions = false;
}

void JavaInstallController::loadSelectedMajor()
{
    cancelMajorLoad();
    m_versions.clear();
    m_versionVariants.clear();
    m_versionList.reset();
    m_selectedVersionIndex = -1;
    emit versionsChanged();
    m_errorText.clear();
    m_statusText.clear();
    m_progressValue = -1;
    m_canAbort = false;

    if (m_selectedMajorIndex < 0 || m_selectedMajorIndex >= m_majors.size()) {
        emit changed();
        return;
    }

    auto major = m_majors.at(m_selectedMajorIndex).version;
    if (!major) {
        emit changed();
        return;
    }
    if (major->isLoaded()) {
        buildVersions(major);
        return;
    }

    m_loadingVersions = true;
    m_statusText = tr("Loading Java version details…");
    emit changed();

    const int gen = m_majorGeneration;
    Task::Ptr task = major->loadTask(Net::Mode::Online);
    if (!task) {
        m_loadingVersions = false;
        m_statusText.clear();
        m_errorText = tr("Couldn't load the Java version details!");
        emit changed();
        return;
    }
    m_majorTask = task;

    connect(task.get(), &Task::status, this, [this, gen](const QString& status) {
        if (gen != m_majorGeneration || status.isEmpty())
            return;
        m_statusText = status;
        emit changed();
    });
    connect(task.get(), &Task::failed, this, [this, gen](const QString& reason) {
        if (gen != m_majorGeneration)
            return;
        m_loadingVersions = false;
        m_statusText.clear();
        m_errorText = tr("Couldn't load the selected Java version:\n%1").arg(reason);
        emit changed();
    });
    connect(task.get(), &Task::aborted, this, [this, gen] {
        if (gen != m_majorGeneration)
            return;
        m_loadingVersions = false;
        m_statusText.clear();
        emit changed();
    });
    connect(task.get(), &Task::succeeded, this, [this, gen, major] {
        if (gen != m_majorGeneration)
            return;
        m_loadingVersions = false;
        m_statusText.clear();
        buildVersions(major);
    });

    if (!task->isRunning())
        task->start();
}

void JavaInstallController::buildVersions(const Meta::Version::Ptr& major)
{
    m_versions.clear();
    m_versionVariants.clear();
    m_versionList.reset();
    m_selectedVersionIndex = -1;
    m_loadingVersions = false;
    m_statusText.clear();
    m_errorText.clear();
    m_progressValue = -1;

    if (!major || !major->data()) {
        m_errorText = tr("The Java version metadata is missing.");
        emit changed();
        return;
    }

    m_versionList = std::make_unique<Java::VersionList>(major);
    m_versionList->sortVersions();
    for (int i = 0; i < m_versionList->count(); ++i) {
        const auto meta = std::dynamic_pointer_cast<Java::Metadata>(m_versionList->at(i));
        if (!meta)
            continue;
        m_versions.append(meta);
    }
    if (!m_versions.isEmpty())
        m_selectedVersionIndex = 0;
    rebuildVersionVariants();
    emit versionsChanged();
    emit changed();
}

void JavaInstallController::startDownload()
{
    if (!canDownload())
        return;
    const auto meta = m_versions.at(m_selectedVersionIndex);
    if (!meta)
        return;

    const QString finalPath = targetPath();
    if (finalPath.isEmpty()) {
        m_errorText = tr("Invalid Java installation folder.");
        emit changed();
        return;
    }
    m_installedPath.clear();
    m_succeeded = false;
    const auto deletePath = [finalPath] { FS::deletePath(finalPath); };

    Task::Ptr task;
    switch (meta->downloadType) {
        case Java::DownloadType::Manifest:
            task = makeShared<Java::ManifestDownloadTask>(QUrl(meta->url), finalPath, meta->checksumType, meta->checksumHash);
            break;
        case Java::DownloadType::Archive:
            task = makeShared<Java::ArchiveDownloadTask>(QUrl(meta->url), finalPath, meta->checksumType, meta->checksumHash);
            break;
        case Java::DownloadType::Unknown:
            m_errorText = tr("Could not determine Java download type!");
            emit changed();
            return;
    }
    if (!task)
        return;

    QDir root(APPLICATION->javaPath());
    if (!root.mkpath(".") || !root.mkdir(meta->m_name)) {
        m_errorText = tr("The installation folder already exists or could not be created: %1").arg(finalPath);
        emit changed();
        return;
    }
    m_installPath = finalPath;

#if defined(Q_OS_MACOS)
    auto seq = makeShared<SequentialTask>(tr("Install Java"));
    seq->addTask(task);
    seq->addTask(makeShared<Java::SymlinkTask>(finalPath));
    task = seq;
#endif

    m_busy = true;
    m_canAbort = task->canAbort();
    m_errorText.clear();
    m_statusText = task->getStatus();
    m_progressValue = task->getTotalProgress() > 0
                          ? static_cast<double>(task->getProgress()) / static_cast<double>(task->getTotalProgress())
                          : -1;
    m_downloadTask = task;

    Task* raw = task.get();
    connect(task.get(), &Task::status, this, [this, raw](const QString& status) {
        if (m_downloadTask.get() != raw || status.isEmpty())
            return;
        m_statusText = status;
        emit changed();
    });
    connect(task.get(), &Task::details, this, [this, raw](const QString& details) {
        if (m_downloadTask.get() != raw || details.isEmpty())
            return;
        m_statusText = details;
        emit changed();
    });
    connect(task.get(), &Task::progress, this, [this, raw](qint64 current, qint64 total) {
        if (m_downloadTask.get() != raw)
            return;
        m_progressValue = total > 0 ? static_cast<double>(current) / static_cast<double>(total) : -1;
        emit changed();
    });
    connect(task.get(), &Task::abortStatusChanged, this, [this, raw](bool canAbort) {
        if (m_downloadTask.get() != raw)
            return;
        m_canAbort = canAbort;
        emit changed();
    });
    connect(task.get(), &Task::failed, this, [this, raw, deletePath](const QString& reason) {
        if (m_downloadTask.get() != raw)
            return;
        deletePath();
        m_installPath.clear();
        m_busy = false;
        m_canAbort = false;
        m_progressValue = -1;
        m_errorText = tr("Java download failed: %1").arg(reason);
        emit changed();
    });
    connect(task.get(), &Task::aborted, this, [this, raw, deletePath] {
        if (m_downloadTask.get() != raw)
            return;
        deletePath();
        m_installPath.clear();
        m_busy = false;
        m_canAbort = false;
        m_progressValue = -1;
        m_errorText = tr("Java installation was cancelled.");
        emit changed();
    });
    connect(task.get(), &Task::succeeded, this, [this, raw, finalPath] {
        if (m_downloadTask.get() != raw)
            return;
        m_installPath.clear();
        m_busy = false;
        m_canAbort = false;
        m_progressValue = -1;
        m_succeeded = true;
        m_installedPath = finalPath;
        m_statusText = tr("Java installed");
        emit changed();
        emit acceptRequested();
    });

    task->start();
    emit changed();
}
