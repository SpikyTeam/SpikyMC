// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly filtering proxy over the launcher's InstanceList model.
 */

#include "InstanceFilterModel.h"

#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"

namespace {
QString loaderName(MinecraftInstance* instance)
{
    if (!instance)
        return QStringLiteral("Vanilla");

    if (instance->isHorizon())
        return QStringLiteral("Horizon");

    const auto profile = instance->getPackProfile();
    if (!profile)
        return QStringLiteral("Unknown");

    const struct {
        const char* uid;
        const char* name;
    } loaders[] = {
        { "org.quiltmc.quilt-loader", "Quilt" },
        { "net.fabricmc.fabric-loader", "Fabric" },
        { "net.neoforged", "NeoForge" },
        { "net.minecraftforge", "Forge" },
    };

    for (const auto& loader : loaders) {
        const QString version = profile->getComponentVersion(loader.uid);
        if (!version.isEmpty())
            return QStringLiteral("%1 %2").arg(QString::fromLatin1(loader.name), version);
    }
    return QStringLiteral("Vanilla");
}
}  // namespace

InstanceFilterModel::InstanceFilterModel(InstanceList* list, QObject* parent)
    : QSortFilterProxyModel(parent), m_list(list)
{
    m_collator.setNumericMode(true);
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);

    setSourceModel(list);
    setSortRole(NameRole);
    sort(0);

    const auto update = [this] { refreshCounters(); };
    connect(this, &QAbstractItemModel::modelReset, this, update);
    connect(this, &QAbstractItemModel::rowsInserted, this, update);
    connect(this, &QAbstractItemModel::rowsRemoved, this, update);
    connect(this, &QAbstractItemModel::layoutChanged, this, update);
    connect(this, &QAbstractItemModel::dataChanged, this, update);
}

QVariant InstanceFilterModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid())
        return {};

    const QModelIndex source = mapToSource(index);
    auto* instance = m_list->at(source.row());
    if (!instance)
        return {};

    switch (role) {
        case IdRole:
            return instance->id();
        case NameRole:
            return instance->name();
        case GroupRole:
            return m_list->getInstanceGroup(instance->id());
        case MinecraftVersionRole: {
            const auto profile = instance->getPackProfile();
            const QString version = profile ? profile->getComponentVersion("net.minecraft") : QString();
            return version.isEmpty() ? QStringLiteral("unknown") : version;
        }
        case LoaderRole:
            return loaderName(instance);
        case IconKeyRole:
            return instance->iconKey();
        case RunningRole:
            return instance->isRunning();
        case CanLaunchRole:
            return instance->canLaunch();
        case BrokenRole:
            return instance->hasVersionBroken();
        case DescriptionRole:
            return instance->getStatusbarDescription();
        case LastPlayedRole:
            return instance->lastLaunch();
        case PlaytimeRole:
            return static_cast<qlonglong>(instance->totalTimePlayed());
        default:
            return QSortFilterProxyModel::data(index, role);
    }
}

QHash<int, QByteArray> InstanceFilterModel::roleNames() const
{
    return {
        { IdRole, "instanceId" },
        { NameRole, "name" },
        { GroupRole, "group" },
        { MinecraftVersionRole, "minecraftVersion" },
        { LoaderRole, "loader" },
        { IconKeyRole, "iconKey" },
        { RunningRole, "running" },
        { CanLaunchRole, "canLaunch" },
        { BrokenRole, "broken" },
        { DescriptionRole, "description" },
        { LastPlayedRole, "lastPlayed" },
        { PlaytimeRole, "playtime" },
    };
}

void InstanceFilterModel::setSearchQuery(const QString& query)
{
    const QString trimmed = query.trimmed();
    if (m_searchQuery == trimmed)
        return;
    m_searchQuery = trimmed;
    invalidateFilter();
    emit searchQueryChanged();
    refreshCounters();
}

void InstanceFilterModel::setGroupFilter(const QString& group)
{
    if (m_groupFilter == group)
        return;
    m_groupFilter = group;
    invalidateFilter();
    emit groupFilterChanged();
    refreshCounters();
}

int InstanceFilterModel::runningCount() const
{
    int running = 0;
    if (!m_list)
        return running;
    for (int i = 0; i < m_list->count(); i++) {
        if (m_list->at(i) && m_list->at(i)->isRunning())
            running++;
    }
    return running;
}

QString InstanceFilterModel::idAt(int row) const
{
    if (row < 0 || row >= rowCount())
        return {};
    return data(index(row, 0), IdRole).toString();
}

bool InstanceFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    Q_UNUSED(sourceParent);
    if (!m_list)
        return false;

    auto* instance = m_list->at(sourceRow);
    if (!instance)
        return false;

    if (!m_groupFilter.isEmpty() && m_list->getInstanceGroup(instance->id()) != m_groupFilter)
        return false;

    if (m_searchQuery.isEmpty())
        return true;

    const QString haystack =
        QStringLiteral("%1 %2 %3 %4 %5")
            .arg(instance->name(), instance->id(), loaderName(instance),
                 m_list->getInstanceGroup(instance->id()),
                 instance->getPackProfile() ? instance->getPackProfile()->getComponentVersion("net.minecraft") : QString());

    const QStringList words = m_searchQuery.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const QString& word : words) {
        if (!haystack.contains(word, Qt::CaseInsensitive))
            return false;
    }
    return true;
}

bool InstanceFilterModel::lessThan(const QModelIndex& left, const QModelIndex& right) const
{
    auto* leftInstance = m_list->at(left.row());
    auto* rightInstance = m_list->at(right.row());
    if (!leftInstance || !rightInstance)
        return QSortFilterProxyModel::lessThan(left, right);
    return m_collator.compare(leftInstance->name(), rightInstance->name()) < 0;
}

void InstanceFilterModel::refreshCounters()
{
    emit countChanged();
    emit runningCountChanged();
}
