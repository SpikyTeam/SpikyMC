// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for signing in and managing Minecraft accounts.
 */

#pragma once

#include <QList>
#include <QObject>
#include <QString>

#include "QObjectPtr.h"
#include "SkinController.h"
#include "minecraft/auth/AuthFlow.h"
#include "minecraft/auth/MinecraftAccount.h"

class QWidget;

class AccountController : public QObject {
    Q_OBJECT

    Q_PROPERTY(SkinController* skins READ skins CONSTANT)
    Q_PROPERTY(bool signingIn READ signingIn NOTIFY signInChanged)
    Q_PROPERTY(QString signInType READ signInType NOTIFY signInChanged)
    Q_PROPERTY(QString signInStatus READ signInStatus NOTIFY signInChanged)
    Q_PROPERTY(QString signInError READ signInError NOTIFY signInChanged)
    Q_PROPERTY(bool signInFormActive READ signInFormActive NOTIFY signInChanged)
    Q_PROPERTY(QString signInFormError READ signInFormError NOTIFY signInChanged)
    Q_PROPERTY(bool signInNeedsTotp READ signInNeedsTotp NOTIFY signInChanged)
    Q_PROPERTY(QString browserUrl READ browserUrl NOTIFY signInChanged)
    Q_PROPERTY(QString deviceCode READ deviceCode NOTIFY signInChanged)
    Q_PROPERTY(QString deviceCodeUrl READ deviceCodeUrl NOTIFY signInChanged)
    Q_PROPERTY(QString deviceCodeLink READ deviceCodeLink NOTIFY signInChanged)
    Q_PROPERTY(int deviceCodeExpiresIn READ deviceCodeExpiresIn NOTIFY signInChanged)
    Q_PROPERTY(bool canSignInMicrosoft READ canSignInMicrosoft CONSTANT)
    Q_PROPERTY(bool canSignInEly READ canSignInEly CONSTANT)

   public:
    explicit AccountController(QWidget* parentWidget = nullptr, QObject* parent = nullptr);
    ~AccountController() override;

    SkinController* skins() const { return m_skins; }
    bool signingIn() const { return m_signingIn; }
    QString signInType() const { return m_signInType; }
    QString signInStatus() const { return m_signInStatus; }
    QString signInError() const { return m_signInError; }
    bool signInFormActive() const { return m_signInFormActive; }
    QString signInFormError() const { return m_elyFormError; }
    bool signInNeedsTotp() const { return m_elyNeedsTotp; }
    QString browserUrl() const { return m_browserUrl; }
    QString deviceCode() const { return m_deviceCode; }
    QString deviceCodeUrl() const { return m_deviceCodeUrl; }
    QString deviceCodeLink() const { return m_deviceCodeLink; }
    int deviceCodeExpiresIn() const { return m_deviceCodeExpiresIn; }
    bool canSignInMicrosoft() const;
    bool canSignInEly() const;

    Q_INVOKABLE void signIn(const QString& provider);
    Q_INVOKABLE void signInEly(const QString& username, const QString& password, const QString& totp);
    Q_INVOKABLE void reauthenticate(const QString& internalId);
    Q_INVOKABLE void cancelSignIn();
    Q_INVOKABLE void dismissSignInError();
    Q_INVOKABLE void openBrowserUrl();
    Q_INVOKABLE void openDeviceCodeUrl();
    Q_INVOKABLE void copyDeviceCode();

    Q_INVOKABLE void addOfflineAccount(const QString& name);
    Q_INVOKABLE void removeAccount(const QString& internalId);
    Q_INVOKABLE void setDefaultAccount(const QString& internalId);
    Q_INVOKABLE void refreshAccount(const QString& internalId);
    Q_INVOKABLE void moveAccount(const QString& internalId, int delta);

   signals:
    void signInChanged();
    void toastRequested(const QString& message);
    void errorOccurred(const QString& title, const QString& message);

   private:
    void onBrowserAuthorize(const QUrl& url);
    void onDeviceAuthorize(QString url, QString code, int expiresIn);
    void onBrowserStatus(const QString& status);
    void onDeviceStatus(const QString& status);
    void onBrowserSucceeded();
    void onDeviceSucceeded();
    void onBrowserFailed(const QString& reason);
    void onDeviceFailed(const QString& reason);
    void onBrowserAborted();
    void onDeviceAborted();
    void onElyStatus(const QString& status);
    void onElySucceeded();
    void onElyFailed(const QString& reason);
    void onElyAborted();

    void startSignIn(const QString& provider, const QString& targetInternalId);
    void finishSignIn();
    void failSignInIfFinished();
    void resetSignInState();
    void retireSignInFlows();
    void openExternal(const QString& url);
    void notifyError(const QString& title, const QString& message);

    SkinController* m_skins = nullptr;
    shared_qobject_ptr<AuthFlow> m_browserFlow;
    shared_qobject_ptr<AuthFlow> m_deviceFlow;
    shared_qobject_ptr<AuthFlow> m_elyFlow;
    QList<shared_qobject_ptr<AuthFlow>> m_retiredFlows;
    MinecraftAccountPtr m_signInAccount;

    bool m_signingIn = false;
    bool m_signInFinished = false;
    bool m_cancelling = false;
    bool m_browserActive = false;
    bool m_deviceActive = false;
    bool m_elyActive = false;
    bool m_signInFormActive = false;
    bool m_elyNeedsTotp = false;

    QString m_signInType;
    QString m_signInStatus;
    QString m_signInError;
    QString m_elyFormError;
    QString m_browserError;
    QString m_deviceError;
    QString m_browserUrl;
    QString m_deviceCode;
    QString m_deviceCodeUrl;
    QString m_deviceCodeLink;
    QString m_providerLinkUrl;
    QString m_savedInternalId;
    int m_deviceCodeExpiresIn = 0;
};
