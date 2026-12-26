// SPDX-License-Identifier: GPL-3.0-only
/*
 *  SpikyMC - Minecraft Launcher
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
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
 *      Copyright 2020-2021 Jamie Mansfield <jmansfield@cadixdev.org>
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

#include "AtlUserInteractionSupportImpl.h"
#include "ui/qml/QmlPromptDialog.h"

#include "AtlOptionalModDialog.h"
#include "ui/qml/QmlTypes.h"
#include "meta/VersionList.h"

AtlUserInteractionSupportImpl::AtlUserInteractionSupportImpl(QWidget* parent) : m_parent(parent) {}

std::optional<QList<QString>> AtlUserInteractionSupportImpl::chooseOptionalMods(const ATLauncher::PackVersion& version,
                                                                                QList<ATLauncher::VersionMod> mods)
{
    AtlOptionalModDialog optionalModDialog(m_parent, version, mods);
    auto result = optionalModDialog.exec();
    if (result == QDialog::Rejected) {
        return {};
    }
    return optionalModDialog.getResult();
}

QString AtlUserInteractionSupportImpl::chooseVersion(Meta::VersionList::Ptr vlist, QString minecraftVersion)
{
    QDialog dialog(m_parent);
    dialog.setWindowTitle(tr("Choose loader version"));
    dialog.resize(540, 520);
    dialog.setMinimumSize(400, 340);
    auto* versions = new AtlLoaderVersions(&dialog);
    versions->setTypeFilterEnabled(false);
    versions->setParentVersion(minecraftVersion);
    versions->setParentFilterAllowsEmpty(false);
    versions->setFilterByParent(!minecraftVersion.isEmpty());
    versions->setSourceModel(vlist.get());
    if (versions->empty()) {
        QmlPromptDialog::information(m_parent, dialog.windowTitle(),
                                     minecraftVersion.isEmpty() ? tr("No loader versions are available.")
                                                                : tr("No loader versions are available for Minecraft %1.").arg(minecraftVersion));
        return {};
    }
    QString result;
    connect(versions, &AtlLoaderVersions::selected, &dialog, [&](const QString& version) {
        if (versions->containsVersion(version)) {
            result = version;
            dialog.accept();
        }
    });
    connect(versions, &AtlLoaderVersions::cancelled, &dialog, &QDialog::reject);
    setupMd3Dialog(&dialog, "AtlLoaderPrompt.qml", "loaderVersions", versions);
    dialog.exec();
    return result;
}

void AtlUserInteractionSupportImpl::displayMessage(QString message)
{
    QmlPromptDialog::information(m_parent, tr("Installing"), message);
}
