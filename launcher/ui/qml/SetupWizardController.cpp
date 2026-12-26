// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Controller for the Material 3 first-run setup wizard.
 */

#include "SetupWizardController.h"

#include <QCoreApplication>
#include <QVariantMap>

#include "AccountController.h"
#include "Application.h"
#include "FileSystem.h"
#include "GlobalSettingsController.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"
#include "net/PasteUpload.h"
#include "settings/SettingsObject.h"
#include "translations/TranslationsModel.h"

namespace {
QVariantMap pageInfo(const QString& id)
{
    QVariantMap info;
    info.insert(QStringLiteral("id"), id);
    if (id == QStringLiteral("language")) {
        info.insert(QStringLiteral("title"), QCoreApplication::translate("SetupWizardController", "Language"));
        info.insert(QStringLiteral("subtitle"), QCoreApplication::translate("SetupWizardController", "Choose the language used by the launcher interface."));
        info.insert(QStringLiteral("icon"), QStringLiteral("language"));
    } else if (id == QStringLiteral("java")) {
        info.insert(QStringLiteral("title"), QCoreApplication::translate("SetupWizardController", "Java"));
        info.insert(QStringLiteral("subtitle"),
                    QCoreApplication::translate("SetupWizardController", "Choose how SpikyMC manages Java and how much memory to allocate."));
        info.insert(QStringLiteral("icon"), QStringLiteral("memory"));
    } else if (id == QStringLiteral("autojava")) {
        info.insert(QStringLiteral("title"), QCoreApplication::translate("SetupWizardController", "Automatic Java downloads"));
        info.insert(QStringLiteral("subtitle"),
                    QCoreApplication::translate("SetupWizardController", "Let SpikyMC download the recommended Java runtime for each Minecraft version."));
        info.insert(QStringLiteral("icon"), QStringLiteral("download"));
    } else if (id == QStringLiteral("paste")) {
        info.insert(QStringLiteral("title"), QCoreApplication::translate("SetupWizardController", "Log sharing"));
        info.insert(QStringLiteral("subtitle"), QCoreApplication::translate("SetupWizardController", "Choose how logs are uploaded when you use Paste Log."));
        info.insert(QStringLiteral("icon"), QStringLiteral("link"));
    } else if (id == QStringLiteral("theme")) {
        info.insert(QStringLiteral("title"), QCoreApplication::translate("SetupWizardController", "Appearance"));
        info.insert(QStringLiteral("subtitle"), QCoreApplication::translate("SetupWizardController", "Choose how SpikyMC looks on this computer."));
        info.insert(QStringLiteral("icon"), QStringLiteral("palette"));
    } else if (id == QStringLiteral("login")) {
        info.insert(QStringLiteral("title"), QCoreApplication::translate("SetupWizardController", "Add a Minecraft account"));
        info.insert(QStringLiteral("subtitle"),
                    QCoreApplication::translate("SetupWizardController", "Pick an account to play. You can add more or switch between them later."));
        info.insert(QStringLiteral("icon"), QStringLiteral("account_circle"));
    }
    return info;
}
}  // namespace

SetupWizardController::SetupWizardController(const QStringList& pageIds, GlobalSettingsController* globalSettings,
                                             AccountController* accountController, QObject* parent)
    : QObject(parent), m_globalSettings(globalSettings), m_accountController(accountController)
{
    for (const QString& id : pageIds)
        m_pages.append(pageInfo(id));

    if (m_globalSettings) {
        m_autoJavaEnabled = m_globalSettings->value(QStringLiteral("AutomaticJavaDownload")).toBool();
    }

    if (auto* accounts = APPLICATION->accounts()) {
        const auto notify = [this] { emit accountsChanged(); };
        connect(accounts, &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex&, int, int) {
            emit accountsChanged();
            if (currentPage() == QStringLiteral("login") && isLast())
                finish();
        });
        connect(accounts, &QAbstractItemModel::rowsRemoved, this, notify);
        connect(accounts, &QAbstractItemModel::modelReset, this, notify);
    }
}

QString SetupWizardController::currentPage() const
{
    if (m_currentIndex < 0 || m_currentIndex >= m_pages.size())
        return {};
    return m_pages.at(m_currentIndex).toMap().value(QStringLiteral("id")).toString();
}

QStringList SetupWizardController::accounts() const
{
    QStringList names;
    if (auto* list = APPLICATION->accounts()) {
        for (int i = 0; i < list->count(); ++i) {
            const auto account = list->at(i);
            if (account)
                names.append(account->profileName());
        }
    }
    return names;
}

QString SetupWizardController::signedInAccount() const
{
    if (auto* list = APPLICATION->accounts()) {
        const auto account = list->defaultAccount();
        if (account)
            return account->profileName();
    }
    return {};
}

void SetupWizardController::setAutoJavaEnabled(bool enabled)
{
    if (m_autoJavaEnabled == enabled)
        return;
    m_autoJavaEnabled = enabled;
    emit autoJavaChanged();
}

void SetupWizardController::setPasteKeepPrevious(bool keep)
{
    if (m_pasteKeepPrevious == keep)
        return;
    m_pasteKeepPrevious = keep;
    emit pasteChanged();
}

void SetupWizardController::setError(const QString& error)
{
    if (m_error == error)
        return;
    m_error = error;
    emit errorChanged();
}

bool SetupWizardController::validateCurrent()
{
    const QString page = currentPage();
    if (page == QStringLiteral("java") && m_globalSettings) {
        const bool autoSwitch = m_globalSettings->value(QStringLiteral("AutomaticJavaSwitch")).toBool();
        const bool autoDownload = m_globalSettings->value(QStringLiteral("AutomaticJavaDownload")).toBool();
        const QString javaPath = m_globalSettings->value(QStringLiteral("JavaPath")).toString().trimmed();
        if (!autoSwitch && !autoDownload) {
            if (javaPath.isEmpty()) {
                setError(tr("Select a Java executable or enable automatic Java management."));
                return false;
            }
            if (FS::ResolveExecutable(javaPath).isNull()) {
                setError(tr("The selected Java executable could not be found. Choose another path or enable automatic Java management."));
                return false;
            }
        }
    }
    setError(QString());
    return true;
}

void SetupWizardController::applyCurrent()
{
    if (!m_globalSettings)
        return;
    const QString page = currentPage();
    if (page == QStringLiteral("autojava")) {
        m_globalSettings->setValue(QStringLiteral("AutomaticJavaSwitch"), m_autoJavaEnabled);
        m_globalSettings->setValue(QStringLiteral("AutomaticJavaDownload"), m_autoJavaEnabled);
        m_globalSettings->setValue(QStringLiteral("UserAskedAboutAutomaticJavaDownload"), true);
        m_globalSettings->saveSettings();
    } else if (page == QStringLiteral("paste")) {
        auto* settings = APPLICATION->settings();
        const QString previousPasteUrl = settings->get("PastebinURL").toString();
        settings->reset("PastebinURL");
        if (m_pasteKeepPrevious) {
            const auto nullPointer = PasteUpload::Type(PasteUpload::Type::NullPointer);
            m_globalSettings->setValue(QStringLiteral("PastebinType"), nullPointer.toInt());
            if (previousPasteUrl != nullPointer.defaultBase())
                m_globalSettings->setValue(QStringLiteral("PastebinCustomAPIBase"), previousPasteUrl);
            else
                m_globalSettings->setValue(QStringLiteral("PastebinCustomAPIBase"), QString());
        } else {
            m_globalSettings->setValue(QStringLiteral("PastebinType"),
                                       static_cast<int>(PasteUpload::Type::Mclogs));
            m_globalSettings->setValue(QStringLiteral("PastebinCustomAPIBase"), QString());
        }
        m_globalSettings->saveSettings();
    } else if (page == QStringLiteral("java")) {
        m_globalSettings->setValue(QStringLiteral("UserAskedAboutAutomaticJavaDownload"), true);
        m_globalSettings->saveSettings();
    } else if (page == QStringLiteral("language") || page == QStringLiteral("theme")) {
        m_globalSettings->saveSettings();
    }
}

void SetupWizardController::next()
{
    if (m_finished)
        return;
    if (!validateCurrent())
        return;
    applyCurrent();
    if (isLast()) {
        finish();
        return;
    }
    ++m_currentIndex;
    emit pageChanged();
}

void SetupWizardController::back()
{
    if (m_currentIndex <= 0)
        return;
    setError(QString());
    --m_currentIndex;
    emit pageChanged();
}

void SetupWizardController::refresh()
{
    const QString page = currentPage();
    if (page == QStringLiteral("language")) {
        if (auto* translations = APPLICATION->translations())
            translations->downloadIndex();
    } else if (page == QStringLiteral("java")) {
        if (m_globalSettings)
            m_globalSettings->refreshJava();
    }
}

void SetupWizardController::finish()
{
    if (m_finished)
        return;
    m_finished = true;
    if (m_globalSettings)
        m_globalSettings->saveSettings();
    emit finished(1);
}
