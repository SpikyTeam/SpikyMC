// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Controller for the QML "Version & loader" page of an instance.
 */

#include "InstanceVersionController.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <algorithm>

#include "Application.h"
#include "DesktopServices.h"
#include "Version.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "minecraft/auth/AccountList.h"
#include "meta/Index.h"
#include "meta/VersionList.h"
#include "settings/SettingsObject.h"
#include "tasks/SequentialTask.h"
#include "ui/GuiUtil.h"

InstanceVersionController::InstanceVersionController(MinecraftInstance* instance, QWidget* window, QObject* parent)
    : QObject(parent),
      m_instance(instance),
      m_window(window),
      m_profile(instance ? instance->getPackProfile() : nullptr),
      m_components(new InstanceComponentModel(m_profile, this)),
      m_versions(new VersionListFilterModel(this))
{
    m_loaders = {
        QVariantMap{ { QStringLiteral("uid"), QStringLiteral("net.neoforged") }, { QStringLiteral("name"), tr("NeoForge") } },
        QVariantMap{ { QStringLiteral("uid"), QStringLiteral("net.minecraftforge") }, { QStringLiteral("name"), tr("Forge") } },
        QVariantMap{ { QStringLiteral("uid"), QStringLiteral("net.fabricmc.fabric-loader") }, { QStringLiteral("name"), tr("Fabric") } },
        QVariantMap{ { QStringLiteral("uid"), QStringLiteral("org.quiltmc.quilt-loader") }, { QStringLiteral("name"), tr("Quilt") } },
        QVariantMap{ { QStringLiteral("uid"), QStringLiteral("com.mumfrey.liteloader") }, { QStringLiteral("name"), tr("LiteLoader") } },
    };

    if (m_profile)
        connect(m_profile, &PackProfile::resolveFinished, this, &InstanceVersionController::onResolveFinished);
}

PackProfile* InstanceVersionController::profile() const
{
    return m_profile;
}

int InstanceVersionController::rowForUid(const QString& uid) const
{
    if (!m_profile)
        return -1;
    const int total = m_profile->rowCount();
    for (int i = 0; i < total; ++i) {
        auto component = m_profile->getComponent(i);
        if (component && component->getID() == uid)
            return i;
    }
    return -1;
}

ComponentPtr InstanceVersionController::componentForUid(const QString& uid) const
{
    if (!m_profile)
        return nullptr;
    return m_profile->getComponent(uid);
}

QString InstanceVersionController::uidAt(int row) const
{
    return m_components ? m_components->uidAt(row) : QString();
}

int InstanceVersionController::componentRow(const QString& uid) const
{
    return m_components ? m_components->rowForUid(uid) : -1;
}

QVariantMap InstanceVersionController::componentInfo(const QString& uid) const
{
    return m_components ? m_components->infoForUid(uid) : QVariantMap();
}

bool InstanceVersionController::componentExists(const QString& uid) const
{
    return componentForUid(uid.trimmed()) != nullptr;
}

QString InstanceVersionController::suggestedUid(const QString& name) const
{
    QString proto = name.toLower();
    static const QRegularExpression removeChars(QStringLiteral("[^a-z]"));
    proto.remove(removeChars);
    if (proto.isEmpty())
        return {};
    return QStringLiteral("org.multimc.custom.") + proto;
}

void InstanceVersionController::beginBusy(const QString& status)
{
    m_busy = true;
    m_taskStatus = status;
    m_taskDetails.clear();
    m_taskProgress = -1;
    emit busyChanged();
    emit taskChanged();
}

void InstanceVersionController::detachTask()
{
    ++m_taskGeneration;
    for (const auto& connection : m_taskConnections)
        disconnect(connection);
    m_taskConnections.clear();
}

void InstanceVersionController::failBusy(const QString& title, const QString& error)
{
    ++m_taskGeneration;
    for (const auto& connection : m_taskConnections)
        disconnect(connection);
    m_taskConnections.clear();
    m_pendingSuccessMessage.clear();
    m_pendingErrorTitle.clear();
    m_busy = false;
    m_taskStatus.clear();
    m_taskDetails.clear();
    m_taskProgress = -1;
    emit busyChanged();
    emit taskChanged();
    emit errorOccurred(title, error);
}

void InstanceVersionController::attachTask(Task* task)
{
    detachTask();
    if (!task) {
        // The task may have finished synchronously before we attached.
        return;
    }

    const quint64 generation = m_taskGeneration;
    auto current = [this, generation] { return generation == m_taskGeneration; };

    if (!task->getStatus().isEmpty())
        m_taskStatus = task->getStatus();
    if (!task->getDetails().isEmpty())
        m_taskDetails = task->getDetails();
    if (task->getTotalProgress() > 0) {
        m_taskProgress = qBound(0.0, static_cast<double>(task->getProgress()) / static_cast<double>(task->getTotalProgress()), 1.0);
    }
    emit taskChanged();

    m_taskConnections << connect(task, &Task::status, this, [this, current](const QString& status) {
        if (!current())
            return;
        if (status.isEmpty() || m_taskStatus == status)
            return;
        m_taskStatus = status;
        emit taskChanged();
    });
    m_taskConnections << connect(task, &Task::details, this, [this, current](const QString& details) {
        if (!current())
            return;
        if (m_taskDetails == details)
            return;
        m_taskDetails = details;
        emit taskChanged();
    });
    m_taskConnections << connect(task, &Task::progress, this, [this, current](qint64 value, qint64 total) {
        if (!current())
            return;
        const double progress = total > 0 ? qBound(0.0, static_cast<double>(value) / static_cast<double>(total), 1.0) : -1.0;
        if (qFuzzyCompare(m_taskProgress, progress))
            return;
        m_taskProgress = progress;
        emit taskChanged();
    });
}

void InstanceVersionController::onResolveFinished(bool success, const QString& error)
{
    if (m_downloadTask)
        return;
    if (!m_busy) {
        // Initial load or conflict cleanup: refresh dependent views, but do
        // not show a toast or error dialog for a background resolution.
        emit packChanged();
        return;
    }

    detachTask();
    const QString successMessage = m_pendingSuccessMessage;
    const QString errorTitle = m_pendingErrorTitle.isEmpty() ? tr("Error") : m_pendingErrorTitle;
    m_pendingSuccessMessage.clear();
    m_pendingErrorTitle.clear();

    m_busy = false;
    m_taskStatus.clear();
    m_taskDetails.clear();
    m_taskProgress = -1;
    emit busyChanged();
    emit taskChanged();
    emit packChanged();

    if (success) {
        if (!successMessage.isEmpty())
            emit toastRequested(successMessage);
    } else {
        emit errorOccurred(errorTitle, error.isEmpty() ? tr("The component update failed.") : error);
    }
}

void InstanceVersionController::initialize()
{
    if (!m_profile || m_busy || m_profile->isLoaded())
        return;
    auto result = m_profile->reload(Net::Mode::Online);
    if (!result) {
        emit errorOccurred(tr("Error"), result.error());
        return;
    }
    emit packChanged();
}

void InstanceVersionController::reload()
{
    if (!m_profile || m_busy)
        return;

    beginBusy(tr("Reloading components…"));
    m_pendingSuccessMessage = tr("Components reloaded");
    m_pendingErrorTitle = tr("Error");

    auto result = m_profile->reload(Net::Mode::Online);
    if (!result) {
        failBusy(tr("Error"), result.error());
        return;
    }
    attachTask(m_profile->getCurrentTask().get());
}

void InstanceVersionController::configureChangeVersionFilters(Meta::VersionList* list, const QString& uid,
                                                              const QString& currentVersion)
{
    m_versions->setSearch(QString());
    m_versions->setFilterByParent(true);
    m_versions->setParentVersion(m_profile ? m_profile->getComponentVersion(QStringLiteral("net.minecraft")) : QString());
    m_versions->setParentFilterAllowsEmpty(true);

    const bool isMinecraft = uid == QStringLiteral("net.minecraft");
    m_versions->setTypeFilterEnabled(isMinecraft);
    if (!isMinecraft)
        return;

    bool showSnapshots = false;
    bool showOld = false;
    bool showExperiments = false;
    if (list && !currentVersion.isEmpty()) {
        if (auto base = list->findVersion(currentVersion)) {
            if (auto version = std::dynamic_pointer_cast<Meta::Version>(base)) {
                const QString type = version->type();
                if (type.contains(QStringLiteral("snapshot"), Qt::CaseInsensitive))
                    showSnapshots = true;
                else if (type.contains(QStringLiteral("old_alpha"), Qt::CaseInsensitive) ||
                         type.contains(QStringLiteral("old_beta"), Qt::CaseInsensitive))
                    showOld = true;
                else if (type.contains(QStringLiteral("experiment"), Qt::CaseInsensitive))
                    showExperiments = true;
            }
        }
    }
    m_versions->setShowReleases(true);
    m_versions->setShowSnapshots(showSnapshots);
    m_versions->setShowOld(showOld);
    m_versions->setShowExperiments(showExperiments);
}

bool InstanceVersionController::beginChangeVersion(const QString& uid)
{
    if (!m_profile || m_busy)
        return false;

    auto component = componentForUid(uid);
    if (!component)
        return false;
    auto listPtr = component->getVersionList();
    if (!listPtr)
        return false;
    Meta::VersionList* list = listPtr.get();

    if (m_currentList)
        m_currentList->clearExternalRecommends();
    list->clearExternalRecommends();

    if (uid == QStringLiteral("org.lwjgl") || uid == QStringLiteral("org.lwjgl3")) {
        auto minecraft = m_profile->getComponent(QStringLiteral("net.minecraft"));
        if (minecraft) {
            auto requirement = std::find_if(minecraft->m_cachedRequires.cbegin(), minecraft->m_cachedRequires.cend(),
                                            [&uid](const Meta::Require& req) { return req.uid == uid; });
            if (requirement != minecraft->m_cachedRequires.cend()) {
                const QString lwjglVersion = !requirement->equalsVersion.isEmpty() ? requirement->equalsVersion : requirement->suggests;
                if (!lwjglVersion.isEmpty())
                    list->addExternalRecommends({ lwjglVersion });
            }
        }
    }

    m_mode = Mode::ChangeVersion;
    m_changeUid = uid;
    m_changeName = component->getName();
    m_pickerTitle = tr("Change %1 version").arg(m_changeName);
    m_currentVersion = component->getVersion();
    m_versionsEmptyText = tr("No versions are currently available.");
    m_versionsErrorText.clear();
    if (uid == QStringLiteral("net.fabricmc.intermediary") || uid == QStringLiteral("org.quiltmc.hashed")) {
        m_versionsEmptyText = tr("No intermediary mappings versions are currently available.");
        m_versionsErrorText = tr("Couldn't load or download the intermediary mappings version lists!");
    }

    configureChangeVersionFilters(list, uid, m_currentVersion);
    emit versionContextChanged();
    loadList(list, false);
    return true;
}

bool InstanceVersionController::beginInstallLoader()
{
    if (!m_profile || m_busy || m_loaders.isEmpty())
        return false;

    m_mode = Mode::InstallLoader;
    m_changeUid.clear();
    m_changeName.clear();
    m_versionsErrorText.clear();
    m_versionsEmptyText.clear();
    m_pickerTitle = tr("Install Loader");
    const QString firstUid = m_loaders.first().toMap().value(QStringLiteral("uid")).toString();
    selectLoader(firstUid);
    return !m_loaderUid.isEmpty();
}

void InstanceVersionController::configureLoaderFilters(const QString& uid, const QString& minecraftVersion)
{
    m_versions->setSearch(QString());
    m_versions->setTypeFilterEnabled(false);

    m_loaderSupported = true;
    if (uid == QStringLiteral("net.fabricmc.fabric-loader") || uid == QStringLiteral("org.quiltmc.quilt-loader")) {
        if (minecraftVersion.isEmpty() || Version(minecraftVersion) < Version(QStringLiteral("1.14")))
            m_loaderSupported = false;
    }

    m_versions->setFilterByParent(true);
    if (!m_loaderSupported) {
        m_versions->setParentVersion(QStringLiteral("AAA"));
        m_versions->setParentFilterAllowsEmpty(false);
    } else {
        m_versions->setParentVersion(minecraftVersion);
        m_versions->setParentFilterAllowsEmpty(true);
    }
}

void InstanceVersionController::selectLoader(const QString& uid)
{
    if (!m_profile)
        return;

    bool found = false;
    QString label;
    for (const QVariant& entry : m_loaders) {
        const QVariantMap map = entry.toMap();
        if (map.value(QStringLiteral("uid")).toString() == uid) {
            found = true;
            label = map.value(QStringLiteral("name")).toString();
            break;
        }
    }
    if (!found)
        return;

    m_mode = Mode::InstallLoader;
    m_loaderUid = uid;
    m_loaderName = label;
    m_pickerTitle = tr("Install %1").arg(label);

    const QString minecraftVersion = m_profile->getComponentVersion(QStringLiteral("net.minecraft"));
    m_currentVersion = m_profile->getComponentVersion(uid);
    m_versionsEmptyText = tr("No versions are currently available for Minecraft %1").arg(minecraftVersion);
    m_versionsErrorText.clear();
    m_versionError.clear();

    configureLoaderFilters(uid, minecraftVersion);

    auto list = APPLICATION->metadataIndex()->get(uid).get();
    if (m_currentList && m_currentList != list)
        m_currentList->clearExternalRecommends();
    m_currentList = list;

    emit loaderChanged();
    emit versionContextChanged();
    loadList(list, false);
}

void InstanceVersionController::loadList(Meta::VersionList* list, bool force)
{
    ++m_listRequestId;
    const quint64 requestId = m_listRequestId;
    for (const auto& connection : m_listConnections)
        disconnect(connection);
    m_listConnections.clear();

    m_currentList = list;
    m_versionError.clear();
    m_loadingVersions = false;
    m_versions->setSourceModel(list);
    if (!list) {
        emit versionsStateChanged();
        return;
    }

    if (!force && list->isLoaded()) {
        emit versionsStateChanged();
        return;
    }

    m_loadingVersions = true;
    emit versionsStateChanged();
    m_listTask = list->getLoadTask(force);
    Task* task = m_listTask.get();
    if (!task) {
        m_loadingVersions = false;
        emit versionsStateChanged();
        return;
    }

    m_listConnections << connect(task, &Task::succeeded, this, [this, requestId] {
        if (requestId != m_listRequestId)
            return;
        m_versionError.clear();
        emit versionsStateChanged();
    });
    m_listConnections << connect(task, &Task::failed, this, [this, requestId](const QString& reason) {
        if (requestId != m_listRequestId)
            return;
        m_versionError = reason;
        emit versionsStateChanged();
    });
    m_listConnections << connect(task, &Task::finished, this, [this, requestId] {
        if (requestId != m_listRequestId)
            return;
        m_loadingVersions = false;
        emit versionsStateChanged();
    });
    task->start();
}

void InstanceVersionController::refreshVersions()
{
    if (!m_currentList)
        return;
    loadList(m_currentList, true);
}

QString InstanceVersionController::defaultVersion() const
{
    if (!m_versions)
        return {};
    if (!m_currentVersion.isEmpty() && m_versions->containsVersion(m_currentVersion))
        return m_currentVersion;
    const QString recommended = m_versions->recommendedVersion();
    if (!recommended.isEmpty())
        return recommended;
    return m_versions->firstVersion();
}

void InstanceVersionController::cancelVersionSelection()
{
    m_mode = Mode::None;
    ++m_listRequestId;
    m_loadingVersions = false;
    m_versionError.clear();
    m_changeUid.clear();
    m_changeName.clear();
    emit versionContextChanged();
    emit versionsStateChanged();
}

void InstanceVersionController::confirmChangeVersion(const QString& version)
{
    if (!m_profile || m_busy || version.isEmpty())
        return;
    if (m_mode != Mode::ChangeVersion && m_changeUid.isEmpty())
        return;

    const QString uid = m_changeUid;
    auto component = componentForUid(uid);
    if (!component)
        return;
    const QString name = component->getName();

    m_mode = Mode::None;
    const bool important = uid == QStringLiteral("net.minecraft");
    if (important) {
        auto* globalSettings = APPLICATION->settings();
        auto* instanceSettings = m_instance->settings();
        if (globalSettings->get(QStringLiteral("AutomaticJavaSwitch")).toBool() &&
            instanceSettings->get(QStringLiteral("AutomaticJava")).toBool() &&
            instanceSettings->get(QStringLiteral("OverrideJavaLocation")).toBool()) {
            instanceSettings->set(QStringLiteral("OverrideJavaLocation"), false);
            instanceSettings->set(QStringLiteral("JavaPath"), QString());
        }
        if (instanceSettings->get(QStringLiteral("UseLatestMinecraftVersion")).toBool())
            instanceSettings->set(QStringLiteral("UseLatestMinecraftVersion"), false);
    }

    beginBusy(tr("Changing version…"));
    m_pendingSuccessMessage = tr("Changed %1 to %2").arg(name, version);
    m_pendingErrorTitle = tr("Error");

    const bool ok = m_profile->setComponentVersion(uid, version, important);
    if (!ok) {
        failBusy(tr("Error"), tr("Couldn't change the version of %1.").arg(name));
        emit versionContextChanged();
        return;
    }

    if (!important)
        m_profile->resolve(Net::Mode::Online);
    attachTask(m_profile->getCurrentTask().get());
    emit versionContextChanged();
}

void InstanceVersionController::confirmInstallLoader(const QString& version)
{
    if (!m_profile || m_busy || version.isEmpty() || m_loaderUid.isEmpty())
        return;

    m_installUid = m_loaderUid;
    m_installVersion = version;
    m_installLoaderName = m_loaderName;
    m_mode = Mode::None;

    m_conflicts.clear();
    m_conflictIndex = 0;
    m_conflictActive = false;
    m_conflictModified = false;

    const auto knownLoader = Component::KNOWN_MODLOADERS.find(m_installUid);
    if (knownLoader != Component::KNOWN_MODLOADERS.cend()) {
        for (const QString& conflictId : knownLoader->knownConflictingComponents) {
            auto conflict = m_profile->getComponent(conflictId);
            if (conflict && conflict->isEnabled() && !conflict->isCustom())
                m_conflicts.append(conflict);
        }
    }

    emit versionContextChanged();
    if (m_conflicts.isEmpty()) {
        finishInstallLoader();
        return;
    }
    showCurrentConflict();
}

void InstanceVersionController::showCurrentConflict()
{
    if (m_conflictIndex < 0 || m_conflictIndex >= m_conflicts.size()) {
        m_conflictActive = false;
        m_conflictMessage.clear();
        m_conflictCanDisable = false;
        m_conflictCanRemove = false;
        emit conflictChanged();
        finishInstallLoader();
        return;
    }

    auto conflict = m_conflicts.at(m_conflictIndex);
    const QString targetVersion = QStringLiteral("%1 %2").arg(m_installLoaderName, m_installVersion);
    const QString conflictVersion = QStringLiteral("%1 %2").arg(conflict->getName(), conflict->getVersion());
    m_conflictMessage = tr("%1 is known to conflict with %2, which is enabled on this instance. Having both enabled at the same time "
                           "will likely break the instance.\n\nWhat would you like to do with %2?")
                            .arg(targetVersion, conflictVersion);
    m_conflictCanDisable = conflict->canBeDisabled();
    m_conflictCanRemove = conflict->isRemovable();
    m_conflictActive = true;
    emit conflictChanged();
}

void InstanceVersionController::resolveConflict(int action)
{
    if (!m_conflictActive || m_conflictIndex < 0 || m_conflictIndex >= m_conflicts.size())
        return;
    if (action < 0) {
        cancelConflictResolution();
        return;
    }

    auto conflict = m_conflicts.at(m_conflictIndex);
    if (action == 1 && conflict->canBeDisabled()) {
        conflict->setEnabled(false);
        m_conflictModified = true;
    } else if (action == 2 && conflict->isRemovable()) {
        const QString id = conflict->getID();
        if (m_profile->remove(id))
            m_conflictModified = true;
    }

    ++m_conflictIndex;
    showCurrentConflict();
}

void InstanceVersionController::cancelConflictResolution()
{
    if (!m_conflictActive && m_conflicts.isEmpty())
        return;

    m_conflictActive = false;
    m_conflictMessage.clear();
    m_conflictCanDisable = false;
    m_conflictCanRemove = false;
    m_conflicts.clear();
    m_conflictIndex = -1;
    m_installVersion.clear();
    emit conflictChanged();

    const bool modified = m_conflictModified;
    m_conflictModified = false;
    if (modified && m_profile && !m_busy) {
        beginBusy(tr("Resolving components…"));
        m_pendingSuccessMessage.clear();
        m_pendingErrorTitle = tr("Error");
        m_profile->resolve(Net::Mode::Online);
        attachTask(m_profile->getCurrentTask().get());
    }
}

void InstanceVersionController::finishInstallLoader()
{
    const QString uid = m_installUid;
    const QString version = m_installVersion;
    const QString name = m_installLoaderName;

    m_conflicts.clear();
    m_conflictIndex = -1;
    m_conflictActive = false;
    m_conflictMessage.clear();
    m_conflictCanDisable = false;
    m_conflictCanRemove = false;
    m_conflictModified = false;
    m_installVersion.clear();

    if (!m_profile || uid.isEmpty() || version.isEmpty())
        return;

    if (auto component = m_profile->getComponent(uid); component && !component->isEnabled())
        component->setEnabled(true);

    beginBusy(tr("Installing %1…").arg(name));
    m_pendingSuccessMessage = tr("Installed %1 %2").arg(name, version);
    m_pendingErrorTitle = tr("Error");

    const bool ok = m_profile->setComponentVersion(uid, version);
    if (!ok) {
        failBusy(tr("Error"), tr("Couldn't install %1 %2.").arg(name, version));
        return;
    }
    if (auto component = m_profile->getComponent(uid))
        component->setEnabled(true);

    m_profile->resolve(Net::Mode::Online);
    attachTask(m_profile->getCurrentTask().get());
}

void InstanceVersionController::setComponentEnabled(const QString& uid, bool enabled)
{
    if (!m_profile || m_busy)
        return;
    auto component = componentForUid(uid);
    if (!component || component->isEnabled() == enabled)
        return;
    if (component->setEnabled(enabled))
        emit packChanged();
}

void InstanceVersionController::moveComponent(const QString& uid, bool up)
{
    if (!m_profile || m_busy)
        return;
    const int row = rowForUid(uid);
    if (row < 0)
        return;
    m_profile->move(row, up ? PackProfile::MoveUp : PackProfile::MoveDown);
    emit packChanged();
}

void InstanceVersionController::removeComponent(const QString& uid)
{
    if (!m_profile || m_busy)
        return;
    const int row = rowForUid(uid);
    if (row < 0)
        return;
    if (!m_profile->remove(row)) {
        emit errorOccurred(tr("Error"), tr("Couldn't remove file"));
        return;
    }

    beginBusy(tr("Removing component…"));
    m_pendingSuccessMessage = tr("Component removed");
    m_pendingErrorTitle = tr("Error");
    auto result = m_profile->reload(Net::Mode::Online);
    if (!result) {
        failBusy(tr("Error"), result.error());
        return;
    }
    attachTask(m_profile->getCurrentTask().get());
}

void InstanceVersionController::setJsonError(const QString& error)
{
    if (m_jsonError == error)
        return;
    m_jsonError = error;
    emit jsonErrorChanged();
}

void InstanceVersionController::customizeComponent(const QString& uid)
{
    if (!m_profile || m_busy)
        return;
    const int row = rowForUid(uid);
    if (row < 0)
        return;
    auto component = componentForUid(uid);
    if (!component)
        return;
    if (!component->getVersionFile()) {
        emit errorOccurred(tr("Error"), tr("The component metadata isn't loaded yet. Try reloading."));
        return;
    }
    if (!m_profile->customize(row)) {
        emit errorOccurred(tr("Error"), tr("Couldn't customize the component."));
        return;
    }
    emit packChanged();
    emit toastRequested(tr("Component customized"));
    editComponent(uid);
}

void InstanceVersionController::editComponent(const QString& uid)
{
    if (!componentForUid(uid))
        return;
    setJsonError(QString());
    emit jsonEditorRequested(uid);
}

QString InstanceVersionController::readComponentJson(const QString& uid)
{
    setJsonError(QString());
    auto component = componentForUid(uid);
    if (!component)
        return {};
    const QString filename = component->getFilename();
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        setJsonError(tr("Couldn't open %1 for reading.").arg(QFileInfo(filename).fileName()));
        return {};
    }
    return QString::fromUtf8(file.readAll());
}

bool InstanceVersionController::saveComponentJson(const QString& uid, const QString& text)
{
    setJsonError(QString());
    if (!m_profile || m_busy)
        return false;
    auto component = componentForUid(uid);
    if (!component) {
        setJsonError(tr("The component no longer exists."));
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        setJsonError(tr("Invalid JSON at character %1: %2").arg(parseError.offset + 1).arg(parseError.errorString()));
        return false;
    }
    if (!document.isObject()) {
        setJsonError(tr("The component definition must be a JSON object."));
        return false;
    }

    const QString filename = component->getFilename();
    QSaveFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        setJsonError(tr("Couldn't open %1 for writing.").arg(QFileInfo(filename).fileName()));
        return false;
    }
    QByteArray data = text.toUtf8();
    if (!data.endsWith('\n'))
        data.append('\n');
    if (file.write(data) != data.size() || !file.commit()) {
        setJsonError(tr("Couldn't write %1.").arg(QFileInfo(filename).fileName()));
        return false;
    }

    if (auto result = m_profile->reload(Net::Mode::Offline); !result) {
        setJsonError(tr("The file was saved, but reloading the component failed: %1").arg(result.error()));
        emit packChanged();
        return false;
    }
    emit packChanged();
    emit toastRequested(tr("Component saved"));
    return true;
}

void InstanceVersionController::revertComponent(const QString& uid)
{
    if (!m_profile || m_busy)
        return;
    const int row = rowForUid(uid);
    if (row < 0)
        return;
    if (!m_profile->revertToBase(row)) {
        emit errorOccurred(tr("Error"), tr("Couldn't revert the component."));
        return;
    }
    emit packChanged();
    emit toastRequested(tr("Component reverted"));
}

void InstanceVersionController::addEmptyComponent(const QString& name, const QString& uid)
{
    if (!m_profile || m_busy)
        return;
    const QString trimmedName = name.trimmed();
    const QString trimmedUid = uid.trimmed();
    if (trimmedName.isEmpty() || trimmedUid.isEmpty() || m_profile->getComponent(trimmedUid)) {
        emit errorOccurred(tr("Error"), tr("Please choose a non-empty name and a unique component ID."));
        return;
    }
    if (!m_profile->installEmpty(trimmedUid, trimmedName)) {
        emit errorOccurred(tr("Error"), tr("Couldn't create the custom component."));
        return;
    }
    emit packChanged();
    emit toastRequested(tr("Custom component added"));
}

void InstanceVersionController::addJarMods()
{
    if (!m_profile || m_busy)
        return;
    const QStringList files = GuiUtil::browseForFiles(QStringLiteral("jarmod"), tr("Select jar mods"),
                                                      tr("Minecraft.jar mods") + QStringLiteral(" (*.zip *.jar)"),
                                                      APPLICATION->settings()->get(QStringLiteral("CentralModsDir")).toString(), m_window);
    if (!files.isEmpty()) {
        m_profile->installJarMods(files);
        emit packChanged();
    }
}

void InstanceVersionController::replaceMinecraftJar()
{
    if (!m_profile || m_busy)
        return;
    const QString file = GuiUtil::browseForFile(QStringLiteral("jar"), tr("Select jar"),
                                                tr("Minecraft.jar replacement") + QStringLiteral(" (*.jar)"),
                                                APPLICATION->settings()->get(QStringLiteral("CentralModsDir")).toString(), m_window);
    if (!file.isEmpty()) {
        m_profile->installCustomJar(file);
        emit packChanged();
    }
}

void InstanceVersionController::importComponents()
{
    if (!m_profile || m_busy)
        return;
    const QStringList files = GuiUtil::browseForFiles(QStringLiteral("component"), tr("Select components"),
                                                      tr("Components") + QStringLiteral(" (*.json)"),
                                                      APPLICATION->settings()->get(QStringLiteral("CentralModsDir")).toString(), m_window);
    if (files.isEmpty())
        return;
    if (!m_profile->installComponents(files))
        emit errorOccurred(tr("Failed to import components"), tr("Some components could not be imported. Check logs for details"));
    else
        emit packChanged();
}

void InstanceVersionController::addAgents()
{
    if (!m_profile || m_busy)
        return;
    const QStringList files = GuiUtil::browseForFiles(QStringLiteral("agent"), tr("Select agents"),
                                                      tr("Java agents") + QStringLiteral(" (*.jar)"),
                                                      APPLICATION->settings()->get(QStringLiteral("CentralModsDir")).toString(), m_window);
    if (!files.isEmpty()) {
        m_profile->installAgents(files);
        emit packChanged();
    }
}

void InstanceVersionController::openMinecraftFolder()
{
    if (m_instance)
        DesktopServices::openPath(m_instance->gameRoot(), true);
}

void InstanceVersionController::openLibrariesFolder()
{
    if (m_instance)
        DesktopServices::openPath(m_instance->getLocalLibraryPath(), true);
}

void InstanceVersionController::downloadAll()
{
    if (!m_profile || m_busy || !m_instance)
        return;

    if (!APPLICATION->accounts()->anyAccountIsValid()) {
        emit errorOccurred(tr("Error"),
                           tr("Cannot download Minecraft or update instances unless you have at least one account added.\n"
                              "Please add a Microsoft account."));
        return;
    }

    auto updateTasks = m_instance->createUpdateTask();
    if (updateTasks.isEmpty())
        return;

    auto task = makeShared<SequentialTask>();
    for (const auto& updateTask : updateTasks)
        task->addTask(updateTask);

    for (const auto& connection : m_downloadConnections)
        disconnect(connection);
    m_downloadConnections.clear();
    m_downloadTask = task;

    beginBusy(tr("Downloading instance files…"));
    m_pendingSuccessMessage = tr("Instance files downloaded");
    m_pendingErrorTitle = tr("Error updating instance");

    m_downloadConnections << connect(task.get(), &Task::status, this, [this](const QString& status) {
        if (status.isEmpty() || m_taskStatus == status)
            return;
        m_taskStatus = status;
        emit taskChanged();
    });
    m_downloadConnections << connect(task.get(), &Task::details, this, [this](const QString& details) {
        if (m_taskDetails == details)
            return;
        m_taskDetails = details;
        emit taskChanged();
    });
    m_downloadConnections << connect(task.get(), &Task::progress, this, [this](qint64 value, qint64 total) {
        const double progress = total > 0 ? qBound(0.0, static_cast<double>(value) / static_cast<double>(total), 1.0) : -1.0;
        if (qFuzzyCompare(m_taskProgress, progress))
            return;
        m_taskProgress = progress;
        emit taskChanged();
    });

    Task* rawTask = task.get();
    connect(rawTask, &Task::finished, this, [this, rawTask] {
        if (m_downloadTask.get() != rawTask)
            return;
        const bool success = rawTask->wasSuccessful();
        const QString reason = rawTask->failReason();
        const QString successMessage = m_pendingSuccessMessage;
        const QString errorTitle = m_pendingErrorTitle.isEmpty() ? tr("Error") : m_pendingErrorTitle;
        m_pendingSuccessMessage.clear();
        m_pendingErrorTitle.clear();

        for (const auto& connection : m_downloadConnections)
            disconnect(connection);
        m_downloadConnections.clear();
        m_downloadTask.reset();

        m_busy = false;
        m_taskStatus.clear();
        m_taskDetails.clear();
        m_taskProgress = -1;
        emit busyChanged();
        emit taskChanged();

        if (success) {
            if (!successMessage.isEmpty())
                emit toastRequested(successMessage);
        } else {
            emit errorOccurred(errorTitle, reason.isEmpty() ? tr("The instance update failed.") : reason);
        }
    });

    task->start();
}
