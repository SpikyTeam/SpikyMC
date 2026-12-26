// SPDX-License-Identifier: GPL-3.0-only
/*
 *  SpikyMC - Minecraft Launcher
 *  Copyright (c) 2023 Trial97 <alexandru.tripon97@gmail.com>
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
 */

#pragma once

#include <QDialog>
#include <QList>
#include "minecraft/mod/Mod.h"
#include "modplatform/helpers/ExportToModList.h"

class ExportToModListDialog : public QDialog {
    Q_OBJECT
    Q_PROPERTY(int count READ count CONSTANT)

   public:
    explicit ExportToModListDialog(QString name, QList<Resource::Ptr> mods, QWidget* parent = nullptr);
    ~ExportToModListDialog() override;

    int count() const { return m_mods.size(); }
    Q_INVOKABLE QString render(int format, bool authors, bool url, bool version, bool filename, const QString& pattern) const;
    Q_INVOKABLE void copy(const QString& text);
    Q_INVOKABLE void save(int format, const QString& text);

   private:
    QList<Resource::Ptr> m_snapshot;
    QList<Mod*> m_mods;
    QString m_name;
};
