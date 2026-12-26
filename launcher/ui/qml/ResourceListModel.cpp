// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 */

#include "ResourceListModel.h"

#include <QApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QRegularExpression>

#include "DesktopServices.h"
#include "minecraft/mod/ResourceFolderModel.h"

ResourceListModel::ResourceListModel(ResourceFolderModel* source, const QString& kind, QObject* parent)
    : QSortFilterProxyModel(parent), m_folder(source), m_kind(kind)
{
    setSourceModel(source);

    if (source) {
        connect(source, &QAbstractItemModel::rowsInserted, this, &ResourceListModel::countChanged);
        connect(source, &QAbstractItemModel::rowsRemoved, this, &ResourceListModel::countChanged);
        connect(source, &QAbstractItemModel::modelReset, this, &ResourceListModel::countChanged);
        connect(source, &QAbstractItemModel::layoutChanged, this, &ResourceListModel::countChanged);
        connect(source, &ResourceFolderModel::updateFinished, this, [this] { setBusy(false); });
    }

    startWatching();
    refresh();
}

ResourceListModel::~ResourceListModel()
{
    stopWatching();
}

int ResourceListModel::count() const
{
    return rowCount();
}

bool ResourceListModel::empty() const
{
    return count() == 0;
}

QString ResourceListModel::folder() const
{
    return m_folder ? m_folder->dir().absolutePath() : QString();
}

QVariant ResourceListModel::data(const QModelIndex& index, int role) const
{
    if (!m_folder || !index.isValid())
        return {};

    const QModelIndex sourceIndex = mapToSource(index);
    const int row = sourceIndex.row();
    if (row < 0 || row >= m_folder->rowCount())
        return {};

    const Resource& resource = m_folder->at(row);
    switch (role) {
        case NameRole:
            return resource.name();
        case VersionRole:
            return resource.version();
        case EnabledRole:
            return resource.enabled();
        case ProviderRole:
            return resource.provider();
        case SizeRole:
            return resource.sizeStr();
        case FileNameRole:
            return resource.fileinfo().fileName();
        case IssuesRole:
            return resource.issues().join(QLatin1Char('\n'));
        case LockedRole:
            return resource.lockUpdate();
        default:
            break;
    }
    return QSortFilterProxyModel::data(index, role);
}

QHash<int, QByteArray> ResourceListModel::roleNames() const
{
    return {
        { NameRole, "name" },       { VersionRole, "version" }, { EnabledRole, "active" },
        { ProviderRole, "provider" }, { SizeRole, "size" },     { FileNameRole, "fileName" },
        { IssuesRole, "issues" },   { LockedRole, "locked" },
    };
}

void ResourceListModel::refresh()
{
    if (!m_folder)
        return;
    startWatching();
    setBusy(true);
    m_folder->update();
}

void ResourceListModel::setFilter(const QString& text)
{
    m_filterText = text.trimmed();
    invalidateFilter();
    emit countChanged();
}

void ResourceListModel::setEnabled(int row, bool enabled)
{
    if (!m_folder || row < 0 || row >= rowCount())
        return;
    const int sourceRow = mapToSource(index(row, 0)).row();
    m_folder->setResourceEnabled({ m_folder->index(sourceRow, 0) },
                                 enabled ? EnableAction::ENABLE : EnableAction::DISABLE);
}

void ResourceListModel::remove(int row, const QString& expectedFile)
{
    if (!m_folder || row < 0 || row >= rowCount() || index(row, 0).data(FileNameRole).toString() != expectedFile)
        return;
    const int sourceRow = mapToSource(index(row, 0)).row();
    m_folder->deleteResources({ m_folder->index(sourceRow, 0) });
}

void ResourceListModel::reveal(int row)
{
    if (!m_folder || row < 0 || row >= rowCount())
        return;
    const int sourceRow = mapToSource(index(row, 0)).row();
    DesktopServices::openPath(m_folder->at(sourceRow).fileinfo().absoluteFilePath(), true);
}

void ResourceListModel::openFolder()
{
    if (!m_folder)
        return;
    DesktopServices::openPath(m_folder->dir().absolutePath());
}

void ResourceListModel::installFromDisk()
{
    if (!m_folder)
        return;

    QString filter = tr("All files (*)");
    if (m_kind == QStringLiteral("mods"))
        filter = tr("Mods (*.jar *.zip *.litemod *.nilmod)");
    else if (m_kind != QStringLiteral("none"))
        filter = tr("Archives (*.zip)");

    const QStringList files = QFileDialog::getOpenFileNames(QApplication::activeWindow(), tr("Add files"), folder(), filter);
    if (files.isEmpty())
        return;

    for (const QString& path : files)
        m_folder->installResource(path);
    refresh();
}

QString ResourceListModel::nameAt(int row) const
{
    if (!m_folder || row < 0 || row >= rowCount())
        return {};
    return m_folder->at(mapToSource(index(row, 0)).row()).name();
}

bool ResourceListModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    Q_UNUSED(sourceParent);
    if (!m_folder)
        return false;
    if (m_filterText.isEmpty())
        return true;

    const Resource& resource = m_folder->at(sourceRow);
    const QString needle = m_filterText;
    return resource.name().contains(needle, Qt::CaseInsensitive)
           || resource.version().contains(needle, Qt::CaseInsensitive)
           || resource.fileinfo().fileName().contains(needle, Qt::CaseInsensitive);
}

void ResourceListModel::startWatching()
{
    if (!m_folder || m_watching)
        return;
    m_watching = m_folder->startWatching();
}

void ResourceListModel::stopWatching()
{
    if (!m_folder || !m_watching)
        return;
    m_folder->stopWatching();
    m_watching = false;
}

void ResourceListModel::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
