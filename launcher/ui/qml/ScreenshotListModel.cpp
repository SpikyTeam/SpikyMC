// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 */

#include "ScreenshotListModel.h"

#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QLocale>
#include <QUrl>

#include "DesktopServices.h"

ScreenshotListModel::ScreenshotListModel(const QString& folder, QObject* parent)
    : QAbstractListModel(parent), m_folder(folder)
{
    refresh();
}

int ScreenshotListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_shots.size());
}

QVariant ScreenshotListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_shots.size())
        return {};

    const Shot& shot = m_shots.at(index.row());
    switch (role) {
        case FileNameRole:
            return shot.fileName;
        case UrlRole:
            return shot.url;
        case WidthRole:
            return shot.size.width();
        case HeightRole:
            return shot.size.height();
        case SizeRole:
            return QLocale::c().formattedDataSize(shot.bytes);
        case ModifiedRole:
            return shot.modified;
        default:
            return {};
    }
}

QHash<int, QByteArray> ScreenshotListModel::roleNames() const
{
    return {
        { FileNameRole, "fileName" }, { UrlRole, "url" },       { WidthRole, "width" },
        { HeightRole, "height" },     { SizeRole, "size" },     { ModifiedRole, "modified" },
    };
}

void ScreenshotListModel::refresh()
{
    QDir dir(m_folder);
    QFileInfoList entries;
    if (dir.exists())
        entries = dir.entryInfoList({ QStringLiteral("*.png"), QStringLiteral("*.jpg"), QStringLiteral("*.jpeg") }, QDir::Files,
                                    QDir::Time);

    QList<Shot> shots;
    shots.reserve(entries.size());
    for (const QFileInfo& info : entries) {
        QImageReader reader(info.absoluteFilePath());
        const QSize size = reader.size();
        if (!size.isValid())
            continue;

        Shot shot;
        shot.path = info.absoluteFilePath();
        shot.fileName = info.fileName();
        shot.url = QUrl::fromLocalFile(shot.path).toString();
        shot.size = size;
        shot.bytes = info.size();
        shot.modified = info.lastModified();
        shots.append(shot);
    }

    beginResetModel();
    m_shots = shots;
    endResetModel();
    emit countChanged();
}

void ScreenshotListModel::openFolder()
{
    DesktopServices::openPath(m_folder, true);
}

bool ScreenshotListModel::remove(int row)
{
    if (row < 0 || row >= m_shots.size())
        return false;

    if (!QFile::remove(m_shots.at(row).path))
        return false;

    beginRemoveRows(QModelIndex(), row, row);
    m_shots.removeAt(row);
    endRemoveRows();
    emit countChanged();
    return true;
}

void ScreenshotListModel::open(int row)
{
    if (row < 0 || row >= m_shots.size())
        return;
    DesktopServices::openPath(m_shots.at(row).path);
}
