// SPDX-FileCopyrightText: 2023 Rachel Powers <508861+Ryex@users.noreply.github.com>
//
// SPDX-License-Identifier: GPL-3.0-only

/*
 *  SpikyMC - Minecraft Launcher
 *  Copyright (C) 2023 Rachel Powers <508861+Ryex@users.noreply.github.com>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 */

#include "SpikyMCExternalUpdater.h"

#include <QCoreApplication>
#include <QDir>
#include <QProcess>
#include <QSettings>
#include <QTimer>
#include <algorithm>
#include <memory>

#include "StringUtils.h"

#include "BuildConfig.h"

#include "ui/dialogs/UpdateAvailableDialog.h"
#include "ui/qml/QmlPromptDialog.h"
#include "tasks/Task.h"

namespace {
class UpdateCheck final : public Task {
   public:
    QProcess process;
    QTimer timeout;

    UpdateCheck()
    {
        setAbortable(true);
        timeout.setSingleShot(true);
        connect(&timeout, &QTimer::timeout, this, [this] {
            process.kill();
            emitFailed(tr("The updater did not respond in time."));
        });
        connect(&process, &QProcess::started, this, [this] { timeout.start(60000); });
        connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            if (isRunning() && error == QProcess::FailedToStart)
                emitFailed(process.errorString());
        });
        connect(&process, &QProcess::finished, this, [this](int, QProcess::ExitStatus status) {
            if (!isRunning())
                return;
            if (status == QProcess::CrashExit)
                emitFailed(process.errorString());
            else
                emitSucceeded();
        });
        connect(this, &Task::finished, &timeout, &QTimer::stop);
    }

    void executeTask() override
    {
        timeout.start(5000);
        process.start();
    }

    bool abort() override
    {
        if (isRunning()) {
            process.kill();
            emitAborted();
        }
        return true;
    }
};
}  // namespace

class SpikyMCExternalUpdater::Private {
   public:
    QDir appDir;
    QDir dataDir;
    QTimer updateTimer;
    std::unique_ptr<UpdateCheck> check;
    bool allowBeta{};
    bool autoCheck{};
    double updateInterval{};
    QDateTime lastCheck;
    std::unique_ptr<QSettings> settings;

    QWidget* parent{};
};

SpikyMCExternalUpdater::SpikyMCExternalUpdater(QWidget* parent, const QString& appDir, const QString& dataDir)
    : priv(new SpikyMCExternalUpdater::Private())
{
    priv->appDir = QDir(appDir);
    priv->dataDir = QDir(dataDir);
    auto settingsFile = priv->dataDir.absoluteFilePath("spikymc_update.cfg");
    priv->settings = std::make_unique<QSettings>(settingsFile, QSettings::Format::IniFormat);
    priv->allowBeta = priv->settings->value("allow_beta", false).toBool();
    priv->autoCheck = priv->settings->value("auto_check", true).toBool();
    bool intervalOk = false;
    // default once per day
    priv->updateInterval = priv->settings->value("update_interval", 86400).toInt(&intervalOk);
    if (!intervalOk) {
        priv->updateInterval = 86400;
    }
    if (const auto lastCheck = priv->settings->value("last_check"); !lastCheck.isNull() && lastCheck.isValid()) {
        priv->lastCheck = QDateTime::fromString(lastCheck.toString(), Qt::ISODate);
    }
    priv->parent = parent;
    connectTimer();
    resetAutoCheckTimer();
    if (priv->updateInterval == 0) {  // "On Launch"
        checkForUpdates(false);
    }
}

SpikyMCExternalUpdater::~SpikyMCExternalUpdater()
{
    if (priv->updateTimer.isActive()) {
        priv->updateTimer.stop();
    }
    disconnectTimer();
    priv->settings->sync();
    delete priv;
}

void SpikyMCExternalUpdater::checkForUpdates()
{
    checkForUpdates(true);
}

void SpikyMCExternalUpdater::checkForUpdates(bool triggeredByUser) const
{
    if (priv->check)
        return;
    priv->updateTimer.stop();
    priv->check = std::make_unique<UpdateCheck>();
    auto& proc = priv->check->process;
    auto exeName = QStringLiteral("%1_updater").arg(BuildConfig.LAUNCHER_APP_BINARY_NAME);
#ifdef Q_OS_WIN32
    exeName.append(".exe");

    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("__COMPAT_LAYER", "RUNASINVOKER");
    proc.setProcessEnvironment(env);
#else
    exeName = QString("bin/%1").arg(exeName);
#endif

    QStringList args = { "--check-only", "--dir", priv->dataDir.absolutePath(), "--debug" };
    if (priv->allowBeta) {
        args.append("--pre-release");
    }

    proc.setProgram(priv->appDir.absoluteFilePath(exeName));
    proc.setArguments(args);
    if (triggeredByUser) {
        QmlPromptDialog::runTask(priv->parent, priv->check.get(), tr("Checking for updates…"), tr("Cancel"));
        finishCheck(true);
    } else {
        connect(priv->check.get(), &Task::finished, this, [this] { finishCheck(false); }, Qt::QueuedConnection);
        priv->check->start();
    }
}

void SpikyMCExternalUpdater::finishCheck(bool triggeredByUser) const
{
    auto check = std::move(priv->check);
    priv->lastCheck = QDateTime::currentDateTime();
    priv->settings->setValue("last_check", priv->lastCheck.toString(Qt::ISODate));
    priv->settings->sync();
    resetAutoCheckTimer();
    if (!check->wasSuccessful()) {
        if (check->getState() == Task::State::Failed)
            QmlPromptDialog::information(priv->parent, tr("Update check failed"), check->failReason());
        return;
    }
    const int exitCode = check->process.exitCode();
    auto stdOutput = check->process.readAllStandardOutput();
    auto stdError = check->process.readAllStandardError();
    switch (exitCode) {
        case 0:
            // no update available
            if (triggeredByUser) {
                qDebug() << "No update available";
                QmlPromptDialog::information(priv->parent, tr("No update available"), tr("You are running the latest version."));
            }
            break;
        case 1:
            // there was an error
            {
                qDebug() << "Updater subprocess error" << qPrintable(stdError);
                QmlPromptDialog::information(priv->parent, tr("Update check failed"),
                                             tr("There was an error running the update check.\n%1").arg(QString::fromUtf8(stdError)));
            }
            break;
        case 100:
            // update available
            {
                auto [firstLine, remainder1] = StringUtils::splitFirst(stdOutput, '\n');
                auto [secondLine, remainder2] = StringUtils::splitFirst(remainder1, '\n');
                auto [thirdLine, releaseNotes] = StringUtils::splitFirst(remainder2, '\n');
                auto versionName = StringUtils::splitFirst(firstLine, ": ").second.trimmed();
                auto versionTag = StringUtils::splitFirst(secondLine, ": ").second.trimmed();
                auto releaseTimestamp = QDateTime::fromString(StringUtils::splitFirst(thirdLine, ": ").second.trimmed(), Qt::ISODate);
                qDebug() << "Update available:" << versionName << versionTag << releaseTimestamp;
                qDebug() << "Update release notes:" << releaseNotes;

                offerUpdate(versionName, versionTag, releaseNotes, triggeredByUser);
            }
            break;
        default:
            // unknown error code
            {
                qDebug() << "Updater exited with unknown code" << exitCode;
                QmlPromptDialog::information(priv->parent, tr("Update check failed"),
                                             tr("Unexpected exit code: %1\n%2\n%3").arg(exitCode).arg(QString::fromUtf8(stdOutput),
                                                                                                      QString::fromUtf8(stdError)));
            }
    }
}

bool SpikyMCExternalUpdater::getAutomaticallyChecksForUpdates()
{
    return priv->autoCheck;
}

double SpikyMCExternalUpdater::getUpdateCheckInterval()
{
    return priv->updateInterval;
}

bool SpikyMCExternalUpdater::getBetaAllowed()
{
    return priv->allowBeta;
}

void SpikyMCExternalUpdater::setAutomaticallyChecksForUpdates(bool check)
{
    priv->autoCheck = check;
    priv->settings->setValue("auto_check", check);
    priv->settings->sync();
    resetAutoCheckTimer();
}

void SpikyMCExternalUpdater::setUpdateCheckInterval(double seconds)
{
    priv->updateInterval = seconds;
    priv->settings->setValue("update_interval", seconds);
    priv->settings->sync();
    resetAutoCheckTimer();
}

void SpikyMCExternalUpdater::setBetaAllowed(bool allowed)
{
    priv->allowBeta = allowed;
    priv->settings->setValue("auto_beta", allowed);
    priv->settings->sync();
}

void SpikyMCExternalUpdater::resetAutoCheckTimer() const
{
    if (priv->autoCheck && priv->updateInterval > 0) {
        auto now = QDateTime::currentDateTime();

        qint64 timeoutMs = 0;

        if (priv->lastCheck.isValid()) {
            const qint64 diff = priv->lastCheck.secsTo(now);
            const qint64 secsLeft = std::max<qint64>(priv->updateInterval - diff, 0);
            timeoutMs = secsLeft * 1000;
        }

        timeoutMs = std::min(timeoutMs, static_cast<qint64>(INT_MAX));

        qDebug() << "Auto update timer starting," << timeoutMs / 1000 << "seconds left";
        priv->updateTimer.start(static_cast<int>(timeoutMs));
    } else {
        if (priv->updateTimer.isActive()) {
            priv->updateTimer.stop();
        }
    }
}

void SpikyMCExternalUpdater::connectTimer()
{
    connect(&priv->updateTimer, &QTimer::timeout, this, &SpikyMCExternalUpdater::autoCheckTimerFired);
}

void SpikyMCExternalUpdater::disconnectTimer()
{
    disconnect(&priv->updateTimer, &QTimer::timeout, this, &SpikyMCExternalUpdater::autoCheckTimerFired);
}

void SpikyMCExternalUpdater::autoCheckTimerFired() const
{
    qDebug() << "Auto update Timer fired";
    checkForUpdates(false);
}

void SpikyMCExternalUpdater::offerUpdate(const QString& versionName,
                                       const QString& versionTag,
                                       const QString& releaseNotes,
                                       const bool triggeredByUser) const
{
    priv->settings->beginGroup("skip");
    auto shouldSkip = !triggeredByUser && priv->settings->value(versionTag, false).toBool();
    priv->settings->endGroup();

    if (shouldSkip)
        return;

    UpdateAvailableDialog dlg(BuildConfig.printableVersionString(), versionName, releaseNotes, priv->parent);

    auto result = dlg.exec();
    qDebug() << "offer dlg result" << result;

    priv->settings->beginGroup("skip");
    if (result == UpdateAvailableDialog::Skip) {
        priv->settings->setValue(versionTag, true);
    } else {
        if (result == UpdateAvailableDialog::Install) {
            performUpdate(versionTag);
        }
        priv->settings->remove(versionTag);
    }
    priv->settings->endGroup();
    priv->settings->sync();
}

void SpikyMCExternalUpdater::performUpdate(const QString& versionTag) const
{
    QProcess proc;
    auto exeName = QStringLiteral("%1_updater").arg(BuildConfig.LAUNCHER_APP_BINARY_NAME);
#ifdef Q_OS_WIN32
    exeName.append(".exe");

    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("__COMPAT_LAYER", "RUNASINVOKER");
    proc.setProcessEnvironment(env);
#else
    exeName = QString("bin/%1").arg(exeName);
#endif

    QStringList args = { "--dir", priv->dataDir.absolutePath(), "--install-version", versionTag };
    if (priv->allowBeta) {
        args.append("--pre-release");
    }

    proc.setProgram(priv->appDir.absoluteFilePath(exeName));
    proc.setArguments(args);
    auto result = proc.startDetached();
    if (!result) {
        qDebug() << "Failed to start updater:" << proc.error() << proc.errorString();
        QmlPromptDialog::information(priv->parent, tr("Could not start updater"), proc.errorString());
        return;
    }
    QCoreApplication::exit();
}
