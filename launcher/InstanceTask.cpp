#include "InstanceTask.h"
#include <QApplication>
#include <QDir>

#include "Application.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/MinecraftLoadAndCheck.h"
#include "settings/SettingsObject.h"
#include "tasks/SequentialTask.h"
#include "ui/qml/QmlPromptDialog.h"

InstanceNameChange askForChangingInstanceName(QWidget* parent, const QString& oldName, const QString& newName)
{
    if (QmlPromptDialog::confirm(parent, QObject::tr("Update instance name?"),
                                 QObject::tr("The instance name includes the previous version.\n\nCurrent name: %1\nNew name: %2")
                                     .arg(oldName, newName),
                                 QObject::tr("Update name"), QObject::tr("Keep name"))) {
        return InstanceNameChange::ShouldChange;
    }
    return InstanceNameChange::ShouldKeep;
}

ShouldUpdate askIfShouldUpdate(QWidget* parent, const QString& originalVersionName)
{
    if (APPLICATION->settings()->get("SkipModpackUpdatePrompt").toBool()) {
        return ShouldUpdate::SkipUpdating;
    }

    const auto choice = QmlPromptDialog::choose(
        parent, QObject::tr("Modpack already installed"),
        QObject::tr("An instance already uses this modpack%1. Update it or create a separate instance?\n\n"
                    "Back up important data before updating. An update can damage worlds or overwrite settings.")
            .arg(originalVersionName),
        QObject::tr("Update existing"), QObject::tr("Create new"), QObject::tr("Cancel"));
    if (choice == QmlPromptDialog::Choice::Accept) {
        return ShouldUpdate::Update;
    }
    if (choice == QmlPromptDialog::Choice::Alternative) {
        return ShouldUpdate::SkipUpdating;
    }
    return ShouldUpdate::Cancel;
}

QString InstanceTask::name() const
{
    if (!m_modifiedName.isEmpty()) {
        return modifiedName();
    }
    if (!m_originalVersion.isEmpty()) {
        return QString("%1 %2").arg(m_originalName, m_originalVersion);
    }

    return m_originalName;
}

QString InstanceTask::originalName() const
{
    return m_originalName;
}

QString InstanceTask::modifiedName() const
{
    if (!m_modifiedName.isEmpty()) {
        return m_modifiedName;
    }
    return m_originalName;
}

QString InstanceTask::version() const
{
    return m_originalVersion;
}

void InstanceTask::setOriginalName(const QString& name, const QString& version)
{
    m_originalName = name;
    m_originalVersion = version;
}
void InstanceTask::setOverride(bool override, const QString& instanceIdToOverride)
{
    m_overrideExisting = override;
    if (!instanceIdToOverride.isEmpty()) {
        m_originalInstanceId = instanceIdToOverride;
    }
}

ShouldDeleteSaves askIfShouldDeleteSaves(QWidget* parent)
{
    const bool remove = QmlPromptDialog::confirm(
        parent, QObject::tr("Delete existing saves?"),
        QObject::tr("An earlier version of this modpack installed save files. Remove those saves during this update?"),
        QObject::tr("Delete saves"), QObject::tr("Keep saves"), true);
    return remove ? ShouldDeleteSaves::Yes : ShouldDeleteSaves::No;
}

void InstanceTask::scheduleToDelete(QWidget* parent, const QDir& dir, const QString& path, bool checkDisabled)
{
    if (path.isEmpty()) {
        return;
    }
    if (path.startsWith("saves/")) {
        if (m_shouldDeleteSaves == ShouldDeleteSaves::NotAsked) {
            m_shouldDeleteSaves = askIfShouldDeleteSaves(parent);
        }
        if (m_shouldDeleteSaves == ShouldDeleteSaves::No) {
            return;
        }
    }
    qDebug() << "Scheduling" << path << "for removal";
    m_filesToRemove.append(dir.absoluteFilePath(path));
    if (checkDisabled) {
        if (path.endsWith(".disabled")) {  // remove it if it was enabled/disabled by user
            m_filesToRemove.append(dir.absoluteFilePath(path.chopped(9)));
        } else {
            m_filesToRemove.append(dir.absoluteFilePath(path + ".disabled"));
        }
    }
}

void InstanceTask::downloadFiles(MinecraftInstance* inst)
{
    if (!APPLICATION->settings()->get("DownloadGameFilesDuringInstanceCreation").toBool()) {
        emitSucceeded();
        return;
    }
    setAbortable(true);
    setAbortButtonText(tr("Skip"));
    qDebug() << "Downloading game files";

    auto updateTasks = inst->createUpdateTask();
    if (updateTasks.isEmpty()) {
        emitSucceeded();
        return;
    }
    auto task = makeShared<SequentialTask>();
    task->addTask(makeShared<MinecraftLoadAndCheck>(inst, Net::Mode::Online));
    for (const auto& t : updateTasks) {
        task->addTask(t);
    }
    connect(task.get(), &Task::finished, this, [this] {
        if (!isRunning()) {
            return;
        }
        if (m_gameFilesTask->getState() == Task::State::Failed) {
            const auto reason = m_gameFilesTask->failReason();
            QMetaObject::invokeMethod(qApp, [reason] {
                QmlPromptDialog::information(QApplication::activeWindow(), tr("Game files unavailable"),
                                             tr("Could not download game files: %1").arg(reason));
            }, Qt::QueuedConnection);
        }
        emitSucceeded();
    });
    propagateFromOther(task.get());
    setDetails(tr("Downloading game files"));

    m_gameFilesTask = task;
    m_gameFilesTask->start();
}

bool InstanceTask::abort()
{
    if (!canAbort()) {
        return false;
    }

    if (m_gameFilesTask) {
        return m_gameFilesTask->abort();
    }

    return Task::abort();
}
