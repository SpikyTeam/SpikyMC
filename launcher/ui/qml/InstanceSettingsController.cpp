// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for the per-instance settings page.
 */

#include "InstanceSettingsController.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QUrl>
#include <utility>

#include "Application.h"
#include "BuildConfig.h"
#include "FileSystem.h"
#include "HardwareInfo.h"
#include "JavaCommon.h"
#include "Json.h"
#include "java/JavaInstall.h"
#include "java/JavaInstallList.h"
#include "java/JavaUtils.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "minecraft/WorldList.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "modplatform/ModIndex.h"
#include "net/Mode.h"
#include "settings/Setting.h"
#include "settings/SettingsObject.h"
#include "ui/qml/QmlJavaInstallDialog.h"
#include "ui/qml/QmlJavaSelectDialog.h"
#include "ui/qml/QmlPromptDialog.h"

namespace {
QString envTextFromJson(const QString& json)
{
    const auto map = Json::toMap(json);
    QStringList lines;
    for (auto it = map.constBegin(); it != map.constEnd(); ++it)
        lines.append(it.key() + QLatin1Char('=') + it.value().toString());
    lines.sort(Qt::CaseInsensitive);
    return lines.join(QLatin1Char('\n'));
}

QString envJsonFromText(const QString& text)
{
    QVariantMap map;
    const auto lines = text.split(QLatin1Char('\n'));
    for (const QString& rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;
        const int equals = line.indexOf(QLatin1Char('='));
        if (equals <= 0)
            continue;
        map.insert(line.left(equals).trimmed(), line.mid(equals + 1));
    }
    return Json::fromMap(map);
}
}  // namespace

InstanceSettingsController::InstanceSettingsController(MinecraftInstance* instance, QWidget* window, QObject* parent)
    : QObject(parent), m_instance(instance), m_window(window)
{
    m_quickPlaySupported = m_instance && m_instance->traits().contains(QStringLiteral("feature:is_quick_play_singleplayer"));
    resolvePackInfo();
    loadAccounts();
    loadWorlds();
    load();
}

QString InstanceSettingsController::instanceName() const
{
    return m_instance ? m_instance->name() : QString();
}

QString InstanceSettingsController::detectedGlfwPath() const
{
    return APPLICATION->m_detectedGLFWPath;
}

QString InstanceSettingsController::detectedOpenALPath() const
{
    return APPLICATION->m_detectedOpenALPath;
}

QString InstanceSettingsController::detectedSdlPath() const
{
    return APPLICATION->m_detectedSDLPath;
}

bool InstanceSettingsController::gameModeSupported() const
{
    return APPLICATION->capabilities() & Application::SupportsGameMode;
}

bool InstanceSettingsController::mangoHudSupported() const
{
    return APPLICATION->capabilities() & Application::SupportsMangoHud;
}

bool InstanceSettingsController::javaDownloaderEnabled() const
{
    return BuildConfig.JAVA_DOWNLOADER_ENABLED;
}

int InstanceSettingsController::totalMemoryMiB() const
{
    return static_cast<int>(HardwareInfo::totalRamMiB());
}

void InstanceSettingsController::resolvePackInfo()
{
    if (!m_instance)
        return;

    m_loader = QStringLiteral("Vanilla");
    m_minecraftVersion = QStringLiteral("unknown");
    if (auto* profile = m_instance->getPackProfile()) {
        // The profile is loaded lazily; read it from disk before reporting the
        // installed Minecraft version and loader.
        if (!profile->isLoaded()) {
            if (auto result = profile->reload(Net::Mode::Offline); !result)
                qWarning() << "Failed to load pack profile for" << m_instance->name() << ":" << result.error();
        }
        m_minecraftVersion = profile->getComponentVersion(QStringLiteral("net.minecraft"));
        if (m_minecraftVersion.isEmpty())
            m_minecraftVersion = QStringLiteral("unknown");
        if (m_instance->isHorizon())
            m_loader = QStringLiteral("Horizon");
        else if (!profile->getComponentVersion(QStringLiteral("org.quiltmc.quilt-loader")).isEmpty())
            m_loader = QStringLiteral("Quilt");
        else if (!profile->getComponentVersion(QStringLiteral("net.fabricmc.fabric-loader")).isEmpty())
            m_loader = QStringLiteral("Fabric");
        else if (!profile->getComponentVersion(QStringLiteral("net.neoforged")).isEmpty())
            m_loader = QStringLiteral("NeoForge");
        else if (!profile->getComponentVersion(QStringLiteral("net.minecraftforge")).isEmpty())
            m_loader = QStringLiteral("Forge");
    }
}

void InstanceSettingsController::refreshPackInfo()
{
    resolvePackInfo();
    emit packInfoChanged();
}

void InstanceSettingsController::loadAccounts()
{
    m_accounts.clear();
    auto* accounts = APPLICATION->accounts();
    if (!accounts)
        return;

    for (int i = 0; i < accounts->count(); i++) {
        const auto account = accounts->at(i);
        if (!account)
            continue;
        QVariantMap entry;
        entry.insert(QStringLiteral("id"), account->profileId());
        entry.insert(QStringLiteral("name"), account->profileName());
        entry.insert(QStringLiteral("typeLabel"), account->typeString());
        entry.insert(QStringLiteral("hasFace"), account->hasFace());
        m_accounts.append(entry);
    }
    emit accountsChanged();
}

void InstanceSettingsController::loadWorlds()
{
    m_worlds.clear();
    if (m_instance && m_quickPlaySupported) {
        auto* worlds = m_instance->worldList();
        worlds->update();
        for (const auto& world : worlds->allWorlds()) {
            QVariantMap entry;
            entry.insert(QStringLiteral("name"), world.name());
            entry.insert(QStringLiteral("folderName"), world.folderName());
            m_worlds.append(entry);
        }
    }
    emit worldsChanged();
}

void InstanceSettingsController::load()
{
    if (!m_instance || !m_instance->settings())
        return;

    auto* s = m_instance->settings();
    const auto readBool = [s](const QString& key) { return s->get(key).toBool(); };
    const auto readInt = [s](const QString& key, int fallback) {
        const auto value = s->get(key);
        return value.isValid() ? value.toInt() : fallback;
    };

    m_settings.clear();
    m_settings.insert(QStringLiteral("OverrideElySettings"), readBool(QStringLiteral("OverrideElySettings")));
    m_settings.insert(QStringLiteral("ElyPatchPreference"), readInt(QStringLiteral("ElyPatchPreference"), 0));

    m_settings.insert(QStringLiteral("OverrideWindow"),
                      readBool(QStringLiteral("OverrideWindow")) || readBool(QStringLiteral("OverrideMiscellaneous")));
    m_settings.insert(QStringLiteral("LaunchMaximized"), readBool(QStringLiteral("LaunchMaximized")));
    m_settings.insert(QStringLiteral("MinecraftWinWidth"), readInt(QStringLiteral("MinecraftWinWidth"), 854));
    m_settings.insert(QStringLiteral("MinecraftWinHeight"), readInt(QStringLiteral("MinecraftWinHeight"), 480));
    m_settings.insert(QStringLiteral("CloseAfterLaunch"), readBool(QStringLiteral("CloseAfterLaunch")));
    m_settings.insert(QStringLiteral("QuitAfterGameStop"), readBool(QStringLiteral("QuitAfterGameStop")));

    m_settings.insert(QStringLiteral("OverrideConsole"), readBool(QStringLiteral("OverrideConsole")));
    m_settings.insert(QStringLiteral("ShowConsole"), readBool(QStringLiteral("ShowConsole")));
    m_settings.insert(QStringLiteral("AutoCloseConsole"), readBool(QStringLiteral("AutoCloseConsole")));
    m_settings.insert(QStringLiteral("ShowConsoleOnError"), readBool(QStringLiteral("ShowConsoleOnError")));

    m_settings.insert(QStringLiteral("OverrideGameTime"), readBool(QStringLiteral("OverrideGameTime")));
    m_settings.insert(QStringLiteral("ShowGameTime"), readBool(QStringLiteral("ShowGameTime")));
    m_settings.insert(QStringLiteral("RecordGameTime"), readBool(QStringLiteral("RecordGameTime")));
    m_settings.insert(QStringLiteral("CountGameTime"), readBool(QStringLiteral("CountGameTime")));

    m_settings.insert(QStringLiteral("GlobalDataPacksEnabled"), readBool(QStringLiteral("GlobalDataPacksEnabled")));
    m_settings.insert(QStringLiteral("GlobalDataPacksPath"), s->get(QStringLiteral("GlobalDataPacksPath")).toString().trimmed());

    const bool overrideLoaders = readBool(QStringLiteral("OverrideModDownloadLoaders"));
    m_settings.insert(QStringLiteral("OverrideModDownloadLoaders"), overrideLoaders);
    QStringList loaders = Json::toStringList(s->get(QStringLiteral("ModDownloadLoaders")).toString());
    if (!overrideLoaders && m_instance) {
        if (auto* profile = m_instance->getPackProfile()) {
            const auto supported = profile->getSupportedModLoaders().value_or(ModPlatform::ModLoaderTypes(0));
            loaders.clear();
            for (auto type : ModPlatform::modLoaderTypesToList(supported)) {
                const QString name = ModPlatform::getModLoaderAsString(type);
                if (!name.isEmpty())
                    loaders.append(name);
            }
        }
    }
    m_settings.insert(QStringLiteral("ModDownloadLoaders"), loaders);
    m_settings.insert(QStringLiteral("UseLatestMinecraftVersion"), readBool(QStringLiteral("UseLatestMinecraftVersion")));
    m_settings.insert(QStringLiteral("UseLatestMinecraftVersionType"),
                      s->get(QStringLiteral("UseLatestMinecraftVersionType")).toString() == QStringLiteral("any")
                          ? QStringLiteral("any")
                          : QStringLiteral("release"));

    m_settings.insert(QStringLiteral("JoinServerOnLaunch"), readBool(QStringLiteral("JoinServerOnLaunch")));
    const QString joinAddress = s->get(QStringLiteral("JoinServerOnLaunchAddress")).toString();
    const QString joinWorld = s->get(QStringLiteral("JoinWorldOnLaunch")).toString();
    m_settings.insert(QStringLiteral("JoinServerOnLaunchAddress"), joinAddress);
    m_settings.insert(QStringLiteral("JoinWorldOnLaunch"), joinWorld);
    m_settings.insert(QStringLiteral("JoinMode"), (!joinAddress.isEmpty() || joinWorld.isEmpty() || !m_quickPlaySupported)
                                                      ? QStringLiteral("server")
                                                      : QStringLiteral("world"));

    m_settings.insert(QStringLiteral("UseAccountForInstance"), readBool(QStringLiteral("UseAccountForInstance")));
    const QString accountId = s->get(QStringLiteral("InstanceAccountId")).toString();
    m_accountIndex = -1;
    if (auto* accounts = APPLICATION->accounts()) {
        for (int i = 0; i < accounts->count(); i++) {
            const auto account = accounts->at(i);
            if (account && account->profileId() == accountId) {
                m_accountIndex = i;
                break;
            }
        }
    }
    m_settings.insert(QStringLiteral("InstanceAccountId"), accountId);
    emit accountIndexChanged();

    // Java
    m_settings.insert(QStringLiteral("OverrideJavaLocation"), readBool(QStringLiteral("OverrideJavaLocation")));
    m_settings.insert(QStringLiteral("JavaPath"), s->get(QStringLiteral("JavaPath")).toString());
    m_settings.insert(QStringLiteral("IgnoreJavaCompatibility"), readBool(QStringLiteral("IgnoreJavaCompatibility")));
    m_settings.insert(QStringLiteral("OverrideMemory"), readBool(QStringLiteral("OverrideMemory")));
    m_settings.insert(QStringLiteral("MinMemAlloc"), readInt(QStringLiteral("MinMemAlloc"), 512));
    m_settings.insert(QStringLiteral("MaxMemAlloc"), readInt(QStringLiteral("MaxMemAlloc"), 4096));
    m_settings.insert(QStringLiteral("PermGen"), readInt(QStringLiteral("PermGen"), 64));
    m_settings.insert(QStringLiteral("LowMemWarning"), readBool(QStringLiteral("LowMemWarning")));
    m_settings.insert(QStringLiteral("OverrideJavaArgs"), readBool(QStringLiteral("OverrideJavaArgs")));
    m_settings.insert(QStringLiteral("JvmArgs"), s->get(QStringLiteral("JvmArgs")).toString());

    // Custom commands
    m_settings.insert(QStringLiteral("OverrideCommands"), readBool(QStringLiteral("OverrideCommands")));
    m_settings.insert(QStringLiteral("PreLoadCommand"), s->get(QStringLiteral("PreLoadCommand")).toString());
    m_settings.insert(QStringLiteral("PreLaunchCommand"), s->get(QStringLiteral("PreLaunchCommand")).toString());
    m_settings.insert(QStringLiteral("WrapperCommand"), s->get(QStringLiteral("WrapperCommand")).toString());
    m_settings.insert(QStringLiteral("PostExitCommand"), s->get(QStringLiteral("PostExitCommand")).toString());

    // Environment variables
    m_settings.insert(QStringLiteral("OverrideEnv"), readBool(QStringLiteral("OverrideEnv")));
    m_settings.insert(QStringLiteral("EnvText"), envTextFromJson(s->get(QStringLiteral("Env")).toString()));

    // Native workarounds
    m_settings.insert(QStringLiteral("OverrideNativeWorkarounds"), readBool(QStringLiteral("OverrideNativeWorkarounds")));
    m_settings.insert(QStringLiteral("UseNativeGLFW"), readBool(QStringLiteral("UseNativeGLFW")));
    m_settings.insert(QStringLiteral("CustomGLFWPath"), s->get(QStringLiteral("CustomGLFWPath")).toString().trimmed());
    m_settings.insert(QStringLiteral("UseNativeOpenAL"), readBool(QStringLiteral("UseNativeOpenAL")));
    m_settings.insert(QStringLiteral("CustomOpenALPath"), s->get(QStringLiteral("CustomOpenALPath")).toString().trimmed());
    m_settings.insert(QStringLiteral("UseNativeSDL"), readBool(QStringLiteral("UseNativeSDL")));
    m_settings.insert(QStringLiteral("CustomSDLPath"), s->get(QStringLiteral("CustomSDLPath")).toString().trimmed());

    // Performance
    m_settings.insert(QStringLiteral("OverridePerformance"), readBool(QStringLiteral("OverridePerformance")));
    m_settings.insert(QStringLiteral("EnableFeralGamemode"), readBool(QStringLiteral("EnableFeralGamemode")));
    m_settings.insert(QStringLiteral("EnableMangoHud"), readBool(QStringLiteral("EnableMangoHud")));
    m_settings.insert(QStringLiteral("UseDiscreteGpu"), readBool(QStringLiteral("UseDiscreteGpu")));
    m_settings.insert(QStringLiteral("UseZink"), readBool(QStringLiteral("UseZink")));

    // Legacy tweaks
    m_settings.insert(QStringLiteral("OverrideLegacySettings"), readBool(QStringLiteral("OverrideLegacySettings")));
    m_settings.insert(QStringLiteral("OnlineFixes"), readBool(QStringLiteral("OnlineFixes")));

    setDirty(false);
    emit settingsChanged();
}

void InstanceSettingsController::reload()
{
    load();
    loadAccounts();
    loadWorlds();
    resolvePackInfo();
}

void InstanceSettingsController::setDirty(bool dirty)
{
    if (m_dirty == dirty)
        return;
    m_dirty = dirty;
    emit dirtyChanged();
}

void InstanceSettingsController::setSetting(const QString& key, const QVariant& value)
{
    if (m_settings.value(key) == value)
        return;
    m_settings.insert(key, value);
    setDirty(true);
}

void InstanceSettingsController::setValue(const QString& key, const QVariant& value)
{
    setSetting(key, value);
    emit settingsChanged();
}

void InstanceSettingsController::selectAccount(int index)
{
    if (index < 0 || index >= m_accounts.size())
        return;
    const auto account = m_accounts.at(index).toMap();
    m_accountIndex = index;
    m_settings.insert(QStringLiteral("InstanceAccountId"), account.value(QStringLiteral("id")).toString());
    emit accountIndexChanged();
    setDirty(true);
    emit settingsChanged();
}

void InstanceSettingsController::apply()
{
    if (!m_instance || !m_instance->settings())
        return;

    auto* settings = m_instance->settings();
    const auto boolValue = [this](const QString& key) { return m_settings.value(key).toBool(); };
    const auto intValue = [this](const QString& key, int fallback = 0) {
        const auto value = m_settings.value(key);
        return value.isValid() ? value.toInt() : fallback;
    };
    const auto stringValue = [this](const QString& key) { return m_settings.value(key).toString(); };

    SettingsObject::Lock lock(settings);

    // Ely.by patch
    const bool ely = boolValue(QStringLiteral("OverrideElySettings"));
    settings->set(QStringLiteral("OverrideElySettings"), ely);
    if (ely)
        settings->set(QStringLiteral("ElyPatchPreference"), intValue(QStringLiteral("ElyPatchPreference")));
    else
        settings->reset(QStringLiteral("ElyPatchPreference"));

    // Console
    const bool console = boolValue(QStringLiteral("OverrideConsole"));
    settings->set(QStringLiteral("OverrideConsole"), console);
    if (console) {
        settings->set(QStringLiteral("ShowConsole"), boolValue(QStringLiteral("ShowConsole")));
        settings->set(QStringLiteral("AutoCloseConsole"), boolValue(QStringLiteral("AutoCloseConsole")));
        settings->set(QStringLiteral("ShowConsoleOnError"), boolValue(QStringLiteral("ShowConsoleOnError")));
    } else {
        settings->reset(QStringLiteral("ShowConsole"));
        settings->reset(QStringLiteral("AutoCloseConsole"));
        settings->reset(QStringLiteral("ShowConsoleOnError"));
    }

    // Game window
    const bool window = boolValue(QStringLiteral("OverrideWindow"));
    settings->set(QStringLiteral("OverrideWindow"), window);
    settings->set(QStringLiteral("OverrideMiscellaneous"), window);
    if (window) {
        settings->set(QStringLiteral("LaunchMaximized"), boolValue(QStringLiteral("LaunchMaximized")));
        settings->set(QStringLiteral("MinecraftWinWidth"), qMax(1, intValue(QStringLiteral("MinecraftWinWidth"), 854)));
        settings->set(QStringLiteral("MinecraftWinHeight"), qMax(1, intValue(QStringLiteral("MinecraftWinHeight"), 480)));
        settings->set(QStringLiteral("CloseAfterLaunch"), boolValue(QStringLiteral("CloseAfterLaunch")));
        settings->set(QStringLiteral("QuitAfterGameStop"), boolValue(QStringLiteral("QuitAfterGameStop")));
    } else {
        settings->reset(QStringLiteral("LaunchMaximized"));
        settings->reset(QStringLiteral("MinecraftWinWidth"));
        settings->reset(QStringLiteral("MinecraftWinHeight"));
        settings->reset(QStringLiteral("CloseAfterLaunch"));
        settings->reset(QStringLiteral("QuitAfterGameStop"));
    }

    // Custom commands
    const bool commands = boolValue(QStringLiteral("OverrideCommands"));
    settings->set(QStringLiteral("OverrideCommands"), commands);
    if (commands) {
        settings->set(QStringLiteral("PreLoadCommand"), stringValue(QStringLiteral("PreLoadCommand")));
        settings->set(QStringLiteral("PreLaunchCommand"), stringValue(QStringLiteral("PreLaunchCommand")));
        settings->set(QStringLiteral("WrapperCommand"), stringValue(QStringLiteral("WrapperCommand")));
        settings->set(QStringLiteral("PostExitCommand"), stringValue(QStringLiteral("PostExitCommand")));
    } else {
        settings->reset(QStringLiteral("PreLoadCommand"));
        settings->reset(QStringLiteral("PreLaunchCommand"));
        settings->reset(QStringLiteral("WrapperCommand"));
        settings->reset(QStringLiteral("PostExitCommand"));
    }

    // Environment variables
    const bool env = boolValue(QStringLiteral("OverrideEnv"));
    settings->set(QStringLiteral("OverrideEnv"), env);
    if (env)
        settings->set(QStringLiteral("Env"), envJsonFromText(stringValue(QStringLiteral("EnvText"))));
    else
        settings->reset(QStringLiteral("Env"));

    // Native workarounds
    const bool workarounds = boolValue(QStringLiteral("OverrideNativeWorkarounds"));
    settings->set(QStringLiteral("OverrideNativeWorkarounds"), workarounds);
    if (workarounds) {
        settings->set(QStringLiteral("UseNativeGLFW"), boolValue(QStringLiteral("UseNativeGLFW")));
        settings->set(QStringLiteral("CustomGLFWPath"), stringValue(QStringLiteral("CustomGLFWPath")).trimmed());
        settings->set(QStringLiteral("UseNativeOpenAL"), boolValue(QStringLiteral("UseNativeOpenAL")));
        settings->set(QStringLiteral("CustomOpenALPath"), stringValue(QStringLiteral("CustomOpenALPath")).trimmed());
        settings->set(QStringLiteral("UseNativeSDL"), boolValue(QStringLiteral("UseNativeSDL")));
        settings->set(QStringLiteral("CustomSDLPath"), stringValue(QStringLiteral("CustomSDLPath")).trimmed());
    } else {
        settings->reset(QStringLiteral("UseNativeGLFW"));
        settings->reset(QStringLiteral("CustomGLFWPath"));
        settings->reset(QStringLiteral("UseNativeOpenAL"));
        settings->reset(QStringLiteral("CustomOpenALPath"));
        settings->reset(QStringLiteral("UseNativeSDL"));
        settings->reset(QStringLiteral("CustomSDLPath"));
    }

    // Performance
    const bool performance = boolValue(QStringLiteral("OverridePerformance"));
    settings->set(QStringLiteral("OverridePerformance"), performance);
    if (performance) {
        settings->set(QStringLiteral("EnableFeralGamemode"), boolValue(QStringLiteral("EnableFeralGamemode")));
        settings->set(QStringLiteral("EnableMangoHud"), boolValue(QStringLiteral("EnableMangoHud")));
        settings->set(QStringLiteral("UseDiscreteGpu"), boolValue(QStringLiteral("UseDiscreteGpu")));
        settings->set(QStringLiteral("UseZink"), boolValue(QStringLiteral("UseZink")));
    } else {
        settings->reset(QStringLiteral("EnableFeralGamemode"));
        settings->reset(QStringLiteral("EnableMangoHud"));
        settings->reset(QStringLiteral("UseDiscreteGpu"));
        settings->reset(QStringLiteral("UseZink"));
    }

    // Game time
    const bool gameTime = boolValue(QStringLiteral("OverrideGameTime"));
    settings->set(QStringLiteral("OverrideGameTime"), gameTime);
    if (gameTime) {
        settings->set(QStringLiteral("ShowGameTime"), boolValue(QStringLiteral("ShowGameTime")));
        settings->set(QStringLiteral("RecordGameTime"), boolValue(QStringLiteral("RecordGameTime")));
        settings->set(QStringLiteral("CountGameTime"), boolValue(QStringLiteral("CountGameTime")));
    } else {
        settings->reset(QStringLiteral("ShowGameTime"));
        settings->reset(QStringLiteral("RecordGameTime"));
        settings->reset(QStringLiteral("CountGameTime"));
    }

    // Auto-join
    const bool joinOnLaunch = boolValue(QStringLiteral("JoinServerOnLaunch"));
    settings->set(QStringLiteral("JoinServerOnLaunch"), joinOnLaunch);
    if (joinOnLaunch) {
        const bool useWorld = stringValue(QStringLiteral("JoinMode")) == QStringLiteral("world") && m_quickPlaySupported;
        if (useWorld) {
            settings->set(QStringLiteral("JoinWorldOnLaunch"), stringValue(QStringLiteral("JoinWorldOnLaunch")));
            settings->reset(QStringLiteral("JoinServerOnLaunchAddress"));
        } else {
            settings->set(QStringLiteral("JoinServerOnLaunchAddress"), stringValue(QStringLiteral("JoinServerOnLaunchAddress")));
            settings->reset(QStringLiteral("JoinWorldOnLaunch"));
        }
    } else {
        settings->reset(QStringLiteral("JoinServerOnLaunchAddress"));
        settings->reset(QStringLiteral("JoinWorldOnLaunch"));
    }

    // Per-instance account
    const bool useAccount = boolValue(QStringLiteral("UseAccountForInstance"));
    settings->set(QStringLiteral("UseAccountForInstance"), useAccount);
    if (useAccount) {
        const QString accountId = stringValue(QStringLiteral("InstanceAccountId"));
        if (!accountId.isEmpty())
            settings->set(QStringLiteral("InstanceAccountId"), accountId);
    } else {
        settings->reset(QStringLiteral("InstanceAccountId"));
    }

    // Loader selection and latest version
    const bool overrideLoaders = boolValue(QStringLiteral("OverrideModDownloadLoaders"));
    settings->set(QStringLiteral("OverrideModDownloadLoaders"), overrideLoaders);
    if (overrideLoaders) {
        const QStringList loaders = m_settings.value(QStringLiteral("ModDownloadLoaders")).toStringList();
        settings->set(QStringLiteral("ModDownloadLoaders"), Json::fromStringList(loaders));
    } else {
        settings->reset(QStringLiteral("ModDownloadLoaders"));
    }
    settings->set(QStringLiteral("UseLatestMinecraftVersion"), boolValue(QStringLiteral("UseLatestMinecraftVersion")));
    settings->set(QStringLiteral("UseLatestMinecraftVersionType"),
                  stringValue(QStringLiteral("UseLatestMinecraftVersionType")) == QStringLiteral("any")
                      ? QStringLiteral("any")
                      : QStringLiteral("release"));

    // Legacy tweaks
    const bool legacy = boolValue(QStringLiteral("OverrideLegacySettings"));
    settings->set(QStringLiteral("OverrideLegacySettings"), legacy);
    if (legacy)
        settings->set(QStringLiteral("OnlineFixes"), boolValue(QStringLiteral("OnlineFixes")));
    else
        settings->reset(QStringLiteral("OnlineFixes"));

    // Java installation
    const bool javaLocation = boolValue(QStringLiteral("OverrideJavaLocation"));
    settings->set(QStringLiteral("OverrideJavaLocation"), javaLocation);
    if (javaLocation) {
        settings->set(QStringLiteral("JavaPath"), stringValue(QStringLiteral("JavaPath")));
        settings->set(QStringLiteral("IgnoreJavaCompatibility"), boolValue(QStringLiteral("IgnoreJavaCompatibility")));
    } else {
        settings->reset(QStringLiteral("JavaPath"));
        settings->reset(QStringLiteral("IgnoreJavaCompatibility"));
    }

    // Memory
    const bool memory = boolValue(QStringLiteral("OverrideMemory"));
    settings->set(QStringLiteral("OverrideMemory"), memory);
    if (memory) {
        int minMem = intValue(QStringLiteral("MinMemAlloc"), 512);
        int maxMem = intValue(QStringLiteral("MaxMemAlloc"), 4096);
        if (minMem >= maxMem)
            std::swap(minMem, maxMem);
        settings->set(QStringLiteral("MinMemAlloc"), minMem);
        settings->set(QStringLiteral("MaxMemAlloc"), maxMem);
        settings->set(QStringLiteral("PermGen"), intValue(QStringLiteral("PermGen"), 64));
        settings->set(QStringLiteral("LowMemWarning"), boolValue(QStringLiteral("LowMemWarning")));
    } else {
        settings->reset(QStringLiteral("MinMemAlloc"));
        settings->reset(QStringLiteral("MaxMemAlloc"));
        settings->reset(QStringLiteral("PermGen"));
        settings->reset(QStringLiteral("LowMemWarning"));
    }

    // JVM arguments
    const bool javaArgs = boolValue(QStringLiteral("OverrideJavaArgs"));
    settings->set(QStringLiteral("OverrideJavaArgs"), javaArgs);
    if (javaArgs) {
        QString args = stringValue(QStringLiteral("JvmArgs"));
        args.replace(QLatin1Char('\n'), QLatin1Char(' '));
        settings->set(QStringLiteral("JvmArgs"), args);
    } else {
        settings->reset(QStringLiteral("JvmArgs"));
    }

    // Data packs folder
    settings->set(QStringLiteral("GlobalDataPacksEnabled"), boolValue(QStringLiteral("GlobalDataPacksEnabled")));
    if (boolValue(QStringLiteral("GlobalDataPacksEnabled")))
        settings->set(QStringLiteral("GlobalDataPacksPath"), stringValue(QStringLiteral("GlobalDataPacksPath")).trimmed());
    else
        settings->reset(QStringLiteral("GlobalDataPacksPath"));

    setDirty(false);
    reload();
    emit toastRequested(tr("Instance settings saved"));
}

void InstanceSettingsController::browseJava()
{
    const QString rawPath = QFileDialog::getOpenFileName(m_window, tr("Find Java executable"));
    if (rawPath.isEmpty())
        return;
    const QString path = FS::NormalizePath(rawPath);
    const QFileInfo info(path);
    if (!info.exists() || !info.isExecutable())
        return;
    m_settings.insert(QStringLiteral("JavaPath"), path);
    setDirty(true);
    emit settingsChanged();
}

void InstanceSettingsController::detectJava()
{
    if (JavaUtils::getJavaCheckPath().isEmpty()) {
        JavaCommon::javaCheckNotFound(m_window);
        return;
    }

    const auto java = QmlJavaSelectDialog::select(m_window, tr("Select a Java version"));
    if (!java)
        return;

    m_settings.insert(QStringLiteral("JavaPath"), java->path);
    setDirty(true);
    emit settingsChanged();

    if (!java->is_64bit) {
        QmlPromptDialog::information(m_window, tr("Confirm Selection"),
                                     tr("You selected a 32-bit version of Java.\n"
                                        "This installation does not support more than 2048MiB of RAM.\n"
                                        "Please make sure that the maximum memory value is lower."));
    }
}

void InstanceSettingsController::testJava()
{
    if (m_testingJava || !m_instance)
        return;

    const auto boolValue = [this](const QString& key) { return m_settings.value(key).toBool(); };
    const auto stringValue = [this](const QString& key) { return m_settings.value(key).toString(); };
    const auto intValue = [this](const QString& key, int fallback = 0) {
        const auto value = m_settings.value(key);
        return value.isValid() ? value.toInt() : fallback;
    };

    QString jvmArgs;
    if (boolValue(QStringLiteral("OverrideJavaArgs")))
        jvmArgs = stringValue(QStringLiteral("JvmArgs")).replace(QLatin1Char('\n'), QLatin1Char(' '));
    else
        jvmArgs = APPLICATION->settings()->get(QStringLiteral("JvmArgs")).toString();

    const QString javaPath = stringValue(QStringLiteral("JavaPath"));
    int minMem = intValue(QStringLiteral("MinMemAlloc"), 512);
    int maxMem = intValue(QStringLiteral("MaxMemAlloc"), 4096);
    if (minMem >= maxMem)
        std::swap(minMem, maxMem);
    const int permGen = intValue(QStringLiteral("PermGen"), 64);

    auto* checker = new JavaCommon::TestCheck(m_window, javaPath, jvmArgs, minMem, maxMem, permGen);
    m_javaTest = checker;
    m_testingJava = true;
    emit testingJavaChanged();
    connect(checker, &JavaCommon::TestCheck::finished, this, [this, checker] {
        if (m_javaTest == checker)
            m_javaTest = nullptr;
        checker->deleteLater();
        m_testingJava = false;
        emit testingJavaChanged();
    });
    checker->run();
}

void InstanceSettingsController::installJava()
{
    if (m_instance && javaDownloaderEnabled() && QmlJavaInstallDialog::install(m_window, m_instance))
        APPLICATION->javalist()->getLoadTask(true);
}

QString InstanceSettingsController::browseDataPacksFolder()
{
    if (!m_instance)
        return QString();

    QString path = QFileDialog::getExistingDirectory(m_window, tr("Select Global Data Packs Folder"), m_instance->gameRoot());
    if (path.isEmpty())
        return QString();

    const QUrl instanceRootUrl = QUrl::fromLocalFile(m_instance->instanceRoot());
    const QUrl pathUrl = QUrl::fromLocalFile(path);
    if (instanceRootUrl.isParentOf(pathUrl))
        path = QDir(m_instance->gameRoot()).relativeFilePath(path);

    m_settings.insert(QStringLiteral("GlobalDataPacksPath"), path);
    setDirty(true);
    emit settingsChanged();
    return path;
}

QString InstanceSettingsController::selectNativeLibrary(const QString& title, const QString& current)
{
    const QString rawPath = QFileDialog::getOpenFileName(m_window, title, current,
                                                         tr("Shared libraries (*.so *.so.* *.dylib *.dll);;All Files (*)"));
    if (rawPath.isEmpty())
        return QString();
    const QString path = FS::NormalizePath(rawPath);
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile())
        return QString();
    return path;
}

void InstanceSettingsController::openGlobalSettings()
{
    APPLICATION->requestGlobalSettings(QStringLiteral("minecraft-settings"));
}
