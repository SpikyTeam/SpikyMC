// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for the global launcher settings dialog.
 */

#include "GlobalSettingsController.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QLocale>
#include <QStandardPaths>
#include <QUrl>
#include <cmath>
#include <utility>

#include "Application.h"
#include "BuildConfig.h"
#include "DesktopServices.h"
#include "FileSystem.h"
#include "HardwareInfo.h"
#include "Json.h"
#include "QmlPromptDialog.h"
#include "QmlJavaInstallDialog.h"
#include "discordrpc/DiscordPresenceManager.h"
#include "java/JavaInstall.h"
#include "java/JavaInstallList.h"
#include "java/JavaUtils.h"
#include "net/PasteUpload.h"
#include "settings/Setting.h"
#include "settings/SettingsObject.h"
#include "tasks/Task.h"
#include "tools/BaseProfiler.h"
#include "translations/TranslationsModel.h"
#include "ui/themes/IconTheme.h"
#include "ui/themes/ITheme.h"
#include "ui/themes/ThemeManager.h"
#include "updater/ExternalUpdater.h"

namespace {
constexpr int kDefaultMaxMem = 4096;

QString managedJavaFolder(const QString& path)
{
    const QString base = APPLICATION->javaPath();
    if (!BuildConfig.JAVA_DOWNLOADER_ENABLED || base.trimmed().isEmpty())
        return {};
    const QDir root(base);
    if (root.isRoot() || !root.exists())
        return {};
    const QString binary = QFileInfo(path).canonicalFilePath();
    if (binary.isEmpty())
        return {};
    const QDir canonicalRoot(root.canonicalPath());
    const QString relative = canonicalRoot.relativeFilePath(binary);
    const QString name = relative.section('/', 0, 0);
    if (name.isEmpty() || name == "." || name == ".." || QDir::isAbsolutePath(relative))
        return {};
    const QFileInfo folder(canonicalRoot.filePath(name));
    if (!folder.isDir() || folder.isSymLink() || folder.canonicalFilePath() != folder.absoluteFilePath())
        return {};
    const QString executable = folder.filePath() + "/bin/" + JavaUtils::javaExecutable;
    if (binary != QFileInfo(executable).canonicalFilePath()
        && binary != QFileInfo(folder.filePath() + "/jre/bin/" + JavaUtils::javaExecutable).canonicalFilePath()
        && binary != folder.filePath() + "/" + JavaUtils::javaExecutable)
        return {};
    return folder.filePath();
}

QVariant readSetting(const QString& key, const QVariant& fallback)
{
    return APPLICATION->settings()->getOrRegisterSetting(key, fallback)->get();
}

void writeSetting(const QString& key, const QVariant& value)
{
    auto* settings = APPLICATION->settings();
    if (auto existing = settings->getSetting(key)) {
        existing->set(value);
        return;
    }
    if (auto created = settings->registerSetting(key, value))
        created->set(value);
}

QVariantList entriesFromJson(const QString& json)
{
    const QVariantMap map = Json::toMap(json);
    QVariantList entries;
    for (auto it = map.constBegin(); it != map.constEnd(); ++it) {
        entries.append(QVariantMap{
            {QStringLiteral("key"), it.key()},
            {QStringLiteral("value"), it.value().toString()},
        });
    }
    return entries;
}

QVariantList sanitizeEntries(const QVariantList& raw)
{
    QVariantList entries;
    entries.reserve(raw.size());
    for (const QVariant& item : raw) {
        const QVariantMap entry = item.toMap();
        entries.append(QVariantMap{
            {QStringLiteral("key"), entry.value(QStringLiteral("key")).toString()},
            {QStringLiteral("value"), entry.value(QStringLiteral("value")).toString()},
        });
    }
    return entries;
}

QVariantList filterEntries(const QVariantList& raw, bool requireCommand)
{
    QVariantList entries;
    for (const QVariant& item : sanitizeEntries(raw)) {
        auto entry = item.toMap();
        const QString key = entry.value(QStringLiteral("key")).toString().trimmed();
        QString value = entry.value(QStringLiteral("value")).toString();
        if (key.isEmpty())
            continue;
        if (requireCommand) {
            value = value.trimmed();
            if (value.isEmpty())
                continue;
        }
        entry.insert(QStringLiteral("key"), key);
        entry.insert(QStringLiteral("value"), value);
        entries.append(entry);
    }
    return entries;
}

QString entriesToJson(const QVariantList& entries)
{
    QVariantMap map;
    for (const QVariant& item : entries) {
        const QVariantMap entry = item.toMap();
        map.insert(entry.value(QStringLiteral("key")).toString(), entry.value(QStringLiteral("value")).toString());
    }
    return Json::fromMap(map);
}

QStringList stringsFromVariant(const QVariant& value)
{
    if (value.typeId() == QMetaType::QStringList)
        return value.toStringList();
    QStringList result;
    const QVariantList list = value.toList();
    result.reserve(list.size());
    for (const QVariant& item : list)
        result.append(item.toString());
    return result;
}

QString resolveDirectoryStart(const QString& current)
{
    if (current.isEmpty())
        return QDir::homePath();
    QFileInfo info(current);
    if (info.isAbsolute())
        return current;
    return QDir(APPLICATION->dataRoot()).filePath(current);
}

QString resolveFileStart(const QString& current)
{
    if (current.isEmpty())
        return QDir::homePath();
    QFileInfo info(current);
    const QString path = info.isAbsolute() ? current : QDir(APPLICATION->dataRoot()).filePath(current);
    const QFileInfo resolved(path);
    if (resolved.isDir())
        return resolved.absoluteFilePath();
    return resolved.absolutePath();
}

int releaseTypesToMode(const QString& json)
{
    const QStringList types = Json::toStringList(json);
    const bool hasRelease = types.contains(QStringLiteral("release"), Qt::CaseInsensitive);
    const bool hasBeta = types.contains(QStringLiteral("beta"), Qt::CaseInsensitive);
    if (hasRelease && hasBeta)
        return 2;
    if (hasRelease)
        return 1;
    return 0;
}

QString releaseTypesFromMode(int mode)
{
    switch (mode) {
    case 1:
        return QStringLiteral("[\"release\"]");
    case 2:
        return QStringLiteral("[\"release\", \"beta\"]");
    default:
        return QStringLiteral("[]");
    }
}

}  // namespace

GlobalSettingsController::GlobalSettingsController(QWidget* parentWidget, QObject* parent)
    : QObject(parent), m_parentWidget(parentWidget)
{
    m_pasteServices = {
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("mclo.gs")},
            {QStringLiteral("value"), static_cast<int>(PasteUpload::Type::Mclogs)},
        },
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("0x0.st")},
            {QStringLiteral("value"), static_cast<int>(PasteUpload::Type::NullPointer)},
        },
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("paste.gg")},
            {QStringLiteral("value"), static_cast<int>(PasteUpload::Type::PasteGG)},
        },
        QVariantMap{
            {QStringLiteral("label"), QStringLiteral("hastebin")},
            {QStringLiteral("value"), static_cast<int>(PasteUpload::Type::Hastebin)},
        },
    };

    if (auto* translations = APPLICATION->translations()) {
        // The settings dialog is loaded lazily, so build the small language
        // list up front (English + built-in Russian) and keep it in sync once
        // the remote index arrives.
        refreshLanguageList();
        const auto refresh = [this] { refreshLanguageList(); };
        connect(translations, &QAbstractItemModel::dataChanged, this, refresh);
        connect(translations, &QAbstractItemModel::rowsInserted, this, refresh);
        connect(translations, &QAbstractItemModel::rowsRemoved, this, refresh);
        connect(translations, &QAbstractItemModel::modelReset, this, refresh);
    }
}

GlobalSettingsController::~GlobalSettingsController() = default;

bool GlobalSettingsController::updaterAvailable() const
{
    return APPLICATION->updater() != nullptr;
}

bool GlobalSettingsController::javaDownloaderEnabled() const
{
    return BuildConfig.JAVA_DOWNLOADER_ENABLED;
}

int GlobalSettingsController::memoryLimit() const
{
    const auto total = HardwareInfo::totalRamMiB();
    if (total == 0)
        return 16384;
    const auto limit = (total / 512) * 512;
    return static_cast<int>(qBound<uint64_t>(4096, limit, 262144));
}

QString GlobalSettingsController::detectedGlfwPath() const
{
    return APPLICATION->m_detectedGLFWPath;
}

QString GlobalSettingsController::detectedOpenALPath() const
{
    return APPLICATION->m_detectedOpenALPath;
}

QString GlobalSettingsController::detectedSdlPath() const
{
    return APPLICATION->m_detectedSDLPath;
}

QVariant GlobalSettingsController::value(const QString& key) const
{
    return m_settings.value(key);
}

void GlobalSettingsController::setValue(const QString& key, const QVariant& value)
{
    QVariant normalized = value;
    if (key == QStringLiteral("AdditionalInstanceDirs")) {
        normalized = QVariant(stringsFromVariant(value));
    } else if (key == QStringLiteral("Env") || key == QStringLiteral("WorldTools")) {
        normalized = QVariant(filterEntries(value.toList(), key == QStringLiteral("WorldTools")));
    } else if (normalized.typeId() == QMetaType::Double || normalized.typeId() == QMetaType::Float) {
        const double number = normalized.toDouble();
        if (std::isfinite(number) && std::abs(number - std::round(number)) < 1e-9)
            normalized = QVariant(static_cast<int>(std::lround(number)));
    }

    if (m_settings.value(key) == normalized)
        return;
    m_settings.insert(key, normalized);
    emit settingsChanged();
    emit dirtyChanged();
}

QVariantList GlobalSettingsController::mapEntries(const QString& key) const
{
    return m_settings.value(key).toList();
}

void GlobalSettingsController::setMapEntries(const QString& key, const QVariantList& entries)
{
    setValue(key, QVariant(entries));
}

void GlobalSettingsController::loadSettings()
{
    QVariantMap m;

    auto boolValue = [&](const QString& key, bool fallback) { return readSetting(key, fallback).toBool(); };
    auto intValue = [&](const QString& key, int fallback) { return readSetting(key, fallback).toInt(); };
    auto stringValue = [&](const QString& key, const QString& fallback) {
        return readSetting(key, fallback).toString();
    };

    // Launcher
    m[QStringLiteral("MenuBarInsteadOfToolBar")] = boolValue(QStringLiteral("MenuBarInsteadOfToolBar"), false);
    m[QStringLiteral("NumberOfConcurrentTasks")] = intValue(QStringLiteral("NumberOfConcurrentTasks"), 10);
    m[QStringLiteral("NumberOfConcurrentDownloads")] = intValue(QStringLiteral("NumberOfConcurrentDownloads"), 6);
    m[QStringLiteral("NumberOfManualRetries")] = intValue(QStringLiteral("NumberOfManualRetries"), 1);
    m[QStringLiteral("RequestTimeout")] = intValue(QStringLiteral("RequestTimeout"), 60);
    m[QStringLiteral("ConsoleMaxLines")] = intValue(QStringLiteral("ConsoleMaxLines"), 100000);
    m[QStringLiteral("ConsoleOverflowStop")] = boolValue(QStringLiteral("ConsoleOverflowStop"), true);
    m[QStringLiteral("InstanceDir")] = stringValue(QStringLiteral("InstanceDir"), QStringLiteral("instances"));
    m[QStringLiteral("AdditionalInstanceDirs")] =
        QVariant(readSetting(QStringLiteral("AdditionalInstanceDirs"), QVariant(QStringList())).toStringList());
    m[QStringLiteral("CentralModsDir")] = stringValue(QStringLiteral("CentralModsDir"), QStringLiteral("mods"));
    m[QStringLiteral("IconsDir")] = stringValue(QStringLiteral("IconsDir"), QStringLiteral("icons"));
    m[QStringLiteral("DownloadsDir")] = stringValue(QStringLiteral("DownloadsDir"), QString());
    m[QStringLiteral("SkinsDir")] = stringValue(QStringLiteral("SkinsDir"), QStringLiteral("skins"));
    m[QStringLiteral("JavaDir")] = stringValue(QStringLiteral("JavaDir"), QStringLiteral("java"));
    m[QStringLiteral("DownloadsDirWatchRecursive")] =
        boolValue(QStringLiteral("DownloadsDirWatchRecursive"), false);
    m[QStringLiteral("MoveModsFromDownloadsDir")] = boolValue(QStringLiteral("MoveModsFromDownloadsDir"), false);
    m[QStringLiteral("InstSortMode")] = stringValue(QStringLiteral("InstSortMode"), QStringLiteral("Name"));
    m[QStringLiteral("InstRenamingMode")] =
        stringValue(QStringLiteral("InstRenamingMode"), QStringLiteral("AskEverytime"));
    m[QStringLiteral("EditInstanceOnDoubleClick")] =
        boolValue(QStringLiteral("EditInstanceOnDoubleClick"), false);
    m[QStringLiteral("ModMetadataDisabled")] = boolValue(QStringLiteral("ModMetadataDisabled"), false);
    m[QStringLiteral("ModDependenciesDisabled")] = boolValue(QStringLiteral("ModDependenciesDisabled"), false);
    m[QStringLiteral("ShowModIncompat")] = boolValue(QStringLiteral("ShowModIncompat"), false);
    m[QStringLiteral("SkipModpackUpdatePrompt")] =
        boolValue(QStringLiteral("SkipModpackUpdatePrompt"), false);
    m[QStringLiteral("DownloadGameFilesDuringInstanceCreation")] =
        boolValue(QStringLiteral("DownloadGameFilesDuringInstanceCreation"), true);
    m[QStringLiteral("ModUpdateReleaseTypesMode")] =
        releaseTypesToMode(stringValue(QStringLiteral("ModUpdateReleaseTypes"), QStringLiteral("[]")));

    if (auto* updater = APPLICATION->updater()) {
        m[QStringLiteral("AutoUpdateCheck")] = updater->getAutomaticallyChecksForUpdates();
        m[QStringLiteral("UpdateIntervalHours")] =
            qMax(1, static_cast<int>(std::lround(updater->getUpdateCheckInterval() / 3600.0)));
    } else {
        m[QStringLiteral("AutoUpdateCheck")] = false;
        m[QStringLiteral("UpdateIntervalHours")] = 1;
    }

    // Language
    m[QStringLiteral("Language")] = stringValue(QStringLiteral("Language"), QString());
    m[QStringLiteral("UseSystemLocale")] = boolValue(QStringLiteral("UseSystemLocale"), false);

    // Appearance
    m[QStringLiteral("ThemeMode")] = stringValue(QStringLiteral("ThemeMode"), QStringLiteral("system"));
    m[QStringLiteral("ThemeAccent")] = stringValue("ThemeAccent", "#52a535");
    m[QStringLiteral("ThemeRounding")] = intValue("ThemeRounding", 100);
    m[QStringLiteral("ThemeNeutral")] = boolValue("ThemeNeutral", false);
    m[QStringLiteral("ThemeFont")] = stringValue("ThemeFont", {});
    m[QStringLiteral("IconTheme")] = stringValue(QStringLiteral("IconTheme"), QStringLiteral("spikymc"));
    m[QStringLiteral("ApplicationTheme")] = stringValue(QStringLiteral("ApplicationTheme"), QStringLiteral("spikymc"));
    m[QStringLiteral("ConsoleFont")] = stringValue(QStringLiteral("ConsoleFont"), QStringLiteral("monospace"));
    m[QStringLiteral("ConsoleFontSize")] = intValue(QStringLiteral("ConsoleFontSize"), 11);

    // Minecraft
    m[QStringLiteral("ElyPatchPreference")] = intValue(QStringLiteral("ElyPatchPreference"), 1);
    m[QStringLiteral("LaunchMaximized")] = boolValue(QStringLiteral("LaunchMaximized"), false);
    m[QStringLiteral("MinecraftWinWidth")] = intValue(QStringLiteral("MinecraftWinWidth"), 854);
    m[QStringLiteral("MinecraftWinHeight")] = intValue(QStringLiteral("MinecraftWinHeight"), 480);
    m[QStringLiteral("CloseAfterLaunch")] = boolValue(QStringLiteral("CloseAfterLaunch"), false);
    m[QStringLiteral("QuitAfterGameStop")] = boolValue(QStringLiteral("QuitAfterGameStop"), false);
    m[QStringLiteral("ShowGameTime")] = boolValue(QStringLiteral("ShowGameTime"), true);
    m[QStringLiteral("RecordGameTime")] = boolValue(QStringLiteral("RecordGameTime"), true);
    m[QStringLiteral("ShowGlobalGameTime")] = boolValue(QStringLiteral("ShowGlobalGameTime"), true);
    m[QStringLiteral("ShowGameTimeWithoutDays")] =
        boolValue(QStringLiteral("ShowGameTimeWithoutDays"), false);
    m[QStringLiteral("ShowConsole")] = boolValue(QStringLiteral("ShowConsole"), false);
    m[QStringLiteral("AutoCloseConsole")] = boolValue(QStringLiteral("AutoCloseConsole"), false);
    m[QStringLiteral("ShowConsoleOnError")] = boolValue(QStringLiteral("ShowConsoleOnError"), true);
    m[QStringLiteral("PreLoadCommand")] = stringValue(QStringLiteral("PreLoadCommand"), QString());
    m[QStringLiteral("PreLaunchCommand")] = stringValue(QStringLiteral("PreLaunchCommand"), QString());
    m[QStringLiteral("WrapperCommand")] = stringValue(QStringLiteral("WrapperCommand"), QString());
    m[QStringLiteral("PostExitCommand")] = stringValue(QStringLiteral("PostExitCommand"), QString());
    m[QStringLiteral("Env")] =
        filterEntries(entriesFromJson(stringValue(QStringLiteral("Env"), QStringLiteral("{}"))), false);
    m[QStringLiteral("UseNativeGLFW")] = boolValue(QStringLiteral("UseNativeGLFW"), false);
    m[QStringLiteral("CustomGLFWPath")] = stringValue(QStringLiteral("CustomGLFWPath"), QString());
    m[QStringLiteral("UseNativeOpenAL")] = boolValue(QStringLiteral("UseNativeOpenAL"), false);
    m[QStringLiteral("CustomOpenALPath")] = stringValue(QStringLiteral("CustomOpenALPath"), QString());
    m[QStringLiteral("UseNativeSDL")] = boolValue(QStringLiteral("UseNativeSDL"), false);
    m[QStringLiteral("CustomSDLPath")] = stringValue(QStringLiteral("CustomSDLPath"), QString());
    m[QStringLiteral("EnableFeralGamemode")] = boolValue(QStringLiteral("EnableFeralGamemode"), false);
    m[QStringLiteral("EnableMangoHud")] = boolValue(QStringLiteral("EnableMangoHud"), false);
    m[QStringLiteral("UseDiscreteGpu")] = boolValue(QStringLiteral("UseDiscreteGpu"), false);
    m[QStringLiteral("UseZink")] = boolValue(QStringLiteral("UseZink"), false);
    m[QStringLiteral("OnlineFixes")] = boolValue(QStringLiteral("OnlineFixes"), false);

    // Java
    m[QStringLiteral("JavaPath")] = stringValue(QStringLiteral("JavaPath"), QString());
    m[QStringLiteral("IgnoreJavaCompatibility")] =
        boolValue(QStringLiteral("IgnoreJavaCompatibility"), false);
    m[QStringLiteral("IgnoreJavaWizard")] = boolValue(QStringLiteral("IgnoreJavaWizard"), false);
    m[QStringLiteral("AutomaticJavaSwitch")] = boolValue(QStringLiteral("AutomaticJavaSwitch"), true);
    m[QStringLiteral("AutomaticJavaDownload")] = boolValue(QStringLiteral("AutomaticJavaDownload"), true);
    m[QStringLiteral("MinMemAlloc")] = intValue(QStringLiteral("MinMemAlloc"), 512);
    m[QStringLiteral("MaxMemAlloc")] = intValue(QStringLiteral("MaxMemAlloc"), kDefaultMaxMem);
    m[QStringLiteral("PermGen")] = intValue(QStringLiteral("PermGen"), 128);
    m[QStringLiteral("LowMemWarning")] = boolValue(QStringLiteral("LowMemWarning"), true);
    m[QStringLiteral("JvmArgs")] = stringValue(QStringLiteral("JvmArgs"), QString());

    // API
    m[QStringLiteral("PastebinType")] =
        intValue(QStringLiteral("PastebinType"), static_cast<int>(PasteUpload::Type::Mclogs));
    m[QStringLiteral("PastebinCustomAPIBase")] = stringValue(QStringLiteral("PastebinCustomAPIBase"), QString());
    m[QStringLiteral("FallbackMRBlockedMods")] = boolValue(QStringLiteral("FallbackMRBlockedMods"), true);
    m[QStringLiteral("MSAClientIDOverride")] = stringValue(QStringLiteral("MSAClientIDOverride"), QString());
    m[QStringLiteral("ElyClientIDOverride")] = stringValue(QStringLiteral("ElyClientIDOverride"), QString());
    m[QStringLiteral("MetaURLOverride")] = stringValue(QStringLiteral("MetaURLOverride"), QString());
    m[QStringLiteral("MetaRefreshOnLaunch")] = boolValue(QStringLiteral("MetaRefreshOnLaunch"), true);
    m[QStringLiteral("ResourceURLOverride")] = stringValue(QStringLiteral("ResourceURLOverride"), QString());
    m[QStringLiteral("LegacyFMLLibsURLOverride")] =
        stringValue(QStringLiteral("LegacyFMLLibsURLOverride"), QString());
    m[QStringLiteral("FlameKeyOverride")] = stringValue(QStringLiteral("FlameKeyOverride"), QString());
    m[QStringLiteral("ModrinthToken")] = stringValue(QStringLiteral("ModrinthToken"), QString());
    m[QStringLiteral("UserAgentOverride")] = stringValue(QStringLiteral("UserAgentOverride"), QString());
    m[QStringLiteral("TechnicClientID")] = stringValue(QStringLiteral("TechnicClientID"), QString());

    // External tools
    m[QStringLiteral("JsonEditor")] = stringValue(QStringLiteral("JsonEditor"), QString());
    m[QStringLiteral("JProfilerPath")] = stringValue(QStringLiteral("JProfilerPath"), QString());
    m[QStringLiteral("JVisualVMPath")] = stringValue(QStringLiteral("JVisualVMPath"), QString());
    m[QStringLiteral("WorldTools")] =
        filterEntries(entriesFromJson(stringValue(QStringLiteral("WorldTools"), QStringLiteral("{}"))), true);

    // Proxy
    m[QStringLiteral("ProxyType")] = stringValue(QStringLiteral("ProxyType"), QStringLiteral("None"));
    m[QStringLiteral("ProxyAddr")] = stringValue(QStringLiteral("ProxyAddr"), QStringLiteral("127.0.0.1"));
    m[QStringLiteral("ProxyPort")] = intValue(QStringLiteral("ProxyPort"), 8080);
    m[QStringLiteral("ProxyUser")] = stringValue(QStringLiteral("ProxyUser"), QString());
    m[QStringLiteral("ProxyPass")] = stringValue(QStringLiteral("ProxyPass"), QString());

    // Discord RPC
    m[QStringLiteral("DiscordPresence")] = boolValue(QStringLiteral("DiscordPresence"), true);
    m[QStringLiteral("DiscordShowLauncherPresence")] =
        boolValue(QStringLiteral("DiscordShowLauncherPresence"), true);
    m[QStringLiteral("DiscordShowGamePresence")] = boolValue(QStringLiteral("DiscordShowGamePresence"), true);
    m[QStringLiteral("DiscordShowInstanceName")] = boolValue(QStringLiteral("DiscordShowInstanceName"), true);
    m[QStringLiteral("DiscordShowVersion")] = boolValue(QStringLiteral("DiscordShowVersion"), true);

    m_settings = m;
    m_original = m;
    m_loadRevision++;

    refreshOptions();

    emit settingsChanged();
    emit dirtyChanged();
    emit loaded();
}

QString GlobalSettingsController::systemLanguage() const
{
    const QString locale = QLocale::system().name();
    const QString language = locale.section(QLatin1Char('_'), 0, 0);
    const auto hasCode = [this](const QString& code) {
        for (const QVariant& item : m_languages) {
            if (item.toMap().value(QStringLiteral("code")).toString() == code)
                return true;
        }
        return false;
    };
    if (hasCode(locale))
        return locale;
    if (hasCode(language))
        return language;
    return QStringLiteral("en_US");
}

QVariantList GlobalSettingsController::collectLanguages() const
{
    QVariantList languages;
    if (auto* translations = APPLICATION->translations()) {
        const int rows = translations->rowCount();
        languages.reserve(rows);
        for (int row = 0; row < rows; ++row) {
            const QModelIndex index = translations->index(row, 0);
            languages.append(QVariantMap{
                {QStringLiteral("code"), translations->data(index, Qt::UserRole).toString()},
                {QStringLiteral("name"), translations->data(index, Qt::DisplayRole).toString()},
            });
        }
    }
    return languages;
}

void GlobalSettingsController::refreshLanguageList()
{
    const QVariantList languages = collectLanguages();
    if (m_languages == languages)
        return;
    m_languages = languages;
    emit optionsChanged();
}

void GlobalSettingsController::refreshOptions()
{
    m_languages = collectLanguages();

    // Opening settings is the earliest point where the full language list is
    // needed.  Fetching the index lazily avoids a network request (and its
    // buffers) on every launch.
    if (auto* translations = APPLICATION->translations())
        translations->downloadIndex();

    QVariantList appThemes;
    QVariantList iconThemes;
    if (auto* themes = APPLICATION->themeManager()) {
        themes->refresh();
        for (ITheme* theme : themes->getValidApplicationThemes()) {
            if (!theme)
                continue;
            appThemes.append(QVariantMap{
                {QStringLiteral("id"), theme->id()},
                {QStringLiteral("name"), theme->name()},
                {QStringLiteral("tooltip"), theme->tooltip()},
            });
        }
        for (IconTheme* theme : themes->getValidIconThemes()) {
            if (!theme)
                continue;
            iconThemes.append(QVariantMap{
                {QStringLiteral("id"), theme->id()},
                {QStringLiteral("name"), theme->name()},
            });
        }
    }
    m_applicationThemes = appThemes;
    m_iconThemes = iconThemes;

    if (m_fontFamilies.isEmpty()) {
        const QStringList families = QFontDatabase::families();
        QVariantList fonts;
        fonts.reserve(families.size());
        for (const QString& family : families)
            fonts.append(family);
        m_fontFamilies = fonts;
    }

    emit optionsChanged();
}

void GlobalSettingsController::refreshJava()
{
    auto* javas = APPLICATION->javalist();
    if (!javas)
        return;

    m_javaDetecting = true;
    emit javaChanged();

    Task::Ptr task = javas->getLoadTask(true);
    if (task) {
        connect(task.get(), &Task::finished, this, [this] {
            if (!m_javaDetecting)
                return;
            m_javaDetecting = false;
            refreshJavaSnapshot();
        });
        if (task->isFinished()) {
            m_javaDetecting = false;
            refreshJavaSnapshot();
        }
    } else {
        m_javaDetecting = false;
        refreshJavaSnapshot();
    }
}

void GlobalSettingsController::refreshJavaSnapshot()
{
    QVariantList installations;
    if (auto* javas = APPLICATION->javalist()) {
        const int count = javas->count();
        installations.reserve(count);
        for (int i = 0; i < count; ++i) {
            const auto version = javas->at(i);
            const auto java = std::dynamic_pointer_cast<JavaInstall>(version);
            if (!java)
                continue;
            QString label = java->id.toString();
            if (!java->arch.isEmpty())
                label += QStringLiteral(" (%1)").arg(java->arch);
            installations.append(QVariantMap{
                {QStringLiteral("path"), java->path},
                {QStringLiteral("version"), java->id.toString()},
                {QStringLiteral("arch"), java->arch},
                {QStringLiteral("label"), label},
                {QStringLiteral("managed"), !managedJavaFolder(java->path).isEmpty()},
            });
        }
    }
    m_javaInstallations = installations;
    emit javaChanged();
}

void GlobalSettingsController::useJava(const QString& path)
{
    setValue(QStringLiteral("JavaPath"), path.trimmed());
}

void GlobalSettingsController::installJava()
{
    if (!BuildConfig.JAVA_DOWNLOADER_ENABLED)
        return;
    if (QmlJavaInstallDialog::install(m_parentWidget.data(), nullptr, QString()))
        refreshJava();
}

void GlobalSettingsController::removeJava(const QString& path)
{
    const QString folder = managedJavaFolder(path);
    if (folder.isEmpty() || m_javaDetecting)
        return;
    if (!QmlPromptDialog::confirm(m_parentWidget, tr("Remove Java installation"),
                                  tr("Permanently delete this folder and its contents?\n%1").arg(folder),
                                  tr("Delete"), tr("Cancel"), true))
        return;
    if (managedJavaFolder(path) != folder)
        return;
    const bool selected = managedJavaFolder(value("JavaPath").toString()) == folder;
    if (!FS::deletePath(folder))
        QmlPromptDialog::information(m_parentWidget, tr("Cannot remove Java"), tr("Could not delete %1.").arg(folder));
    else if (selected)
        useJava({});
    refreshJava();
}

bool GlobalSettingsController::confirmInstanceDirPath(const QString& rawDir, const QString& cookedDir)
{
    if (FS::checkProblemticPathJava(QDir(cookedDir))) {
        return QmlPromptDialog::confirm(
            m_parentWidget.data(), tr("Invalid instance folder"),
            tr("You're trying to specify an instance folder which's path contains at least one '!'. "
               "Java is known to cause problems if that is the case, your instances (probably) won't start!\n\n"
               "Do you really want to use this path?"),
            tr("Use this path"), tr("Cancel"));
    }
    if (DesktopServices::isFlatpak() && rawDir.startsWith(QStringLiteral("/run/user"))) {
        return QmlPromptDialog::confirm(
            m_parentWidget.data(), tr("Temporary folder"),
            tr("You're trying to specify an instance folder which was granted temporarily via Flatpak.\n"
               "This is known to cause problems. After a restart the launcher might break, because it will "
               "no longer have access to that directory.\n\n"
               "Granting %1 access to it via Flatseal is recommended.\n\n"
               "Do you want to proceed anyway?")
                .arg(BuildConfig.LAUNCHER_DISPLAYNAME),
            tr("Proceed anyway"), tr("Cancel"));
    }
    return true;
}

QString GlobalSettingsController::browseDirectory(const QString& key, const QString& title)
{
    const QString start = resolveDirectoryStart(m_settings.value(key).toString());
    const QString rawDir = QFileDialog::getExistingDirectory(m_parentWidget.data(), title, start);
    if (rawDir.isEmpty())
        return QString();

    const QString cookedDir = FS::NormalizePath(rawDir);
    if (!QDir(cookedDir).exists())
        return QString();
    if (!confirmInstanceDirPath(rawDir, cookedDir))
        return QString();

    if (key == QStringLiteral("JProfilerPath")) {
        QString error;
        const auto it = APPLICATION->profilers().find(QStringLiteral("jprofiler"));
        if (it == APPLICATION->profilers().end() || !it.value()->check(cookedDir, &error)) {
            emit errorOccurred(tr("Error while checking JProfiler install"),
                               tr("Error while checking JProfiler install:\n%1").arg(error));
            return QString();
        }
    }

    setValue(key, cookedDir);
    return cookedDir;
}

QString GlobalSettingsController::browseFile(const QString& key, const QString& title, const QString& filter)
{
    if (key == QStringLiteral("JProfilerPath"))
        return browseDirectory(key, title);

    QString fileFilter = filter;
    if (fileFilter.isEmpty())
        fileFilter = tr("All Files (*)");

    const QString rawPath =
        QFileDialog::getOpenFileName(m_parentWidget.data(), title, resolveFileStart(m_settings.value(key).toString()),
                                     fileFilter);
    if (rawPath.isEmpty())
        return QString();

    const QString cookedPath = FS::NormalizePath(rawPath);
    const QFileInfo info(cookedPath);
    if (!info.exists() || !info.isExecutable()) {
        emit errorOccurred(tr("Invalid file"), tr("The selected file does not exist or is not executable."));
        return QString();
    }

    if (key == QStringLiteral("JVisualVMPath")) {
        QString error;
        const auto it = APPLICATION->profilers().find(QStringLiteral("jvisualvm"));
        if (it == APPLICATION->profilers().end() || !it.value()->check(cookedPath, &error)) {
            emit errorOccurred(tr("Error while checking VisualVM install"),
                               tr("Error while checking VisualVM install:\n%1").arg(error));
            return QString();
        }
    }

    setValue(key, cookedPath);
    return cookedPath;
}

void GlobalSettingsController::checkProfiler(const QString& which)
{
    const bool isJProfiler = which == QStringLiteral("jprofiler");
    const QString label = isJProfiler ? QStringLiteral("JProfiler") : QStringLiteral("VisualVM");
    const QString key = isJProfiler ? QStringLiteral("JProfilerPath") : QStringLiteral("JVisualVMPath");
    const auto it = APPLICATION->profilers().find(which);
    if (it == APPLICATION->profilers().end()) {
        emit errorOccurred(tr("Profiler unavailable"), tr("%1 integration is not available in this build.").arg(label));
        return;
    }

    QString error;
    if (!it.value()->check(m_settings.value(key).toString(), &error)) {
        emit errorOccurred(tr("Error while checking %1 install").arg(label),
                           tr("Error while checking %1 install:\n%2").arg(label, error));
        return;
    }
    emit infoOccurred(tr("OK"), tr("%1 setup seems to be OK").arg(label));
}

QString GlobalSettingsController::selectFile(const QString& title, const QString& current,
                                             const QString& filter, bool requireExecutable)
{
    const QString rawPath =
        QFileDialog::getOpenFileName(m_parentWidget.data(), title, resolveFileStart(current),
                                     filter.isEmpty() ? tr("All Files (*)") : filter);
    if (rawPath.isEmpty())
        return QString();
    const QString cookedPath = FS::NormalizePath(rawPath);
    const QFileInfo info(cookedPath);
    if (!info.exists() || (requireExecutable && !info.isExecutable())) {
        emit errorOccurred(tr("Invalid file"), tr("The selected file does not exist or is not usable."));
        return QString();
    }
    return cookedPath;
}

QString GlobalSettingsController::selectExecutable(const QString& title, const QString& current)
{
    return selectFile(title, current, tr("Executable files (*)"), true);
}

void GlobalSettingsController::addAdditionalInstanceDir()
{
    const QString rawDir = QFileDialog::getExistingDirectory(m_parentWidget.data(), tr("Additional Instance Folder"),
                                                             QDir::homePath());
    if (rawDir.isEmpty() || !QDir(rawDir).exists())
        return;

    const QString cookedDir = FS::NormalizePath(rawDir);
    QStringList dirs = stringsFromVariant(m_settings.value(QStringLiteral("AdditionalInstanceDirs")));
    if (cookedDir == FS::NormalizePath(m_settings.value(QStringLiteral("InstanceDir")).toString())) {
        emit errorOccurred(tr("Duplicate directory"), tr("This is already your primary instance directory."));
        return;
    }
    if (dirs.contains(cookedDir)) {
        emit errorOccurred(tr("Duplicate directory"), tr("This directory has already been added."));
        return;
    }
    if (!confirmInstanceDirPath(rawDir, cookedDir))
        return;

    dirs.append(cookedDir);
    setValue(QStringLiteral("AdditionalInstanceDirs"), QVariant(dirs));
}

void GlobalSettingsController::browseAdditionalInstanceDir(int index)
{
    QStringList dirs = stringsFromVariant(m_settings.value(QStringLiteral("AdditionalInstanceDirs")));
    if (index < 0 || index >= dirs.size())
        return;

    const QString rawDir = QFileDialog::getExistingDirectory(m_parentWidget.data(), tr("Additional Instance Folder"),
                                                             resolveDirectoryStart(dirs.at(index)));
    if (rawDir.isEmpty() || !QDir(rawDir).exists())
        return;

    const QString cookedDir = FS::NormalizePath(rawDir);
    if (cookedDir == FS::NormalizePath(m_settings.value(QStringLiteral("InstanceDir")).toString()) ||
        dirs.contains(cookedDir)) {
        emit errorOccurred(tr("Duplicate directory"), tr("This directory has already been added."));
        return;
    }
    if (!confirmInstanceDirPath(rawDir, cookedDir))
        return;

    dirs[index] = cookedDir;
    setValue(QStringLiteral("AdditionalInstanceDirs"), QVariant(dirs));
}

void GlobalSettingsController::removeAdditionalInstanceDir(int index)
{
    QStringList dirs = stringsFromVariant(m_settings.value(QStringLiteral("AdditionalInstanceDirs")));
    if (index < 0 || index >= dirs.size())
        return;
    dirs.removeAt(index);
    setValue(QStringLiteral("AdditionalInstanceDirs"), QVariant(dirs));
}

void GlobalSettingsController::saveSettings()
{
    auto* settings = APPLICATION->settings();

    const QString oldLanguage = settings->get(QStringLiteral("Language")).toString();
    const bool oldUseSystemLocale = settings->get(QStringLiteral("UseSystemLocale")).toBool();
    const QString oldIconTheme = settings->get(QStringLiteral("IconTheme")).toString();
    const QString oldApplicationTheme = settings->get(QStringLiteral("ApplicationTheme")).toString();

    QVariantMap values = m_settings;

    // Validate and normalise the custom API URLs the same way the legacy page did.
    const QStringList urlKeys = {QStringLiteral("MetaURLOverride"), QStringLiteral("ResourceURLOverride"),
                                 QStringLiteral("LegacyFMLLibsURLOverride")};
    for (const QString& key : urlKeys) {
        QUrl url(values.value(key).toString());
        if (!url.isEmpty()) {
            if (!url.path().endsWith(QLatin1Char('/'))) {
                QString path = url.path();
                path.append(QLatin1Char('/'));
                url.setPath(path);
            }
            const bool isLocalhost = url.host() == QStringLiteral("localhost") ||
                                     url.host() == QStringLiteral("127.0.0.1") || url.host() == QStringLiteral("::1");
            if (url.scheme() == QStringLiteral("http") && !isLocalhost)
                url.setScheme(QStringLiteral("https"));
            values.insert(key, url.toString());
        } else {
            values.insert(key, QString());
        }
    }

    int minMem = values.value(QStringLiteral("MinMemAlloc")).toInt();
    int maxMem = values.value(QStringLiteral("MaxMemAlloc")).toInt();
    if (minMem > maxMem) {
        std::swap(minMem, maxMem);
        values.insert(QStringLiteral("MinMemAlloc"), minMem);
        values.insert(QStringLiteral("MaxMemAlloc"), maxMem);
    }

    QString jsonEditor = values.value(QStringLiteral("JsonEditor")).toString();
    if (!jsonEditor.isEmpty() && (!QFileInfo::exists(jsonEditor) || !QFileInfo(jsonEditor).isExecutable())) {
        const QString found = QStandardPaths::findExecutable(jsonEditor);
        if (!found.isEmpty())
            values.insert(QStringLiteral("JsonEditor"), FS::NormalizePath(found));
    }

    {
        SettingsObject::Lock lock(settings);
        for (auto it = values.begin(); it != values.end(); ++it) {
            const QString key = it.key();
            if (key == QStringLiteral("AutoUpdateCheck") || key == QStringLiteral("UpdateIntervalHours"))
                continue;
            if (key == QStringLiteral("ModUpdateReleaseTypesMode")) {
                writeSetting(QStringLiteral("ModUpdateReleaseTypes"), releaseTypesFromMode(it.value().toInt()));
                continue;
            }

            QVariant value = it.value();
            if (key == QStringLiteral("Env") || key == QStringLiteral("WorldTools")) {
                const QVariantList clean = filterEntries(value.toList(), key == QStringLiteral("WorldTools"));
                it.value() = clean;
                value = QVariant(entriesToJson(clean));
            } else if (key == QStringLiteral("AdditionalInstanceDirs")) {
                value = QVariant(stringsFromVariant(value));
                it.value() = value;
            }
            writeSetting(key, value);
        }
    }

    m_settings = values;
    m_original = values;

    // Apply side effects outside the settings lock.
    if (auto* updater = APPLICATION->updater()) {
        updater->setAutomaticallyChecksForUpdates(values.value(QStringLiteral("AutoUpdateCheck")).toBool());
        updater->setUpdateCheckInterval(qMax(1, values.value(QStringLiteral("UpdateIntervalHours")).toInt()) * 3600.0);
    }

    APPLICATION->updateProxySettings(values.value(QStringLiteral("ProxyType")).toString(),
                                     values.value(QStringLiteral("ProxyAddr")).toString(),
                                     values.value(QStringLiteral("ProxyPort")).toInt(),
                                     values.value(QStringLiteral("ProxyUser")).toString(),
                                     values.value(QStringLiteral("ProxyPass")).toString());

    if (auto* presence = APPLICATION->discordPresence())
        presence->updateSettings();

    if (auto* themes = APPLICATION->themeManager()) {
        const bool iconChanged = oldIconTheme != values.value(QStringLiteral("IconTheme")).toString();
        const bool appChanged = oldApplicationTheme != values.value(QStringLiteral("ApplicationTheme")).toString();
        if (iconChanged || appChanged) {
            themes->refresh();
            themes->applyCurrentlySelectedTheme();
        }
    }

    if (auto* translations = APPLICATION->translations()) {
        const bool useSystemLocale = values.value(QStringLiteral("UseSystemLocale")).toBool();
        const QString language = values.value(QStringLiteral("Language")).toString();
        if (oldUseSystemLocale != useSystemLocale)
            translations->setUseSystemLocale(useSystemLocale);
        if (oldLanguage != language && !language.isEmpty()) {
            translations->selectLanguage(language);
            translations->updateLanguage(language);
        }
    }

    emit settingsChanged();
    emit dirtyChanged();
    emit saved();
    emit applied();
}
