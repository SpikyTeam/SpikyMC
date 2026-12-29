// SPDX-License-Identifier: GPL-3.0-only
/*
 *  SpikyMC - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (C) 2023 TheKodeToad <TheKodeToad@proton.me>
 *  Copyright (C) 2025 Yihe Li <winmikedows@hotmail.com>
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

#include <QQuickWidget>

#include "CreateShortcutDialog.h"
#include "ui/qml/IconListModel.h"
#include "ui/qml/QmlTypes.h"

#include "BaseInstance.h"
#include "DesktopServices.h"
#include "FileSystem.h"
#include "InstanceList.h"
#include "icons/IconList.h"

#include "minecraft/MinecraftInstance.h"
#include "minecraft/ShortcutUtils.h"
#include "minecraft/WorldList.h"
#include "minecraft/auth/AccountList.h"

CreateShortcutDialog::CreateShortcutDialog(MinecraftInstance* instance, QWidget* parent)
    : QDialog(parent)
    , m_instance(instance)
    , m_name(instance->name())
    , m_icon(instance->iconKey())
    , m_icons(new IconListModel(APPLICATION->icons(), this))
{
    setWindowTitle(tr("Create shortcut"));
    setMinimumSize(480, 440);
    resize(620, 520);
    connect(instance, &QObject::destroyed, this, &QDialog::reject);
    auto addDestination = [this](const QString& label, ShortcutTarget target) {
        m_destinations.append(QVariantMap{ { "label", label }, { "target", static_cast<int>(target) } });
    };
    if (!DesktopServices::isFlatpak()) {
        if (!FS::getDesktopDir().isEmpty())
            addDestination(tr("Desktop"), ShortcutTarget::Desktop);
        if (!FS::getApplicationsDir().isEmpty())
            addDestination(tr("Applications"), ShortcutTarget::Applications);
    }
    addDestination(tr("Choose location…"), ShortcutTarget::Other);
    if (instance->traits().contains("feature:is_quick_play_singleplayer")) {
        auto worldList = instance->worldList();
        worldList->update();
        for (const auto& world : worldList->allWorlds()) {
            const auto label = tr("%1 · %2 · %3").arg(world.name(), world.gameType().toTranslatedString(),
                                                       world.lastPlayed().date().toString(Qt::ISODate));
            m_worlds.append(QVariantMap{ { "label", label }, { "name", world.name() }, { "folder", world.folderName() } });
        }
    }
    m_accounts.append(QVariantMap{ { "label", tr("Use launcher default") } });
    auto accounts = APPLICATION->accounts();
    for (int i = 0; i < accounts->count(); ++i) {
        const auto account = accounts->at(i);
        const auto name = account->profileName();
        if (!name.isEmpty())
            m_accounts.append(QVariantMap{ { "label", account->isInUse() ? tr("%1 (in use)").arg(name) : name }, { "name", name } });
    }
    setupMd3Dialog(this, "ShortcutPrompt.qml", "shortcutPrompt", this);
}

CreateShortcutDialog::~CreateShortcutDialog()
{
    delete findChild<QQuickWidget*>(Qt::FindDirectChildrenOnly);
}

void CreateShortcutDialog::setError(const QString& error)
{
    if (m_errorText == error)
        return;
    m_errorText = error;
    emit errorTextChanged();
}

void CreateShortcutDialog::clearError()
{
    setError(QString());
}

void CreateShortcutDialog::createShortcut(const QString& name, const QString& icon, int destination, int account,
                                          int world, const QString& server)
{
    setError(QString());
    if (!m_instance) {
        setError(tr("The instance is no longer available."));
        return;
    }
    if (destination < 0 || destination >= m_destinations.size()) {
        setError(tr("Choose where to save the shortcut."));
        return;
    }
    if (account < 0 || account >= m_accounts.size()) {
        setError(tr("Choose a valid account."));
        return;
    }
    if (world < -1 || world >= m_worlds.size()) {
        setError(tr("Choose a valid world."));
        return;
    }
    if (name.trimmed().isEmpty() || FS::RemoveInvalidFilenameChars(name).trimmed().isEmpty()) {
        setError(tr("Enter a shortcut name."));
        return;
    }
    QString targetString = tr("instance");
    QStringList extraArgs;
    if (world >= 0) {
        targetString = tr("world");
        extraArgs = { "--world", m_worlds.at(world).toMap().value("folder").toString() };
    } else if (!server.trimmed().isEmpty()) {
        targetString = tr("server");
        extraArgs = { "--server", server.trimmed() };
    }
    if (account > 0)
        extraArgs.append({ "--profile", m_accounts.at(account).toMap().value("name").toString() });
    const auto target = static_cast<ShortcutTarget>(m_destinations.at(destination).toMap().value("target").toInt());
    ShortcutUtils::Shortcut args{ m_instance.data(), name, targetString, this, extraArgs, icon, target };
    bool cancelled = false;
    const bool created = target == ShortcutTarget::Desktop ? ShortcutUtils::createInstanceShortcutOnDesktop(args)
                         : target == ShortcutTarget::Applications ? ShortcutUtils::createInstanceShortcutInApplications(args)
                                                                 : ShortcutUtils::createInstanceShortcutInOther(args, &cancelled);
    if (created) {
        accept();
        return;
    }
    if (!cancelled)
        setError(tr("Could not create the shortcut. Check that the destination is writable."));
}
