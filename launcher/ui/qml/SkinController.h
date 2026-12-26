// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for the skin and cape manager.
 */

#pragma once

#include <QHash>
#include <QImage>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include "QObjectPtr.h"
#include "SkinListModel.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "net/NetJob.h"

class QWidget;
class SkinList;

class SkinController : public QObject {
    Q_OBJECT

    Q_PROPERTY(SkinListModel* skins READ skins CONSTANT)
    Q_PROPERTY(QString accountId READ accountId NOTIFY accountChanged)
    Q_PROPERTY(QString accountName READ accountName NOTIFY accountChanged)
    Q_PROPERTY(QString provider READ provider NOTIFY accountChanged)
    Q_PROPERTY(QVariantList capes READ capes NOTIFY capesChanged)
    Q_PROPERTY(QString selectedKey READ selectedKey NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedName READ selectedName NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedModel READ selectedModel NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedCapeId READ selectedCapeId NOTIFY selectionChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString busyText READ busyText NOTIFY busyChanged)
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

   public:
    explicit SkinController(QWidget* parentWidget = nullptr, QObject* parent = nullptr);
    ~SkinController() override;

    SkinListModel* skins() const { return m_model; }
    QString accountId() const { return m_accountId; }
    QString accountName() const { return m_accountName; }
    QString provider() const { return m_provider; }
    QVariantList capes() const { return m_capes; }
    QString selectedKey() const { return m_selectedKey; }
    QString selectedName() const { return m_selectedName; }
    QString selectedModel() const { return m_selectedModel; }
    QString selectedCapeId() const { return m_selectedCapeId; }
    bool busy() const { return m_busy; }
    QString busyText() const { return m_busyText; }
    int revision() const { return m_revision; }

    Q_INVOKABLE void openFor(const QString& internalId);
    Q_INVOKABLE void close();
    Q_INVOKABLE void selectSkin(const QString& key);
    Q_INVOKABLE void setSkinModel(const QString& model);
    Q_INVOKABLE void setSkinCape(const QString& capeId);
    Q_INVOKABLE void browseAndInstallSkin();
    Q_INVOKABLE void downloadSkinFromUrl(const QString& url);
    Q_INVOKABLE void downloadSkinByUsername(const QString& username);
    Q_INVOKABLE void renameSkin(const QString& key, const QString& newName);
    Q_INVOKABLE void deleteSkin(const QString& key);
    Q_INVOKABLE void applySelectedSkin();
    Q_INVOKABLE void resetCurrentSkin();
    Q_INVOKABLE void openSkinFolder();

   signals:
    void openRequested();
    void toastRequested(const QString& message);
    void errorOccurred(const QString& title, const QString& message);
    void applied();
    void accountChanged();
    void capesChanged();
    void selectionChanged();
    void busyChanged();
    void revisionChanged();

   private:
    void setSelection(const QString& key);
    void ensureSelection();
    void onSkinsChanged();
    void refreshSelectionFromSkin();
    void setupCapes(bool allowDownload);
    void registerCapeImage(const QString& id, const QImage& image);
    void clearCapeImages();
    QString skinsDirectory() const;
    QStringList registeredCapeKeys() const { return m_registeredCapeKeys; }

    void setBusy(bool busy, const QString& text = QString());
    void releaseCurrentJob();
    void releaseCapeJob();
    void reportFailure(const QString& title, const QString& message);
    void installSkinFile(const QString& path, const QString& preferredName = QString());

    QWidget* m_parentWidget = nullptr;
    SkinList* m_skinList = nullptr;
    SkinListModel* m_model = nullptr;
    MinecraftAccountPtr m_account;
    QString m_accountId;
    QString m_accountName;
    QString m_provider;

    QString m_selectedKey;
    QString m_selectedName;
    QString m_selectedModel = QStringLiteral("classic");
    QString m_selectedCapeId;
    QVariantList m_capes;
    QHash<QString, QImage> m_capeImages;
    QStringList m_registeredCapeKeys;
    QStringList m_pendingCapeIds;

    NetJob::Ptr m_job;
    NetJob::Ptr m_capeJob;
    bool m_busy = false;
    QString m_busyText;
    int m_revision = 0;
};
