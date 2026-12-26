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
#pragma once

#include <QDialog>

class UpdateAvailableDialog : public QDialog {
    Q_OBJECT
    Q_PROPERTY(QString headline MEMBER m_headline CONSTANT)
    Q_PROPERTY(QString summary MEMBER m_summary CONSTANT)
    Q_PROPERTY(QString notes MEMBER m_notes CONSTANT)

   public:
    enum ResultCode {
        Install = 10,
        DontInstall = 11,
        Skip = 12,
    };

    explicit UpdateAvailableDialog(const QString& currentVersion,
                                   const QString& availableVersion,
                                   const QString& releaseNotes,
                                   QWidget* parent = 0);
    ~UpdateAvailableDialog() override;
    Q_INVOKABLE void install() { done(Install); }
    Q_INVOKABLE void later() { done(DontInstall); }
    Q_INVOKABLE void skip() { done(Skip); }

   private:
    QString m_headline;
    QString m_summary;
    QString m_notes;
};
