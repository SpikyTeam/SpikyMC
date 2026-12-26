// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Material 3 replacement for the blocking launch-time dialogs (account
 * selection, offline player name, confirmations and task progress).
 */

#pragma once

#include <QDialog>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

#include "minecraft/auth/MinecraftAccount.h"
#include "net/Request.h"

class QQuickWidget;
class Task;

class QmlPromptDialog : public QDialog {
    Q_OBJECT

    Q_PROPERTY(QString kind READ kind CONSTANT)
    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QString message READ message CONSTANT)
    Q_PROPERTY(QString label READ label CONSTANT)
    Q_PROPERTY(QString placeholder READ placeholder CONSTANT)
    Q_PROPERTY(QString acceptText READ acceptText CONSTANT)
    Q_PROPERTY(QString cancelText READ cancelText CONSTANT)
    Q_PROPERTY(QString alternativeText MEMBER m_alternativeText CONSTANT)
    Q_PROPERTY(QString abortText READ abortText NOTIFY abortChanged)
    Q_PROPERTY(bool destructive READ destructive CONSTANT)
    Q_PROPERTY(bool confirmEnabled READ confirmEnabled NOTIFY confirmEnabledChanged)
    Q_PROPERTY(QVariantList accounts READ accounts CONSTANT)
    Q_PROPERTY(QString selectedAccountId READ selectedAccountId NOTIFY selectedAccountChanged)
    Q_PROPERTY(bool useAsDefault READ useAsDefault WRITE setUseAsDefault NOTIFY useAsDefaultChanged)
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(bool textValid READ textValid NOTIFY textChanged)
    Q_PROPERTY(QString progressText READ progressText NOTIFY progressChanged)
    Q_PROPERTY(double progressValue READ progressValue NOTIFY progressChanged)
    Q_PROPERTY(bool canAbort READ canAbort NOTIFY abortChanged)
    Q_PROPERTY(QVariantList options READ options NOTIFY optionsChanged)
    Q_PROPERTY(bool acknowledged READ acknowledged WRITE setAcknowledged NOTIFY acknowledgedChanged)
    Q_PROPERTY(QString profileState READ profileState NOTIFY profileStateChanged)
    Q_PROPERTY(QString profileMessage READ profileMessage NOTIFY profileStateChanged)
    Q_PROPERTY(bool cancelEnabled READ cancelEnabled NOTIFY profileStateChanged)
    Q_PROPERTY(QString acknowledgeText READ acknowledgeText CONSTANT)

   public:
    enum class Kind { Information, Confirm, Text, Account, Progress, OptionalMods, Untrusted, ProfileSetup, Acknowledgement };
    enum class Choice { Cancel, Accept, Alternative };

    struct AccountResult {
        bool accepted = false;
        QString accountId;
        bool useAsDefault = false;
    };

    ~QmlPromptDialog() override;

    static AccountResult selectAccount(QWidget* parent, const QString& title, const QString& message);
    static bool askText(QWidget* parent, const QString& title, const QString& message, const QString& label,
                        const QString& placeholder, const QString& initial, QString* out);
    static bool confirm(QWidget* parent, const QString& title, const QString& message, const QString& acceptText,
                        const QString& cancelText, bool destructive = false);
    static Choice choose(QWidget* parent, const QString& title, const QString& message, const QString& acceptText,
                         const QString& alternativeText, const QString& cancelText, bool* remember = nullptr);
    static void information(QWidget* parent, const QString& title, const QString& message);
    static bool runTask(QWidget* parent, Task* task, const QString& title, const QString& abortText);
    static bool selectOptionalMods(QWidget* parent, const QStringList& mods, QStringList* selected);
    static bool confirmUntrustedMods(QWidget* parent, const QStringList& paths);
    static bool setupProfile(QWidget* parent, const MinecraftAccountPtr& account);
    static bool acknowledge(QWidget* parent, const QString& title, const QString& message, const QString& checkboxText);

    QString kind() const;
    QString title() const { return m_title; }
    QString message() const { return m_message; }
    QString label() const { return m_label; }
    QString placeholder() const { return m_placeholder; }
    QString acceptText() const { return m_acceptText; }
    QString cancelText() const { return m_cancelText; }
    QString abortText() const { return m_abortText; }
    QString acknowledgeText() const { return m_acknowledgeText; }
    bool destructive() const { return m_destructive; }
    bool confirmEnabled() const;
    QVariantList accounts() const { return m_accounts; }
    QString selectedAccountId() const { return m_selectedAccountId; }
    bool useAsDefault() const { return m_useAsDefault; }
    void setUseAsDefault(bool value);
    QString text() const { return m_text; }
    void setText(const QString& value);
    bool textValid() const;
    QString progressText() const { return m_progressText; }
    double progressValue() const { return m_progressValue; }
    bool canAbort() const { return m_canAbort; }
    QVariantList options() const { return m_options; }
    bool acknowledged() const { return m_acknowledged; }
    void setAcknowledged(bool value);
    QString profileState() const { return m_profileState; }
    QString profileMessage() const { return m_profileMessage; }
    bool cancelEnabled() const;

    Q_INVOKABLE void confirmPrompt();
    Q_INVOKABLE void chooseAlternative();
    Q_INVOKABLE void cancelPrompt();
    Q_INVOKABLE void abortTask();
    Q_INVOKABLE void chooseAccount(const QString& internalId);
    Q_INVOKABLE void setOptionChecked(int index, bool checked);
    Q_INVOKABLE void setAllOptionsChecked(bool checked);

   signals:
    void selectedAccountChanged();
    void useAsDefaultChanged();
    void textChanged();
    void confirmEnabledChanged();
    void progressChanged();
    void abortChanged();
    void optionsChanged();
    void acknowledgedChanged();
    void profileStateChanged();

   protected:
    void reject() override;

   private:
    explicit QmlPromptDialog(Kind kind, QWidget* parent);

    void buildUi();
    void populateAccounts();
    void setProgress(qint64 current, qint64 total);
    void updateTaskStatus(const QString& status);
    void setProfileState(const QString& state, const QString& message = QString());
    void scheduleProfileCheck();
    void startProfileCheck();
    void profileCheckFinished(QByteArray* response);
    void setupProfileRequest();
    void setupProfileFinished(QByteArray* response);
    void cancelProfileTasks();

    Kind m_kind;
    QString m_title;
    QString m_message;
    QString m_label;
    QString m_placeholder;
    QString m_acceptText;
    QString m_cancelText;
    QString m_alternativeText;
    QString m_abortText;
    QString m_acknowledgeText;
    bool m_destructive = false;
    QVariantList m_accounts;
    QString m_selectedAccountId;
    bool m_useAsDefault = false;
    QString m_text;
    QString m_progressText;
    double m_progressValue = -1;
    bool m_canAbort = false;
    QVariantList m_options;
    bool m_acknowledged = false;
    QString m_profileState = QStringLiteral("notSet");
    QString m_profileMessage;
    MinecraftAccountPtr m_accountToSetup;
    Net::Request::Ptr m_checkTask;
    Net::Request::Ptr m_profileTask;
    QTimer m_checkTimer;
    QString m_pendingProfileName;
    QString m_currentProfileName;
    bool m_profileChecking = false;
    bool m_profileWorking = false;
    Task* m_task = nullptr;
    QQuickWidget* m_quick = nullptr;
};
