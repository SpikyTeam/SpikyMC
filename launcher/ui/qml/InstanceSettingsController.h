// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for the per-instance settings page.
 */

#pragma once

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVariantMap>

class MinecraftInstance;
class QWidget;

class InstanceSettingsController : public QObject {
    Q_OBJECT

    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY dirtyChanged)
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY accountsChanged)
    Q_PROPERTY(int accountIndex READ accountIndex NOTIFY accountIndexChanged)
    Q_PROPERTY(QVariantList worlds READ worlds NOTIFY worldsChanged)
    Q_PROPERTY(bool quickPlaySupported READ quickPlaySupported CONSTANT)
    Q_PROPERTY(QString instanceName READ instanceName CONSTANT)
    Q_PROPERTY(QString minecraftVersion READ minecraftVersion NOTIFY packInfoChanged)
    Q_PROPERTY(QString loader READ loader NOTIFY packInfoChanged)
    Q_PROPERTY(QString detectedGlfwPath READ detectedGlfwPath CONSTANT)
    Q_PROPERTY(QString detectedOpenALPath READ detectedOpenALPath CONSTANT)
    Q_PROPERTY(QString detectedSdlPath READ detectedSdlPath CONSTANT)
    Q_PROPERTY(bool gameModeSupported READ gameModeSupported CONSTANT)
    Q_PROPERTY(bool mangoHudSupported READ mangoHudSupported CONSTANT)
    Q_PROPERTY(bool javaDownloaderEnabled READ javaDownloaderEnabled CONSTANT)
    Q_PROPERTY(int totalMemoryMiB READ totalMemoryMiB CONSTANT)
    Q_PROPERTY(bool testingJava READ testingJava NOTIFY testingJavaChanged)

   public:
    explicit InstanceSettingsController(MinecraftInstance* instance, QWidget* window, QObject* parent = nullptr);

    QVariantMap settings() const { return m_settings; }
    bool dirty() const { return m_dirty; }
    QVariantList accounts() const { return m_accounts; }
    int accountIndex() const { return m_accountIndex; }
    QVariantList worlds() const { return m_worlds; }
    bool quickPlaySupported() const { return m_quickPlaySupported; }
    QString instanceName() const;
    QString minecraftVersion() const { return m_minecraftVersion; }
    QString loader() const { return m_loader; }
    QString detectedGlfwPath() const;
    QString detectedOpenALPath() const;
    QString detectedSdlPath() const;
    bool gameModeSupported() const;
    bool mangoHudSupported() const;
    bool javaDownloaderEnabled() const;
    int totalMemoryMiB() const;
    bool testingJava() const { return m_testingJava; }

    Q_INVOKABLE void setValue(const QString& key, const QVariant& value);
    Q_INVOKABLE void selectAccount(int index);
    Q_INVOKABLE void apply();
    Q_INVOKABLE void reload();
    Q_INVOKABLE void browseJava();
    Q_INVOKABLE void detectJava();
    Q_INVOKABLE void testJava();
    Q_INVOKABLE void installJava();
    Q_INVOKABLE QString browseDataPacksFolder();
    Q_INVOKABLE QString selectNativeLibrary(const QString& title, const QString& current = QString());
    Q_INVOKABLE void openGlobalSettings();
    void refreshPackInfo();

   signals:
    void settingsChanged();
    void dirtyChanged();
    void accountsChanged();
    void accountIndexChanged();
    void worldsChanged();
    void toastRequested(const QString& message);
    void errorOccurred(const QString& title, const QString& message);
    void testingJavaChanged();
    void packInfoChanged();

   private:
    void load();
    void loadAccounts();
    void loadWorlds();
    void resolvePackInfo();
    void setDirty(bool dirty);
    void setSetting(const QString& key, const QVariant& value);

    MinecraftInstance* m_instance = nullptr;
    QWidget* m_window = nullptr;
    QVariantMap m_settings;
    bool m_dirty = false;
    QVariantList m_accounts;
    int m_accountIndex = -1;
    QVariantList m_worlds;
    bool m_quickPlaySupported = false;
    QString m_minecraftVersion = QStringLiteral("unknown");
    QString m_loader = QStringLiteral("Vanilla");
    bool m_testingJava = false;
    QPointer<QObject> m_javaTest;
};
