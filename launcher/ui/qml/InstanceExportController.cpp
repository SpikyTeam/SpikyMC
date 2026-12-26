// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML controller for exporting an instance to a zip archive.
 */

#include "InstanceExportController.h"
#include "QmlPromptDialog.h"

#include <algorithm>
#include <functional>

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include "minecraft/MinecraftInstance.h"
#include "minecraft/Component.h"
#include "minecraft/PackProfile.h"
#include "minecraft/mod/ResourceFolderModel.h"
#include "modplatform/flame/FlamePackExportTask.h"
#include "modplatform/modrinth/ModrinthPackExportTask.h"
#include <QTimer>

#include "Application.h"
#include "BaseInstance.h"
#include "DesktopServices.h"
#include "FileSystem.h"
#include "InstanceList.h"
#include "MMCZip.h"
#include "archive/ExportToZipTask.h"
#include "icons/IconList.h"
#include "icons/MMCIcon.h"

namespace {
QString cleanRelativePath(const QString& path)
{
    QString clean = QDir::fromNativeSeparators(path);
    while (clean.startsWith(QStringLiteral("./")))
        clean.remove(0, 2);
    while (clean.endsWith(QLatin1Char('/')))
        clean.chop(1);
    return clean;
}

bool pathCovers(const QString& cover, const QString& path)
{
    return cover == path || path.startsWith(cover + QLatin1Char('/'));
}
}  // namespace

InstanceExportModel::InstanceExportModel(QObject* parent) : QAbstractListModel(parent) {}

int InstanceExportModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

int InstanceExportModel::checkStateAt(int rowIndex) const
{
    if (rowIndex < 0 || rowIndex >= m_rows.size())
        return 0;
    const QString& path = m_rows.at(rowIndex).path;
    QStringList descendants;
    for (const QString& blocked : m_blocked) {
        if (pathCovers(blocked, path))
            return 0;
        if (blocked.startsWith(path + QLatin1Char('/')))
            descendants.append(blocked);
    }
    return descendants.isEmpty() ? 1 : 2;
}

QVariant InstanceExportModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const Row& row = m_rows.at(index.row());
    switch (role) {
        case NameRole:
            return row.name;
        case PathRole:
            return row.path;
        case DepthRole:
            return row.depth;
        case IsDirRole:
            return row.isDir;
        case CheckStateRole:
            return checkStateAt(index.row());
        default:
            return {};
    }
}

QHash<int, QByteArray> InstanceExportModel::roleNames() const
{
    return {
        { NameRole, "name" },
        { PathRole, "path" },
        { DepthRole, "depth" },
        { IsDirRole, "isDir" },
        { CheckStateRole, "checkState" },
    };
}

void InstanceExportModel::setRows(QVector<Row> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
    emit countChanged();
}

void InstanceExportModel::setBlockedPaths(const QSet<QString>& blocked)
{
    m_blocked = blocked;
    if (!m_rows.isEmpty())
        emit dataChanged(index(0, 0), index(static_cast<int>(m_rows.size()) - 1, 0), { CheckStateRole });
    emit changed();
}

void InstanceExportModel::toggle(int rowIndex)
{
    if (rowIndex < 0 || rowIndex >= m_rows.size())
        return;
    const QString path = m_rows.at(rowIndex).path;
    const int state = checkStateAt(rowIndex);
    if (state == 1) {
        for (auto it = m_blocked.begin(); it != m_blocked.end();) {
            if (pathCovers(path, *it))
                it = m_blocked.erase(it);
            else
                ++it;
        }
        m_blocked.insert(path);
    } else {
        for (auto it = m_blocked.begin(); it != m_blocked.end();) {
            if (pathCovers(*it, path) || pathCovers(path, *it))
                it = m_blocked.erase(it);
            else
                ++it;
        }
    }
    if (!m_rows.isEmpty())
        emit dataChanged(index(0, 0), index(static_cast<int>(m_rows.size()) - 1, 0), { CheckStateRole });
    emit changed();
}

InstanceExportController::InstanceExportController(QWidget* parentWidget, QObject* parent)
    : QObject(parent), m_parentWidget(parentWidget), m_model(new InstanceExportModel(this))
{
    connect(m_model, &InstanceExportModel::changed, this, &InstanceExportController::summaryChanged);
}

InstanceExportController::~InstanceExportController()
{
    if (m_task) {
        m_task->disconnect(this);
        if (m_task->isRunning())
            m_task->abort();
        m_task.reset();
    }
}

QString InstanceExportController::summary() const
{
    int totalFiles = 0;
    int includedFiles = 0;
    for (int i = 0; i < m_model->count(); ++i) {
        // Files only; directories are containers for the count.
        // The model does not expose rows directly, so inspect via a temporary index.
        const QModelIndex idx = m_model->index(i, 0);
        if (idx.data(InstanceExportModel::IsDirRole).toBool())
            continue;
        ++totalFiles;
        if (m_model->checkStateAt(i) == 1)
            ++includedFiles;
    }
    return tr("%1 of %2 files included").arg(includedFiles).arg(totalFiles);
}

void InstanceExportController::openFor(const QString& instanceId)
{
    if (m_busy)
        return;
    auto* instance = APPLICATION->instances()->getInstanceById(instanceId);
    if (!instance)
        return;
    m_instance = instance;
    instance->loadSpecificSettings();
    m_packMode = false;
    m_indexDirs.clear();
    m_instanceId = instance->id();
    m_instanceName = instance->name();
    const QString root = instance->instanceRoot();
    m_gamePrefix = cleanRelativePath(QDir(root).relativeFilePath(instance->gameRoot()));
    if (m_gamePrefix == QStringLiteral("."))
        m_gamePrefix.clear();

    loadIgnoreFile();
    buildRows();
    instanceChanged();
    summaryChanged();
}

QVariantMap InstanceExportController::packDefaults() const
{
    if (!m_instance)
        return {};
    auto settings = m_instance->settings();
    const int memory = settings->get("ExportRecommendedRAM").toInt();
    return { { "name", settings->get("ExportName") }, { "version", settings->get("ExportVersion") },
             { "summary", settings->get("ExportSummary") }, { "author", settings->get("ExportAuthor") },
             { "optional", settings->get("ExportOptionalFiles") }, { "useMemory", memory > 0 },
             { "memory", memory > 0 ? memory : qBound(8, settings->get("MaxMemAlloc").toInt(), 12288) } };
}

void InstanceExportController::setPackMode(bool enabled)
{
    if (m_busy || !m_instance || enabled == m_packMode)
        return;
    m_packMode = enabled;
    m_indexDirs.clear();
    if (enabled) {
        const QDir root(m_instance->instanceRoot());
        for (auto* model : m_instance->resourceLists()) {
            if (model && model->dir() != model->indexDir())
                m_indexDirs.insert(root.relativeFilePath(model->indexDir().absolutePath()));
        }
    }
    buildRows();
    emit summaryChanged();
}

void InstanceExportController::close()
{
    if (!m_instance || m_busy)
        return;
    saveIgnoreFile();
}

void InstanceExportController::toggleRow(int row)
{
    if (m_busy)
        return;
    m_model->toggle(row);
}

QString InstanceExportController::ignoreFilePath() const
{
    if (!m_instance)
        return {};
    return FS::PathCombine(m_instance->instanceRoot(), QStringLiteral(".packignore"));
}

void InstanceExportController::loadIgnoreFile()
{
    QSet<QString> blocked;
    QFile file(ignoreFilePath());
    if (file.open(QIODevice::ReadOnly)) {
        const QString data = QString::fromUtf8(file.readAll());
        for (const QString& line : data.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const QString path = cleanRelativePath(line.trimmed());
            if (!path.isEmpty())
                blocked.insert(path);
        }
    }
    m_model->setBlockedPaths(blocked);
}

void InstanceExportController::saveIgnoreFile()
{
    if (!m_instance)
        return;
    QStringList paths = m_model->blockedPaths().values();
    std::sort(paths.begin(), paths.end());
    const QByteArray data = paths.join(QLatin1Char('\n')).toUtf8();
    const auto result = FS::write(ignoreFilePath(), data);
    if (!result)
        qWarning() << "Failed to write .packignore:" << result.error();
}

bool InstanceExportController::isAlwaysIgnored(const QString& relativePath, const QFileInfo& info) const
{
    if (info.fileName() == QStringLiteral(".DS_Store") || info.fileName() == QStringLiteral("thumbs.db") ||
        info.fileName() == QStringLiteral("Thumbs.db"))
        return true;

    if (info.isSymLink() || (m_packMode && info.fileName().endsWith(".pw.toml")))
        return true;
    for (const auto& dir : m_indexDirs)
        if (pathCovers(dir, relativePath))
            return true;
    static const QStringList ignored = { QStringLiteral("logs"), QStringLiteral("crash-reports"), QStringLiteral(".cache"),
                                        QStringLiteral(".fabric"), QStringLiteral(".quilt") };
    for (const QString& name : ignored) {
        const QString ignoredPath = m_gamePrefix.isEmpty() ? name : m_gamePrefix + QLatin1Char('/') + name;
        if (pathCovers(ignoredPath, relativePath))
            return true;
    }
    return false;
}

void InstanceExportController::buildRows()
{
    QVector<InstanceExportModel::Row> rows;
    if (!m_instance)
        return;

    const QDir rootDir(m_packMode ? m_instance->gameRoot() : m_instance->instanceRoot());

    std::function<void(const QDir&, const QString&, int)> visit =
        [&](const QDir& dir, const QString& relative, int depth) {
            const QFileInfoList entries = dir.entryInfoList(
                QDir::AllEntries | QDir::NoDotAndDotDot | QDir::AllDirs | QDir::Hidden,
                QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
            for (const QFileInfo& entry : entries) {
                const QString relPath =
                    relative.isEmpty() ? entry.fileName() : relative + QLatin1Char('/') + entry.fileName();
                if (isAlwaysIgnored(relPath, entry))
                    continue;
                InstanceExportModel::Row row;
                row.name = entry.fileName();
                row.path = relPath;
                row.depth = depth;
                row.isDir = entry.isDir();
                rows.append(row);
                if (entry.isDir() && !entry.isSymLink())
                    visit(QDir(entry.absoluteFilePath()), relPath, depth + 1);
            }
        };

    visit(rootDir, m_packMode ? m_gamePrefix : QString(), 0);
    m_model->setRows(std::move(rows));
}

void InstanceExportController::saveIcon()
{
    if (!m_instance)
        return;
    const QString iconKey = m_instance->iconKey();
    auto* iconList = APPLICATION->icons();
    const MMCIcon* icon = iconList->icon(iconKey);
    if (!icon || icon->isBuiltIn())
        return;

    const QString path = icon->getFilePath();
    if (!path.isNull()) {
        const QFileInfo info(path);
        FS::copy(path, FS::PathCombine(m_instance->instanceRoot(), info.fileName()))();
        return;
    }

    const QIcon qicon = icon->icon();
    const auto sizes = qicon.availableSizes();
    if (sizes.isEmpty())
        return;
    QSize largest = sizes.first();
    for (const QSize& size : sizes) {
        if (size.width() * size.height() > largest.width() * largest.height())
            largest = size;
    }
    qicon.pixmap(largest).save(FS::PathCombine(m_instance->instanceRoot(), iconKey + QStringLiteral(".png")));
}

bool InstanceExportController::shouldExclude(const QFileInfo& file) const
{
    if (!m_instance)
        return true;
    const QString relPath = cleanRelativePath(QDir(m_instance->instanceRoot()).relativeFilePath(file.absoluteFilePath()));
    for (const QString& blocked : m_model->blockedPaths()) {
        if (pathCovers(blocked, relPath))
            return true;
    }
    return isAlwaysIgnored(relPath, file);
}

void InstanceExportController::setBusy(bool busy, const QString& status, double progress)
{
    if (m_busy == busy && m_status == status && m_progress == progress)
        return;
    m_busy = busy;
    m_status = status;
    m_progress = progress;
    busyChanged();
}

void InstanceExportController::releaseTask(Task::Ptr& task)
{
    auto old = task;
    task.reset();
    if (old)
        QTimer::singleShot(0, this, [old]() mutable { old.reset(); });
}

void InstanceExportController::exportArchive(const QVariantMap& options)
{
    if (m_busy || !m_instance)
        return;

    const int format = options.value("format").toInt();
    const bool modrinth = format == 1;
    const QString version = options.value("version").toString().trimmed();
    const QString customName = options.value("name").toString().trimmed();
    const QString name = m_packMode && !customName.isEmpty() ? customName : m_instance->name();
    const int memory = options.value("memory").toInt();
    if (format < 0 || format > 2 || m_packMode != (format != 0) || (m_packMode && version.isEmpty()) ||
        (format == 2 && memory && (memory < 8 || memory > 32768)))
        return;
    if (m_packMode) {
        auto* profile = m_instance->getPackProfile();
        if (!profile->isLoaded()) {
            if (auto result = profile->reload(Net::Mode::Offline); !result) {
                emit errorOccurred(tr("Export failed"), result.error());
                return;
            }
        }
        const auto minecraft = profile->getComponent("net.minecraft");
        if (!minecraft || minecraft->m_version.isEmpty()) {
            emit errorOccurred(tr("Export failed"), tr("The Minecraft version could not be determined."));
            return;
        }
    }
    const QString extension = modrinth ? ".mrpack" : ".zip";
    QString output = QFileDialog::getSaveFileName(
        m_parentWidget ? m_parentWidget : QApplication::activeWindow(),
        tr("Export %1").arg(name),
        FS::PathCombine(QDir::homePath(), FS::RemoveInvalidFilenameChars(name) + extension),
        modrinth ? tr("Modrinth pack (*.mrpack *.zip)") : tr("Zip archive (*.zip)"));
    if (output.isEmpty() || !m_instance)
        return;
    if (!output.endsWith(".zip", Qt::CaseInsensitive) && !output.endsWith(extension, Qt::CaseInsensitive)) {
        output += extension;
        if (QFileInfo::exists(output) &&
            !QmlPromptDialog::confirm(m_parentWidget, tr("Replace file?"), tr("%1 already exists.").arg(output), tr("Replace"), tr("Cancel")))
            return;
    }

    saveIgnoreFile();
    if (m_packMode) {
        auto settings = m_instance->settings();
        const bool optional = options.value("optional").toBool();
        settings->set("ExportName", customName);
        settings->set("ExportVersion", version);
        settings->set("ExportOptionalFiles", optional);
        auto exclude = [this, output](const QFileInfo& file) { return file.absoluteFilePath() == output || shouldExclude(file); };
        if (modrinth) {
            const auto summary = options.value("summary").toString();
            settings->set("ExportSummary", summary);
            startExport(makeShared<ModrinthPackExportTask>(name, version, summary, optional, m_instance.data(), output, exclude), output);
        } else {
            FlamePackExportOptions pack{};
            pack.name = name;
            pack.version = version;
            pack.author = options.value("author").toString().trimmed();
            pack.optionalFiles = optional;
            pack.recommendedRAM = memory;
            pack.instance = m_instance.data();
            pack.output = output;
            pack.filter = exclude;
            settings->set("ExportAuthor", pack.author);
            if (memory)
                settings->set("ExportRecommendedRAM", memory);
            else
                settings->reset("ExportRecommendedRAM");
            startExport(makeShared<FlamePackExportTask>(std::move(pack)), output);
        }
        return;
    }
    saveIcon();

    QFileInfoList files;
    const QString root = m_instance->instanceRoot();
    if (!MMCZip::collectFileListRecursively(
            root, {}, &files, [this, output](const QFileInfo& file) { return file.absoluteFilePath() == output || shouldExclude(file); })) {
        errorOccurred(tr("Export failed"), tr("Unable to collect the instance files."));
        return;
    }
    if (files.isEmpty()) {
        errorOccurred(tr("Export failed"), tr("There are no files to export."));
        return;
    }

    startExport(makeShared<MMCZip::ExportToZipTask>(output, root, files, QString(), true), output);
}

void InstanceExportController::startExport(Task::Ptr task, const QString& output)
{
    m_task = task;
    setBusy(true, tr("Exporting instance…"), -1.0);

    connect(task.get(), &Task::progress, this, [this](qint64 current, qint64 total) {
        m_progress = total > 0 ? static_cast<double>(current) / static_cast<double>(total) : -1.0;
        busyChanged();
    });
    connect(task.get(), &Task::status, this, [this](const QString& status) {
        if (!status.isEmpty()) {
            m_status = status;
            busyChanged();
        }
    });
    connect(task.get(), &Task::succeeded, this, [this, output] {
        releaseTask(m_task);
        setBusy(false);
        toastRequested(tr("Exported to %1").arg(QDir::toNativeSeparators(output)));
        exportFinished(output);
    });
    connect(task.get(), &Task::failed, this, [this](const QString& reason) {
        releaseTask(m_task);
        setBusy(false);
        errorOccurred(tr("Export failed"),
                      reason.isEmpty() ? tr("The instance could not be exported.") : reason);
    });
    connect(task.get(), &Task::aborted, this, [this] {
        releaseTask(m_task);
        setBusy(false);
        toastRequested(tr("Export cancelled"));
    });
    task->start();
}

void InstanceExportController::cancelExport()
{
    if (!m_task)
        return;
    auto task = m_task;
    if (task->isRunning() && !task->abort())
        toastRequested(tr("This export step cannot be cancelled yet."));
}

void InstanceExportController::openInstanceFolder()
{
    if (m_instance)
        DesktopServices::openPath(m_instance->instanceRoot());
}
