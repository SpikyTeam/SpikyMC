// SPDX-FileCopyrightText: 2022 Sefa Eyeoglu <contact@scrumplex.net>
// SPDX-FileCopyrightText: 2022 Rachel Powers <508861+Ryex@users.noreply.github.com>
// SPDX-FileCopyrightText: 2022 kumquat-ir <66188216+kumquat-ir@users.noreply.github.com>
//
// SPDX-License-Identifier: GPL-3.0-only

/*
 *  SpikyMC - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (C) 2022 Rachel Powers <508861+Ryex@users.noreply.github.com>
 *  Copyright (C) 2022 kumquat-ir <66188216+kumquat-ir@users.noreply.github.com>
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
#include <QFileSystemWatcher>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include "tasks/ConcurrentTask.h"

class QQuickWidget;

struct BlockedMod {
    QString name;
    QString websiteUrl;
    QString hash;
    bool matched;
    QString localPath;
    QString targetFolder;
    bool disabled = false;
    bool move = false;
};

class BlockedModsDialog : public QDialog {
    Q_OBJECT

    Q_PROPERTY(QString description READ description CONSTANT)
    Q_PROPERTY(QVariantList mods READ mods NOTIFY modsChanged)
    Q_PROPERTY(QStringList watchedFolders READ watchedFolders NOTIFY watchedFoldersChanged)
    Q_PROPERTY(bool allMatched READ allMatched NOTIFY modsChanged)
    Q_PROPERTY(int missingCount READ missingCount NOTIFY modsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

   public:
    BlockedModsDialog(QWidget* parent, const QString& title, const QString& text, QList<BlockedMod>& mods, QString hash_type = "sha1");
    ~BlockedModsDialog() override;

    QString description() const { return m_description; }
    QVariantList mods() const;
    QStringList watchedFolders() const;
    bool allMatched() const;
    int missingCount() const;
    bool busy() const;

    Q_INVOKABLE void openAll(bool missingOnly);
    Q_INVOKABLE void openUrl(const QString& url);
    Q_INVOKABLE void addDownloadFolder();
    Q_INVOKABLE void addDroppedUrls(const QVariantList& urls);
    Q_INVOKABLE void confirm();
    Q_INVOKABLE void cancel();

   signals:
    void modsChanged();
    void watchedFoldersChanged();
    void busyChanged();

   public slots:
    void reject() override;

   private slots:
    void update();
    void directoryChanged(const QString& path);
    void hashTaskFinished();

   private:
    void buildUi();
    void setupWatch();
    void watchPath(const QString& path, bool watch_recursive = false);
    void scanPaths();
    void scanPath(const QString& path, bool start_task);
    void addHashTask(const QString& path);
    void buildHashTask(const QString& path);
    void checkMatchHash(const QString& hash, const QString& path);
    void validateMatchedMods();
    void runHashTask();
    bool checkValidPath(const QString& path);

    QList<BlockedMod>& m_mods;
    QFileSystemWatcher m_watcher;
    shared_qobject_ptr<ConcurrentTask> m_hashingTask;
    QSet<QString> m_pendingHashPaths;
    bool m_rehashPending = false;
    QString m_hashType;
    QString m_description;
    QQuickWidget* m_quick = nullptr;
};

QDebug operator<<(QDebug debug, const BlockedMod& m);
