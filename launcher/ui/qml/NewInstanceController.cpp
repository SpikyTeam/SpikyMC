// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Controller for the QML "new instance" flow (version + mod loader + icon).
 */

#include "NewInstanceController.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QUrl>
#include <QVariantMap>

#include "Application.h"
#include "IconListModel.h"
#include "InstanceImportTask.h"
#include "InstanceList.h"
#include "Version.h"
#include "VersionListFilterModel.h"
#include "icons/IconList.h"
#include "meta/Index.h"
#include "meta/VersionList.h"
#include "minecraft/VanillaInstanceCreationTask.h"
#include "settings/SettingsObject.h"
#include "tasks/Task.h"

namespace {
}  // namespace

NewInstanceController::NewInstanceController(QObject* parent)
    : QObject(parent),
      m_versions(new VersionListFilterModel(this)),
      m_loaderVersions(new VersionListFilterModel(this)),
      m_icons(new IconListModel(APPLICATION->icons(), this)),
      m_modpackBrowser(new ModpackBrowserController(this))
{
    // Loader lists use their own version types ("release", "beta") that do not
    // map onto the Minecraft release/snapshot filters.
    m_loaderVersions->setTypeFilterEnabled(false);

    connect(m_versions, &QAbstractItemModel::modelReset, this, &NewInstanceController::ensureMinecraftSelection);
    connect(m_loaderVersions, &QAbstractItemModel::modelReset, this, &NewInstanceController::ensureLoaderSelection);
    connect(m_versions, &QAbstractItemModel::modelReset, this, &NewInstanceController::ensureLoaderSelection);
    connect(m_versions, &QAbstractItemModel::modelReset, this, &NewInstanceController::canCreateChanged);
    connect(m_loaderVersions, &QAbstractItemModel::modelReset, this, &NewInstanceController::canCreateChanged);

    connect(APPLICATION->icons(), &IconList::iconUpdated, this, [this](const QString&) { emit iconKeyChanged(); });

    connect(m_modpackBrowser, &ModpackBrowserController::selectedChanged, this, [this] {
        if (m_mode != QStringLiteral("modpack"))
            return;
        if (!m_nameEdited) {
            const QString suggested = m_modpackBrowser->selectedName();
            if (suggested != m_name) {
                m_name = suggested;
                emit nameChanged();
            }
        }
        emit canCreateChanged();
    });
    connect(m_modpackBrowser, &ModpackBrowserController::selectedVersionChanged, this, [this] {
        if (m_mode == QStringLiteral("modpack"))
            emit canCreateChanged();
    });
    connect(m_modpackBrowser, &ModpackBrowserController::errorOccurred, this,
            [this](const QString&, const QString& message) {
                if (m_error == message)
                    return;
                m_error = message;
                emit errorChanged();
            });
}

NewInstanceController::~NewInstanceController() = default;

void NewInstanceController::reset()
{
    m_modpackBrowser->close();
    m_mode = QStringLiteral("custom");
    m_importSource.clear();
    m_name.clear();
    m_nameEdited = false;
    m_group = APPLICATION->settings()->get("LastUsedGroupForNewInstance").toString();
    m_iconKey = QStringLiteral("default");
    m_loader.clear();
    m_minecraftVersion.clear();
    m_loaderVersion.clear();
    m_error.clear();

    reloadDirs();

    m_minecraftList = APPLICATION->metadataIndex()->get(QStringLiteral("net.minecraft")).get();
    if (m_versions->sourceModel() != m_minecraftList)
        m_versions->setSourceModel(m_minecraftList);
    m_versions->setSearch(QString());
    m_versions->setShowReleases(true);
    m_versions->setShowSnapshots(false);
    m_versions->setShowOld(false);
    m_versions->setShowExperiments(false);

    m_loaderVersions->setSourceModel(nullptr);

    ensureMinecraftSelection();

    emit nameChanged();
    emit groupChanged();
    emit iconKeyChanged();
    emit loaderChanged();
    emit minecraftVersionChanged();
    emit loaderVersionChanged();
    emit errorChanged();
    emit canCreateChanged();
    emit modeChanged();
    emit importSourceChanged();
}

void NewInstanceController::load()
{
    startMinecraftLoad(false);
}

void NewInstanceController::refreshMinecraft()
{
    startMinecraftLoad(true);
}

void NewInstanceController::refreshLoader()
{
    startLoaderLoad(true);
}

void NewInstanceController::startMinecraftLoad(bool force)
{
    if (!m_minecraftList)
        return;

    if (m_loaderLoading) {
        m_minecraftLoadPending = true;
        return;
    }

    if (!force && m_minecraftList->isLoaded()) {
        ensureMinecraftSelection();
        return;
    }

    if (m_minecraftLoading)
        return;

    m_minecraftLoading = true;
    emit minecraftLoadingChanged();
    emit canCreateChanged();

    m_minecraftTask = m_minecraftList->getLoadTask(force);
    Task* task = m_minecraftTask.get();
    if (!task) {
        m_minecraftLoading = false;
        emit minecraftLoadingChanged();
        emit canCreateChanged();
        return;
    }

    connect(task, &Task::succeeded, this, [this] {
        m_error.clear();
        emit errorChanged();
        ensureMinecraftSelection();
    });
    connect(task, &Task::failed, this, [this](const QString& reason) {
        m_error = reason;
        emit errorChanged();
    });
    connect(task, &Task::finished, this, [this] {
        m_minecraftLoading = false;
        emit minecraftLoadingChanged();
        emit canCreateChanged();
        if (m_loaderLoadPending) {
            m_loaderLoadPending = false;
            startLoaderLoad(false);
        }
    });

    task->start();
}

void NewInstanceController::startLoaderLoad(bool force)
{
    if (!m_loaderList || m_loader.isEmpty())
        return;

    // All version lists share the meta index load task; starting two loads at
    // once would start that task twice.  Serialise them instead.
    if (m_minecraftLoading) {
        m_loaderLoadPending = true;
        return;
    }

    if (!force && m_loaderList->isLoaded()) {
        ensureLoaderSelection();
        return;
    }

    if (m_loaderLoading)
        return;

    m_loaderLoading = true;
    emit loaderLoadingChanged();
    emit canCreateChanged();

    m_loaderTask = m_loaderList->getLoadTask(force);
    Task* task = m_loaderTask.get();
    if (!task) {
        m_loaderLoading = false;
        emit loaderLoadingChanged();
        emit canCreateChanged();
        return;
    }

    connect(task, &Task::succeeded, this, [this] {
        m_error.clear();
        emit errorChanged();
        ensureLoaderSelection();
    });
    connect(task, &Task::failed, this, [this](const QString& reason) {
        m_error = reason;
        emit errorChanged();
    });
    connect(task, &Task::finished, this, [this] {
        m_loaderLoading = false;
        emit loaderLoadingChanged();
        emit canCreateChanged();
        if (m_minecraftLoadPending) {
            m_minecraftLoadPending = false;
            startMinecraftLoad(false);
        }
    });

    task->start();
}

void NewInstanceController::ensureMinecraftSelection()
{
    if (!m_versions->containsVersion(m_minecraftVersion)) {
        QString version = m_versions->recommendedVersion();
        if (version.isEmpty())
            version = m_versions->firstVersion();
        if (version != m_minecraftVersion) {
            m_minecraftVersion = version;
            emit minecraftVersionChanged();
            updateSuggestedName();
            if (!m_loader.isEmpty())
                configureLoader();
        }
    }
    emit canCreateChanged();
}

void NewInstanceController::ensureLoaderSelection()
{
    if (m_loader.isEmpty() || !m_loaderList)
        return;

    if (m_loaderVersions->containsVersion(m_loaderVersion)) {
        emit canCreateChanged();
        return;
    }

    QString version = m_loaderVersions->recommendedVersion();
    if (version.isEmpty())
        version = m_loaderVersions->firstVersion();
    if (version != m_loaderVersion) {
        m_loaderVersion = version;
        emit loaderVersionChanged();
    }
    emit canCreateChanged();
}

void NewInstanceController::selectMinecraftVersion(const QString& version)
{
    if (m_minecraftVersion == version)
        return;

    m_minecraftVersion = version;
    emit minecraftVersionChanged();
    updateSuggestedName();
    if (!m_loader.isEmpty())
        configureLoader();
    emit canCreateChanged();
}

void NewInstanceController::selectLoaderVersion(const QString& version)
{
    if (m_loaderVersion == version)
        return;

    m_loaderVersion = version;
    emit loaderVersionChanged();
    emit canCreateChanged();
}

void NewInstanceController::setLoader(const QString& loader)
{
    if (m_loader == loader)
        return;

    m_loader = loader;
    emit loaderChanged();
    configureLoader();
    updateSuggestedName();
    emit canCreateChanged();
}

void NewInstanceController::configureLoader()
{
    m_loaderVersion.clear();
    emit loaderVersionChanged();

    if (m_loader.isEmpty()) {
        m_loaderList = nullptr;
        m_loaderVersions->setSourceModel(nullptr);
        m_loaderVersions->setFilterByParent(false);
        emit canCreateChanged();
        return;
    }

    const QString uid = loaderUid(m_loader);
    Meta::VersionList* list = APPLICATION->metadataIndex()->get(uid).get();
    if (list != m_loaderList) {
        m_loaderList = list;
        m_loaderVersions->setSourceModel(list);
    }

    // Fabric and Quilt loader versions are not tied to a single Minecraft
    // version, but they only support 1.14 and newer.  Everything else declares
    // an exact "net.minecraft" parent requirement.
    const bool generic = (m_loader == QStringLiteral("fabric") || m_loader == QStringLiteral("quilt"));
    const bool supported = !generic || m_minecraftVersion.isEmpty() || Version(m_minecraftVersion) >= Version(QStringLiteral("1.14"));

    if (generic) {
        m_loaderVersions->setFilterByParent(!supported);
        m_loaderVersions->setParentVersion(QStringLiteral("__spiky_unsupported__"));
    } else {
        m_loaderVersions->setFilterByParent(true);
        m_loaderVersions->setParentVersion(m_minecraftVersion.isEmpty() ? QStringLiteral("__spiky_none__") : m_minecraftVersion);
    }

    if (!supported) {
        m_loaderVersions->setSourceModel(nullptr);
        emit canCreateChanged();
        return;
    }

    ensureLoaderSelection();
    startLoaderLoad(false);
}

QString NewInstanceController::loaderUid(const QString& loader)
{
    if (loader == QStringLiteral("fabric"))
        return QStringLiteral("net.fabricmc.fabric-loader");
    if (loader == QStringLiteral("quilt"))
        return QStringLiteral("org.quiltmc.quilt-loader");
    if (loader == QStringLiteral("forge"))
        return QStringLiteral("net.minecraftforge");
    if (loader == QStringLiteral("neoforge"))
        return QStringLiteral("net.neoforged");
    if (loader == QStringLiteral("liteloader"))
        return QStringLiteral("com.mumfrey.liteloader");
    return {};
}

QString NewInstanceController::loaderLabel(const QString& loader)
{
    if (loader == QStringLiteral("fabric"))
        return QStringLiteral("Fabric");
    if (loader == QStringLiteral("quilt"))
        return QStringLiteral("Quilt");
    if (loader == QStringLiteral("forge"))
        return QStringLiteral("Forge");
    if (loader == QStringLiteral("neoforge"))
        return QStringLiteral("NeoForge");
    if (loader == QStringLiteral("liteloader"))
        return QStringLiteral("LiteLoader");
    return {};
}

void NewInstanceController::updateSuggestedName()
{
    if (m_nameEdited || m_mode != QStringLiteral("custom"))
        return;

    QString suggestion = m_minecraftVersion;
    if (!m_loader.isEmpty())
        suggestion = suggestion.isEmpty() ? loaderLabel(m_loader) : suggestion + QLatin1Char(' ') + loaderLabel(m_loader);

    if (suggestion != m_name) {
        m_name = suggestion;
        emit nameChanged();
        emit canCreateChanged();
    }
}

void NewInstanceController::setName(const QString& name)
{
    m_nameEdited = true;
    if (m_name == name)
        return;
    m_name = name;
    emit nameChanged();
    emit canCreateChanged();
}

void NewInstanceController::setGroup(const QString& group)
{
    if (m_group == group)
        return;
    m_group = group;
    emit groupChanged();
}

void NewInstanceController::setIconKey(const QString& key)
{
    if (m_iconKey == key)
        return;
    m_iconKey = key.isEmpty() ? QStringLiteral("default") : key;
    emit iconKeyChanged();
}

void NewInstanceController::setTargetDir(const QString& dir)
{
    if (m_targetDir == dir)
        return;
    m_targetDir = dir;
    emit targetDirChanged();
}

QStringList NewInstanceController::groups() const
{
    QStringList groups = APPLICATION->instances()->getGroups();
    groups.removeDuplicates();
    return groups;
}

void NewInstanceController::reloadDirs()
{
    QVariantList dirs;
    const auto addDir = [&dirs](const QString& dir, const QString& label) {
        if (dir.isEmpty())
            return;
        QString canonical = QDir(dir).canonicalPath();
        if (canonical.isEmpty())
            canonical = QDir(dir).absolutePath();
        if (canonical.isEmpty())
            return;
        for (const QVariant& existing : dirs) {
            if (existing.toMap().value(QStringLiteral("path")).toString() == canonical)
                return;
        }
        QVariantMap entry;
        entry.insert(QStringLiteral("path"), canonical);
        entry.insert(QStringLiteral("label"), label.isEmpty() ? canonical : label);
        dirs.append(entry);
    };

    const QString defaultDir = APPLICATION->settings()->get("InstanceDir").toString();
    addDir(defaultDir, tr("Default (%1)").arg(defaultDir));
    for (const QString& dir : APPLICATION->settings()->get("AdditionalInstanceDirs").toStringList())
        addDir(dir, QString());

    m_instanceDirs = dirs;

    const QString lastUsed = APPLICATION->settings()->get("LastUsedInstDirForNewInstance").toString();
    bool found = false;
    for (const QVariant& entry : m_instanceDirs) {
        if (entry.toMap().value(QStringLiteral("path")).toString() == lastUsed) {
            found = true;
            break;
        }
    }
    if (!found) {
        m_targetDir = !m_instanceDirs.isEmpty()
                          ? m_instanceDirs.first().toMap().value(QStringLiteral("path")).toString()
                          : QDir(defaultDir).absolutePath();
    } else {
        m_targetDir = lastUsed;
    }

    emit instanceDirsChanged();
    emit targetDirChanged();
    emit groupsChanged();
}

void NewInstanceController::setMode(const QString& mode)
{
    if (mode != QStringLiteral("custom") && mode != QStringLiteral("modpack") &&
        mode != QStringLiteral("import"))
        return;
    if (m_mode == mode)
        return;
    m_mode = mode;
    m_error.clear();
    emit errorChanged();

    if (m_mode == QStringLiteral("modpack")) {
        if (!m_nameEdited && !m_name.isEmpty()) {
            m_name.clear();
            emit nameChanged();
        }
        m_modpackBrowser->open();
    } else {
        if (mode == QStringLiteral("custom") || mode == QStringLiteral("import"))
            m_modpackBrowser->close();
        if (mode == QStringLiteral("import"))
            updateImportSuggestedName();
        else
            updateSuggestedName();
    }

    emit modeChanged();
    emit canCreateChanged();
}

void NewInstanceController::setImportSource(const QString& source)
{
    if (m_importSource == source)
        return;
    m_importSource = source;
    emit importSourceChanged();
    if (m_mode == QStringLiteral("import"))
        updateImportSuggestedName();
    emit canCreateChanged();
}

void NewInstanceController::browseImportFile()
{
    QString startDir = QDir::homePath();
    const QString current = m_importSource.trimmed();
    if (!current.isEmpty()) {
        const QFileInfo info(current);
        if (info.exists())
            startDir = info.absolutePath();
    }
    const QString path = QFileDialog::getOpenFileName(nullptr, tr("Choose a modpack"), startDir,
                                                      tr("Minecraft modpacks (*.zip *.mrpack);;All files (*)"));
    if (path.isEmpty())
        return;
    if (m_mode != QStringLiteral("import"))
        setMode(QStringLiteral("import"));
    setImportSource(path);
}

void NewInstanceController::openModpackProject(const QString& provider, const QString& addonId)
{
    if (!m_modpackBrowser || addonId.trimmed().isEmpty())
        return;
    const bool wasModpack = m_mode == QStringLiteral("modpack");
    m_mode = QStringLiteral("modpack");
    m_error.clear();
    emit errorChanged();
    if (!m_nameEdited && !m_name.isEmpty()) {
        m_name.clear();
        emit nameChanged();
    }
    if (!wasModpack)
        emit modeChanged();
    m_modpackBrowser->openProject(provider, addonId);
    emit canCreateChanged();
}

void NewInstanceController::updateImportSuggestedName()
{
    if (m_nameEdited)
        return;
    const QString text = m_importSource.trimmed();
    QString base;
    if (!text.isEmpty()) {
        const QFileInfo local(text);
        if (local.exists()) {
            base = local.completeBaseName();
        } else {
            const QUrl url = QUrl::fromUserInput(text);
            base = QFileInfo(url.fileName()).completeBaseName();
        }
    }
    if (base != m_name) {
        m_name = base;
        emit nameChanged();
    }
}

bool NewInstanceController::importSourceValid() const
{
    const QString text = m_importSource.trimmed();
    if (text.isEmpty())
        return false;
    const QFileInfo local(text);
    if (local.exists()) {
        if (!local.isFile())
            return false;
        const QString suffix = local.suffix().toLower();
        return suffix == QStringLiteral("zip") || suffix == QStringLiteral("mrpack");
    }
    const QUrl url = QUrl::fromUserInput(text);
    if (!url.isValid() || url.isRelative())
        return false;
    if (url.isLocalFile()) {
        const QFileInfo info(url.toLocalFile());
        if (!info.isFile())
            return false;
        const QString suffix = info.suffix().toLower();
        return suffix == QStringLiteral("zip") || suffix == QStringLiteral("mrpack");
    }
    return url.scheme() == QStringLiteral("http") || url.scheme() == QStringLiteral("https");
}

bool NewInstanceController::canCreate() const
{
    if (m_name.trimmed().isEmpty())
        return false;
    if (m_mode == QStringLiteral("modpack"))
        return m_modpackBrowser && m_modpackBrowser->canInstall();
    if (m_mode == QStringLiteral("import"))
        return importSourceValid();
    if (m_minecraftVersion.isEmpty())
        return false;
    if (m_loader.isEmpty())
        return true;
    return !m_loaderVersion.isEmpty() && !m_loaderLoading;
}

InstanceTask* NewInstanceController::createTask()
{
    if (!canCreate())
        return nullptr;

    InstanceTask* task = nullptr;
    QString originalName;
    QString originalVersion;
    QString iconOverride;

    if (m_mode == QStringLiteral("modpack")) {
        if (!m_modpackBrowser)
            return nullptr;
        const QString downloadUrl = m_modpackBrowser->selectedDownloadUrl();
        if (downloadUrl.isEmpty())
            return nullptr;
        QMap<QString, QString> extraInfo;
        extraInfo.insert(QStringLiteral("pack_id"), m_modpackBrowser->selectedAddonId());
        extraInfo.insert(QStringLiteral("pack_version_id"), m_modpackBrowser->selectedVersionId());
        task = new InstanceImportTask(QUrl(downloadUrl), true, nullptr, extraInfo);
        originalName = m_modpackBrowser->selectedName();
        originalVersion = m_modpackBrowser->selectedVersionName();
        if ((m_iconKey.isEmpty() || m_iconKey == QStringLiteral("default")) &&
            !m_modpackBrowser->iconPath().isEmpty()) {
            const QString installName = m_modpackBrowser->iconInstallName();
            if (!installName.isEmpty()) {
                APPLICATION->icons()->installIcon(m_modpackBrowser->iconPath(), installName);
                const int dot = installName.lastIndexOf(QLatin1Char('.'));
                iconOverride = dot > 0 ? installName.left(dot) : installName;
            }
        }
    } else if (m_mode == QStringLiteral("import")) {
        const QString text = m_importSource.trimmed();
        const QFileInfo local(text);
        const QUrl sourceUrl = local.exists() ? QUrl::fromLocalFile(local.absoluteFilePath())
                                              : QUrl::fromUserInput(text);
        task = new InstanceImportTask(sourceUrl, false);
        originalName = m_name.trimmed();
    } else {
        if (!m_minecraftList)
            return nullptr;
        BaseVersion::Ptr minecraft = m_minecraftList->findVersion(m_minecraftVersion);
        if (!minecraft)
            return nullptr;
        if (m_loader.isEmpty()) {
            task = new VanillaCreationTask(minecraft);
        } else {
            if (!m_loaderList)
                return nullptr;
            BaseVersion::Ptr loaderVersion = m_loaderList->findVersion(m_loaderVersion);
            if (!loaderVersion)
                return nullptr;
            task = new VanillaCreationTask(minecraft, loaderUid(m_loader), loaderVersion);
        }
    }

    if (!task)
        return nullptr;

    task->setName(m_name.trimmed());
    task->setGroup(m_group);
    const QString iconKey = iconOverride.isEmpty()
                                ? (m_iconKey.isEmpty() ? QStringLiteral("default") : m_iconKey)
                                : iconOverride;
    task->setIcon(iconKey);
    task->setTargetDir(m_targetDir);
    if (!originalName.isEmpty() || !originalVersion.isEmpty())
        task->setOriginalName(originalName.trimmed(), originalVersion);
    return task;
}
