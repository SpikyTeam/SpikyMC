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

#include "UpdateAvailableDialog.h"
#include <QQuickWidget>
#include "BuildConfig.h"
#include "ui/qml/QmlTypes.h"

UpdateAvailableDialog::UpdateAvailableDialog(const QString& currentVersion,
                                             const QString& availableVersion,
                                             const QString& releaseNotes,
                                             QWidget* parent)
    : QDialog(parent)
    , m_headline(tr("A new version of %1 is available").arg(BuildConfig.LAUNCHER_DISPLAYNAME))
    , m_summary(tr("Installed: %1    Available: %2").arg(currentVersion, availableVersion))
    , m_notes(releaseNotes)
{
    setWindowTitle(tr("Update available"));
    setMinimumSize(520, 360);
    resize(720, 560);
    setupMd3Dialog(this, QStringLiteral("UpdatePrompt.qml"), QStringLiteral("updatePrompt"), this);
}

UpdateAvailableDialog::~UpdateAvailableDialog()
{
    // Release bindings while this dialog still provides the QML context.
    delete findChild<QQuickWidget*>(Qt::FindDirectChildrenOnly);
}
