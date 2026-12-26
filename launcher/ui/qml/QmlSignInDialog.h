// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Blocking Material 3 sign-in dialog used while launching (reauthentication).
 */

#pragma once

#include <QDialog>
#include <QString>

class AccountController;
class QQuickWidget;

class QmlSignInDialog : public QDialog {
    Q_OBJECT

   public:
    ~QmlSignInDialog() override;

    static bool signIn(QWidget* parent, const QString& provider);

   private:
    explicit QmlSignInDialog(QWidget* parent);
    void buildUi();
    void start(const QString& provider);
    void onSignInChanged();

    AccountController* m_controller = nullptr;
    QQuickWidget* m_quick = nullptr;
    bool m_started = false;
    bool m_succeeded = false;
    bool m_finished = false;
    QString m_errorTitle;
    QString m_errorMessage;
};
