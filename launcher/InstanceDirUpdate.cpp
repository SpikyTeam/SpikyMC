// SPDX-License-Identifier: GPL-3.0-only
/*
 *  SpikyMC - Minecraft Launcher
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
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "InstanceDirUpdate.h"

#include <QPointer>

#include "Application.h"
#include "FileSystem.h"

#include "InstanceList.h"
#include "ui/qml/QmlPromptDialog.h"

QString askToUpdateInstanceDirName(BaseInstance* instance, const QString& oldName, const QString& newName, QWidget* parent)
{
    if (oldName == newName)
        return QString();

    QString renamingMode = APPLICATION->settings()->get("InstRenamingMode").toString();
    if (renamingMode == "MetadataOnly")
        return QString();

    QPointer<BaseInstance> guard(instance);
    auto oldRoot = instance->instanceRoot();
    auto newDirName = FS::DirNameFromString(newName, APPLICATION->instances()->instanceDirs());
    auto newRoot = FS::PathCombine(QFileInfo(oldRoot).dir().absolutePath(), newDirName);
    if (oldRoot == newRoot)
        return QString();
    if (oldRoot == FS::PathCombine(QFileInfo(oldRoot).dir().absolutePath(), newName))
        return QString();

    // Check for conflict
    if (QDir(newRoot).exists()) {
        QmlPromptDialog::information(parent, QObject::tr("Cannot rename instance folder"),
                                     QObject::tr("The folder %1 already exists.\nOnly the instance name will change.").arg(newRoot));
        return QString();
    }

    if (instance->isRunning()) {
        QmlPromptDialog::information(parent, QObject::tr("Cannot rename instance folder"),
                             QObject::tr("The instance folder cannot be renamed while the instance is running.\n\n"
                                         "Only the instance name will be changed. The folder will keep its current name."));
        return QString();
    }
    if (APPLICATION->instanceInUse(instance->id())) {
        QmlPromptDialog::information(parent, QObject::tr("Instance in use"),
                                     QObject::tr("Only the instance name will change. Close the instance window and finish any launch "
                                                 "before renaming the folder."));
        return {};
    }

    // Ask if we should rename
    if (renamingMode == "AskEverytime") {
        bool remember = false;
        const auto choice = QmlPromptDialog::choose(
            parent, QObject::tr("Rename instance folder?"),
            QObject::tr("Would you also like to rename the instance folder?\n\nCurrent folder: %1\nNew folder: %2")
                .arg(QFileInfo(oldRoot).fileName(), newDirName),
            QObject::tr("Rename folder"), QObject::tr("Keep folder name"), {}, &remember);
        const bool rename = choice == QmlPromptDialog::Choice::Accept;
        if (remember)
            APPLICATION->settings()->set("InstRenamingMode", rename ? "PhysicalDir" : "MetadataOnly");
        if (!rename || !guard)
            return QString();
    }

    // Check for linked instances
    if (!checkLinkedInstances(instance->id(), parent, QObject::tr("Renaming")) || !guard || instance->isRunning() ||
        APPLICATION->instanceInUse(instance->id()))
        return QString();

    // Now we can confirm that a renaming is happening
    if (!instance->syncInstanceDirName(newRoot)) {
        QmlPromptDialog::information(parent, QObject::tr("Cannot rename instance folder"),
                                     QObject::tr("Could not move %1 to %2.\nOnly the instance name will change.").arg(oldRoot, newRoot));
        return QString();
    }
    return newRoot;
}

bool checkLinkedInstances(const QString& id, QWidget* parent, const QString& verb)
{
    auto linkedInstances = APPLICATION->instances()->getLinkedInstancesById(id);
    if (!linkedInstances.empty()) {
        return QmlPromptDialog::confirm(parent, QObject::tr("Linked instances"),
                                        QObject::tr("%1 this instance may break file links in the following instances:\n\n%2")
                                            .arg(verb, linkedInstances.join("\n")),
                                        QObject::tr("Continue"), QObject::tr("Cancel"));
    }
    return true;
}
