// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Controller for the Material 3 first-run setup wizard.
 */

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

class AccountController;
class GlobalSettingsController;

class SetupWizardController : public QObject {
    Q_OBJECT

    Q_PROPERTY(QVariantList pages READ pages CONSTANT)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY pageChanged)
    Q_PROPERTY(QString currentPage READ currentPage NOTIFY pageChanged)
    Q_PROPERTY(bool isFirst READ isFirst NOTIFY pageChanged)
    Q_PROPERTY(bool isLast READ isLast NOTIFY pageChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool autoJavaEnabled READ autoJavaEnabled WRITE setAutoJavaEnabled NOTIFY autoJavaChanged)
    Q_PROPERTY(bool pasteKeepPrevious READ pasteKeepPrevious WRITE setPasteKeepPrevious NOTIFY pasteChanged)
    Q_PROPERTY(QStringList accounts READ accounts NOTIFY accountsChanged)
    Q_PROPERTY(QString signedInAccount READ signedInAccount NOTIFY accountsChanged)

   public:
    SetupWizardController(const QStringList& pageIds, GlobalSettingsController* globalSettings,
                          AccountController* accountController, QObject* parent = nullptr);

    QVariantList pages() const { return m_pages; }
    int currentIndex() const { return m_currentIndex; }
    QString currentPage() const;
    bool isFirst() const { return m_currentIndex <= 0; }
    bool isLast() const { return m_currentIndex >= m_pages.size() - 1; }
    QString error() const { return m_error; }

    bool autoJavaEnabled() const { return m_autoJavaEnabled; }
    void setAutoJavaEnabled(bool enabled);
    bool pasteKeepPrevious() const { return m_pasteKeepPrevious; }
    void setPasteKeepPrevious(bool keep);
    QStringList accounts() const;
    QString signedInAccount() const;

    Q_INVOKABLE void next();
    Q_INVOKABLE void back();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void finish();

   signals:
    void pageChanged();
    void errorChanged();
    void autoJavaChanged();
    void pasteChanged();
    void accountsChanged();
    void finished(int status);

   private:
    bool validateCurrent();
    void applyCurrent();
    void setError(const QString& error);

    GlobalSettingsController* m_globalSettings = nullptr;
    AccountController* m_accountController = nullptr;
    QVariantList m_pages;
    int m_currentIndex = 0;
    QString m_error;
    bool m_autoJavaEnabled = true;
    bool m_pasteKeepPrevious = false;
    bool m_finished = false;
};
