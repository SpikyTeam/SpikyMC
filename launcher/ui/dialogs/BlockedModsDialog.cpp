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

#include "BlockedModsDialog.h"

#include <algorithm>

#include <QDebug>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickWidget>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariantMap>

#include "Application.h"
#include "ui/qml/QmlTypes.h"
#include "modplatform/helpers/HashUtils.h"
#include "settings/SettingsObject.h"

BlockedModsDialog::BlockedModsDialog(QWidget* parent,
                                     const QString& title,
                                     const QString& text,
                                     QList<BlockedMod>& mods,
                                     QString hash_type)
    : QDialog(parent), m_mods(mods), m_hashType(std::move(hash_type)), m_description(text)
{
    setWindowTitle(title);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setAcceptDrops(true);

    m_hashingTask = shared_qobject_ptr<ConcurrentTask>(
        new ConcurrentTask(QStringLiteral("MakeHashesTask"), APPLICATION->settings()->get("NumberOfConcurrentTasks").toInt()));
    connect(m_hashingTask.get(), &Task::finished, this, &BlockedModsDialog::hashTaskFinished);

    buildUi();

    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &BlockedModsDialog::directoryChanged);

    qDebug() << "[Blocked Mods Dialog] Mods List:" << mods;

    // Defer setup of file system watchers until after the dialog is shown,
    // matching the legacy dialog's behaviour on platforms with permission prompts.
    QTimer::singleShot(0, this, [this] {
        setupWatch();
        scanPaths();
        update();
    });
}

BlockedModsDialog::~BlockedModsDialog()
{
    m_watcher.disconnect(this);
    if (m_hashingTask) {
        m_hashingTask->disconnect(this);
        if (m_hashingTask->isRunning())
            m_hashingTask->abort();
    }
}

void BlockedModsDialog::buildUi()
{
    registerMd3Types();

    m_quick = new QQuickWidget(this);
    m_quick->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quick->setClearColor(Qt::transparent);
    configureMd3Engine(m_quick->engine());
    m_quick->rootContext()->setContextProperty(QStringLiteral("blockedMods"), this);

    connect(m_quick, &QQuickWidget::statusChanged, this, [this](QQuickWidget::Status status) {
        if (status != QQuickWidget::Error)
            return;
        for (const auto& error : m_quick->errors())
            qWarning().noquote() << "QML error:" << error.toString();
    });

    m_quick->setSource(QUrl(QStringLiteral("qrc:/qml/BlockedModsPrompt.qml")));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_quick);

    setMinimumSize(620, 440);
    resize(820, 620);
}

QVariantList BlockedModsDialog::mods() const
{
    QVariantList result;
    result.reserve(m_mods.size());
    for (const auto& mod : m_mods) {
        QVariantMap entry;
        entry.insert(QStringLiteral("name"), mod.name);
        entry.insert(QStringLiteral("websiteUrl"), mod.websiteUrl);
        entry.insert(QStringLiteral("hash"), mod.hash);
        entry.insert(QStringLiteral("matched"), mod.matched);
        entry.insert(QStringLiteral("localPath"), mod.localPath);
        result.append(entry);
    }
    return result;
}

QStringList BlockedModsDialog::watchedFolders() const
{
    return m_watcher.directories();
}

bool BlockedModsDialog::allMatched() const
{
    return std::ranges::all_of(m_mods, [](const auto& mod) { return mod.matched; });
}

int BlockedModsDialog::missingCount() const
{
    return static_cast<int>(std::ranges::count_if(m_mods, [](const auto& mod) { return !mod.matched; }));
}

bool BlockedModsDialog::busy() const
{
    return m_hashingTask && m_hashingTask->isRunning();
}

void BlockedModsDialog::confirm()
{
    if (busy())
        return;
    accept();
}

void BlockedModsDialog::cancel()
{
    if (busy())
        return;
    reject();
}

void BlockedModsDialog::reject()
{
    if (busy())
        return;
    QDialog::reject();
}

void BlockedModsDialog::openUrl(const QString& url)
{
    if (busy() || url.isEmpty())
        return;
    QDesktopServices::openUrl(QUrl(url));
}

void BlockedModsDialog::openAll(bool missingOnly)
{
    if (busy())
        return;
    for (const auto& mod : m_mods) {
        if (!missingOnly || !mod.matched)
            openUrl(mod.websiteUrl);
    }
}

void BlockedModsDialog::addDownloadFolder()
{
    if (busy())
        return;
    const QString dir =
        QFileDialog::getExistingDirectory(this, tr("Select directory where you downloaded the mods"),
                                          QStandardPaths::writableLocation(QStandardPaths::DownloadLocation),
                                          QFileDialog::ShowDirsOnly);
    if (dir.isEmpty())
        return;
    qDebug() << "[Blocked Mods Dialog] Adding watch path:" << dir;
    m_watcher.addPath(dir);
    emit watchedFoldersChanged();
    scanPath(dir, true);
    update();
}

void BlockedModsDialog::addDroppedUrls(const QVariantList& urls)
{
    if (busy())
        return;
    for (const auto& value : urls) {
        QUrl url = value.toUrl();
        if (!url.isValid())
            url = QUrl(value.toString());
        if (url.scheme().isEmpty())  // ensure isLocalFile() works correctly
            url.setScheme(QStringLiteral("file"));
        if (!url.isLocalFile())
            continue;

        const QString filePath = url.toLocalFile();
        qDebug() << "[Blocked Mods Dialog] Dropped file:" << filePath;
        addHashTask(filePath);

        const QFileInfo file(filePath);
        const QString path = file.absolutePath();
        qDebug() << "[Blocked Mods Dialog] Adding watch path:" << path;
        m_watcher.addPath(path);
    }
    emit watchedFoldersChanged();
    scanPaths();
    update();
}

/// @brief update UI with current status of the blocked mod detection
void BlockedModsDialog::update()
{
    emit modsChanged();
    emit watchedFoldersChanged();
    emit busyChanged();

    if (!busy() && allMatched())
        accept();
}

/// @brief Signal fired when a watched directory has changed
void BlockedModsDialog::directoryChanged(const QString& path)
{
    qDebug() << "[Blocked Mods Dialog] Directory changed:" << path;
    validateMatchedMods();
    scanPath(path, true);
    update();
}

/// @brief add the user downloads folder and the global mods folder to the file system watcher
void BlockedModsDialog::setupWatch()
{
    const QString downloadsFolder = APPLICATION->settings()->get("DownloadsDir").toString();
    const QString modsFolder = APPLICATION->settings()->get("CentralModsDir").toString();
    const bool downloadsFolderWatchRecursive = APPLICATION->settings()->get("DownloadsDirWatchRecursive").toBool();
    watchPath(downloadsFolder, downloadsFolderWatchRecursive);
    watchPath(modsFolder, true);
}

void BlockedModsDialog::watchPath(const QString& path, bool watch_recursive)
{
    const auto to_watch = QFileInfo(path);
    if (!to_watch.isReadable()) {
        qWarning() << "[Blocked Mods Dialog] Failed to add Watch Path (unable to read):" << path;
        return;
    }
    const auto to_watch_path = to_watch.canonicalFilePath();
    if (to_watch_path.isEmpty())
        return;
    if (m_watcher.directories().contains(to_watch_path))
        return;  // don't watch the same path twice (no loops!)

    qDebug() << "[Blocked Mods Dialog] Adding Watch Path:" << path;
    m_watcher.addPath(to_watch_path);

    if (!to_watch.isDir() || !watch_recursive)
        return;

    QDirIterator it(to_watch_path, QDir::Filter::Dirs | QDir::Filter::NoDotAndDotDot, QDirIterator::NoIteratorFlags);
    while (it.hasNext()) {
        const QString watch_dir = QDir(it.next()).canonicalPath();  // resolve symlinks and relative paths
        watchPath(watch_dir, watch_recursive);
    }
}

/// @brief scan all watched folders
void BlockedModsDialog::scanPaths()
{
    for (const auto& dir : m_watcher.directories())
        scanPath(dir, false);
    runHashTask();
}

/// @brief Scan the directory at path, skip paths that do not contain a file name
///        of a blocked mod we are looking for
void BlockedModsDialog::scanPath(const QString& path, bool start_task)
{
    QDirIterator scan_it(path, QDir::Filter::Files | QDir::Filter::Hidden, QDirIterator::NoIteratorFlags);
    while (scan_it.hasNext()) {
        const QString file = scan_it.next();
        if (!checkValidPath(file))
            continue;
        addHashTask(file);
    }

    if (start_task)
        runHashTask();
}

/// @brief add a hashing task for the file located at path, add the path to the pending set if the hashing task is already running
void BlockedModsDialog::addHashTask(const QString& path)
{
    qDebug() << "[Blocked Mods Dialog] adding a Hash task for" << path << "to the pending set.";
    m_pendingHashPaths.insert(path);
}

/// @brief add a hashing task for the file located at path and connect it to check that hash against
///        our blocked mods list
void BlockedModsDialog::buildHashTask(const QString& path)
{
    auto hash_task = Hashing::createHasher(path, m_hashType);

    qDebug() << "[Blocked Mods Dialog] Creating Hash task for path:" << path;

    connect(hash_task.get(), &Task::succeeded, this, [this, hash_task, path] { checkMatchHash(hash_task->getResult(), path); });
    connect(hash_task.get(), &Task::failed, this, [path](const QString&) { qDebug() << "Failed to hash path:" << path; });

    m_hashingTask->addTask(hash_task);
}

/// @brief check if the computed hash for the provided path matches a blocked mod we are looking for
void BlockedModsDialog::checkMatchHash(const QString& hash, const QString& path)
{
    bool match = false;

    qDebug() << "[Blocked Mods Dialog] Checking for match on hash:" << hash << "| From path:" << path;

    const auto downloadDir = QFileInfo(APPLICATION->settings()->get("DownloadsDir").toString()).absoluteFilePath();
    const auto moveFiles = APPLICATION->settings()->get("MoveModsFromDownloadsDir").toBool();
    for (auto& mod : m_mods) {
        if (mod.matched)
            continue;
        if (mod.hash.compare(hash, Qt::CaseInsensitive) == 0) {
            mod.matched = true;
            mod.localPath = path;
            if (moveFiles)
                mod.move = QFileInfo(path).absoluteFilePath().startsWith(downloadDir);
            match = true;

            qDebug() << "[Blocked Mods Dialog] Hash match found:" << mod.name << hash << "| From path:" << path;
            break;
        }
    }

    if (match)
        update();
}

/// @brief Check if the name of the file at path matches the name of a blocked mod we are searching for
bool BlockedModsDialog::checkValidPath(const QString& path)
{
    const QFileInfo file = QFileInfo(path);
    const QString filename = file.fileName();

    auto compare = [](const QString& fsFilename, const QString& metadataFilename) {
        return metadataFilename.compare(fsFilename, Qt::CaseInsensitive) == 0;
    };

    // super lax compare (but not fuzzy)
    // convert to lowercase
    // convert all separators to whitespace
    // simplify sequence of internal whitespace to a single space
    // effectively compare two strings ignoring all separators and case
    auto laxCompare = [](QString fsfilename, QString metadataFilename) {
        const QList<QChar> allowedSeperators = { '-', '+', '.', '_' };

        auto fsName = fsfilename.toLower();
        auto metaName = metadataFilename.toLower();

        for (auto sep : allowedSeperators) {
            fsName = fsName.replace(sep, ' ');
            metaName = metaName.replace(sep, ' ');
        }

        fsName = fsName.simplified();
        metaName = metaName.simplified();

        return fsName.compare(metaName) == 0;
    };

    const auto downloadDir = QFileInfo(APPLICATION->settings()->get("DownloadsDir").toString()).absoluteFilePath();
    const auto moveFiles = APPLICATION->settings()->get("MoveModsFromDownloadsDir").toBool();
    for (auto& mod : m_mods) {
        if (compare(filename, mod.name)) {
            // if the mod is not yet matched and doesn't have a hash then
            // just match it with the file that has the exact same name
            if (!mod.matched && mod.hash.isEmpty()) {
                mod.matched = true;
                mod.localPath = path;
                if (moveFiles)
                    mod.move = QFileInfo(path).absoluteFilePath().startsWith(downloadDir);
                return false;
            }
            qDebug() << "[Blocked Mods Dialog] Name match found:" << mod.name << "| From path:" << path;
            return true;
        }
        if (laxCompare(filename, mod.name)) {
            qDebug() << "[Blocked Mods Dialog] Lax name match found:" << mod.name << "| From path:" << path;
            return true;
        }
    }

    return false;
}

/// @brief ensure matched file paths still exist
void BlockedModsDialog::validateMatchedMods()
{
    bool changed = false;
    for (auto& mod : m_mods) {
        if (mod.matched) {
            const QFileInfo file = QFileInfo(mod.localPath);
            if (!file.exists() || !file.isFile()) {
                qDebug() << "[Blocked Mods Dialog] File" << mod.localPath << "for mod" << mod.name
                         << "has vanished! marking as not matched.";
                mod.localPath.clear();
                mod.matched = false;
                changed = true;
            }
        }
    }
    if (changed)
        update();
}

/// @brief run hash task or mark a pending run if it is already running
void BlockedModsDialog::runHashTask()
{
    if (!m_hashingTask->isRunning()) {
        m_rehashPending = false;

        if (!m_pendingHashPaths.isEmpty()) {
            qDebug() << "[Blocked Mods Dialog] there are pending hash tasks, building and running tasks";

            auto path = m_pendingHashPaths.begin();
            while (path != m_pendingHashPaths.end()) {
                buildHashTask(*path);
                path = m_pendingHashPaths.erase(path);
            }

            m_hashingTask->start();
            emit busyChanged();
        }
    } else {
        qDebug() << "[Blocked Mods Dialog] queueing another run of the hashing task";
        qDebug() << "[Blocked Mods Dialog] pending hash tasks:" << m_pendingHashPaths;
        m_rehashPending = true;
    }
}

void BlockedModsDialog::hashTaskFinished()
{
    qDebug() << "[Blocked Mods Dialog] All hash tasks finished";
    if (m_rehashPending) {
        qDebug() << "[Blocked Mods Dialog] task finished with a rehash pending, rerunning";
        runHashTask();
    } else {
        update();
    }
}

/// qDebug print support for the BlockedMod struct
QDebug operator<<(QDebug debug, const BlockedMod& m)
{
    QDebugStateSaver saver(debug);

    debug.nospace() << "{ name: " << m.name << ", websiteUrl: " << m.websiteUrl << ", hash: " << m.hash << ", matched: " << m.matched
                    << ", localPath: " << m.localPath << "}";

    return debug;
}
