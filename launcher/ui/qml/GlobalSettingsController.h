// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for the global launcher settings dialog.
 */

#pragma once

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

class QWidget;

class GlobalSettingsController : public QObject {
    Q_OBJECT

    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY dirtyChanged)
    Q_PROPERTY(int loadRevision READ loadRevision NOTIFY loaded)
    Q_PROPERTY(bool updaterAvailable READ updaterAvailable CONSTANT)
    Q_PROPERTY(int memoryLimit READ memoryLimit CONSTANT)
    Q_PROPERTY(QVariantList languages READ languages NOTIFY optionsChanged)
    Q_PROPERTY(QString systemLanguage READ systemLanguage NOTIFY optionsChanged)
    Q_PROPERTY(QVariantList applicationThemes READ applicationThemes NOTIFY optionsChanged)
    Q_PROPERTY(QVariantList iconThemes READ iconThemes NOTIFY optionsChanged)
    Q_PROPERTY(QVariantList fontFamilies READ fontFamilies NOTIFY optionsChanged)
    Q_PROPERTY(QVariantList pasteServices READ pasteServices CONSTANT)
    Q_PROPERTY(QVariantList javaInstallations READ javaInstallations NOTIFY javaChanged)
    Q_PROPERTY(bool javaDetecting READ javaDetecting NOTIFY javaChanged)
    Q_PROPERTY(bool javaDownloaderEnabled READ javaDownloaderEnabled CONSTANT)
    Q_PROPERTY(QString detectedGlfwPath READ detectedGlfwPath CONSTANT)
    Q_PROPERTY(QString detectedOpenALPath READ detectedOpenALPath CONSTANT)
    Q_PROPERTY(QString detectedSdlPath READ detectedSdlPath CONSTANT)

   public:
    explicit GlobalSettingsController(QWidget* parentWidget, QObject* parent = nullptr);
    ~GlobalSettingsController() override;

    QVariantMap settings() const { return m_settings; }
    bool dirty() const { return m_settings != m_original; }
    int loadRevision() const { return m_loadRevision; }
    bool updaterAvailable() const;
    int memoryLimit() const;
    QVariantList languages() const { return m_languages; }
    QString systemLanguage() const;
    QVariantList applicationThemes() const { return m_applicationThemes; }
    QVariantList iconThemes() const { return m_iconThemes; }
    QVariantList fontFamilies() const { return m_fontFamilies; }
    QVariantList pasteServices() const { return m_pasteServices; }
    QVariantList javaInstallations() const { return m_javaInstallations; }
    bool javaDetecting() const { return m_javaDetecting; }
    bool javaDownloaderEnabled() const;
    QString detectedGlfwPath() const;
    QString detectedOpenALPath() const;
    QString detectedSdlPath() const;

    Q_INVOKABLE QVariant value(const QString& key) const;
    Q_INVOKABLE void setValue(const QString& key, const QVariant& value);
    Q_INVOKABLE void loadSettings();
    Q_INVOKABLE void saveSettings();
    Q_INVOKABLE void refreshOptions();
    Q_INVOKABLE void refreshJava();
    Q_INVOKABLE void useJava(const QString& path);
    Q_INVOKABLE void installJava();
    Q_INVOKABLE void removeJava(const QString& path);

    Q_INVOKABLE QString browseDirectory(const QString& key, const QString& title);
    Q_INVOKABLE QString browseFile(const QString& key, const QString& title, const QString& filter = QString());
    Q_INVOKABLE void checkProfiler(const QString& which);
    Q_INVOKABLE QString selectExecutable(const QString& title, const QString& current = QString());
    Q_INVOKABLE QString selectFile(const QString& title, const QString& current = QString(),
                                   const QString& filter = QString(), bool requireExecutable = false);

    Q_INVOKABLE void addAdditionalInstanceDir();
    Q_INVOKABLE void browseAdditionalInstanceDir(int index);
    Q_INVOKABLE void removeAdditionalInstanceDir(int index);

    Q_INVOKABLE QVariantList mapEntries(const QString& key) const;
    Q_INVOKABLE void setMapEntries(const QString& key, const QVariantList& entries);

   signals:
    void settingsChanged();
    void dirtyChanged();
    void loaded();
    void saved();
    void applied();
    void optionsChanged();
    void javaChanged();
    void errorOccurred(const QString& title, const QString& message);
    void infoOccurred(const QString& title, const QString& message);

   private:
    QVariantList collectLanguages() const;
    void refreshLanguageList();
    void refreshJavaSnapshot();
    void applySettings(const QVariantMap& values);
    bool confirmInstanceDirPath(const QString& rawDir, const QString& cookedDir);

    QPointer<QWidget> m_parentWidget;
    QVariantMap m_settings;
    QVariantMap m_original;
    int m_loadRevision = 0;

    QVariantList m_languages;
    QVariantList m_applicationThemes;
    QVariantList m_iconThemes;
    QVariantList m_fontFamilies;
    QVariantList m_pasteServices;
    QVariantList m_javaInstallations;
    bool m_javaDetecting = false;
};
