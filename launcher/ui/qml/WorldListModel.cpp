// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 */

#include "WorldListModel.h"

#include <QDateTime>
#include <QFileInfo>
#include <QLocale>
#include <QThreadPool>
#include <QUrl>

#include "DesktopServices.h"
#include "minecraft/World.h"
#include "minecraft/WorldList.h"
#include "tasks/Task.h"

WorldListModel::WorldListModel(WorldList* source, QObject* parent) : QIdentityProxyModel(parent), m_worlds(source)
{
    setSourceModel(source);
    if (source) {
        connect(source, &QAbstractItemModel::rowsInserted, this, &WorldListModel::countChanged);
        connect(source, &QAbstractItemModel::rowsRemoved, this, &WorldListModel::countChanged);
        connect(source, &QAbstractItemModel::modelReset, this, &WorldListModel::countChanged);
        connect(source, &QAbstractItemModel::layoutChanged, this, &WorldListModel::countChanged);
    }
}

int WorldListModel::count() const
{
    return rowCount();
}

bool WorldListModel::empty() const
{
    return count() == 0;
}

QVariant WorldListModel::data(const QModelIndex& index, int role) const
{
    if (!m_worlds || !index.isValid())
        return {};

    const int row = index.row();
    const QList<World>& worlds = m_worlds->allWorlds();
    if (row < 0 || row >= worlds.size())
        return {};

    const World& world = worlds.at(row);
    switch (role) {
        case NameRole:
            return world.name();
        case FolderNameRole:
            return world.folderName();
        case GameModeRole:
            return world.gameType().toTranslatedString();
        case LastPlayedRole:
            return world.lastPlayed();
        case SizeRole:
            return QLocale::c().formattedDataSize(world.bytes());
        case IconUrlRole:
            return world.iconFile().isEmpty() ? QString() : QUrl::fromLocalFile(world.iconFile()).toString();
        case SeedRole:
            return QVariant::fromValue<qlonglong>(world.seed());
        default:
            break;
    }
    return QIdentityProxyModel::data(index, role);
}

QHash<int, QByteArray> WorldListModel::roleNames() const
{
    return {
        { NameRole, "name" },
        { FolderNameRole, "folderName" },
        { GameModeRole, "gameMode" },
        { LastPlayedRole, "lastPlayed" },
        { SizeRole, "size" },
        { IconUrlRole, "iconUrl" },
        { SeedRole, "seed" },
    };
}

void WorldListModel::refresh()
{
    if (m_worlds)
        m_worlds->update();
}

void WorldListModel::openFolder()
{
    if (m_worlds)
        DesktopServices::openPath(m_worlds->dir().absolutePath());
}

void WorldListModel::remove(int row)
{
    if (!m_worlds)
        return;
    auto task = m_worlds->createDeleteWorldTask(row);
    if (!task)
        return;

    Task* raw = task.release();
    connect(raw, &Task::failed, this, [this](const QString& reason) {
        emit operationFailed(reason);
    });
    connect(raw, &Task::succeeded, this, [this] {
        refresh();
        emit operationFinished(tr("World deleted"));
    });
    connect(raw, &Task::finished, raw, &Task::deleteLater);
    QThreadPool::globalInstance()->start(raw);
}

void WorldListModel::copy(int row)
{
    if (!m_worlds)
        return;

    const QList<World>& worlds = m_worlds->allWorlds();
    if (row < 0 || row >= worlds.size())
        return;

    QString name = worlds.at(row).name();
    if (name.isEmpty())
        name = worlds.at(row).folderName();
    name += tr(" (copy)");

    auto task = m_worlds->createCopyWorldTask(row, name);
    if (!task)
        return;

    Task* raw = task.release();
    connect(raw, &Task::failed, this, [this](const QString& reason) {
        emit operationFailed(reason);
    });
    connect(raw, &Task::succeeded, this, [this] {
        refresh();
        emit operationFinished(tr("World copied"));
    });
    connect(raw, &Task::finished, raw, &Task::deleteLater);
    QThreadPool::globalInstance()->start(raw);
}
