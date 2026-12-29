// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly filtering proxy over the launcher's InstanceList model.
 */

#include "InstanceFilterModel.h"

#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"

InstanceFilterModel::InstanceFilterModel(InstanceList* list, QObject* parent)
    : QSortFilterProxyModel(parent), m_list(list)
{
    m_collator.setNumericMode(true);
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);

    setSourceModel(list);
    setSortRole(NameRole);
    sort(0);

    if (m_list) {
        for (int i = 0; i < m_list->count(); ++i)
            trackInstance(m_list->at(i));
        connect(m_list, &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex&, int first, int last) {
            for (int row = first; row <= last; ++row)
                trackInstance(m_list->at(row));
        });
        connect(m_list, &QAbstractItemModel::modelReset, this, [this] {
            for (int row = 0; row < m_list->count(); ++row)
                trackInstance(m_list->at(row));
        });
    }

    const auto update = [this] {
        clearMetadata();
        refreshCounters();
    };
    connect(this, &QAbstractItemModel::modelReset, this, update);
    connect(this, &QAbstractItemModel::rowsInserted, this, update);
    connect(this, &QAbstractItemModel::rowsRemoved, this, update);
    connect(this, &QAbstractItemModel::layoutChanged, this, update);
    connect(this, &QAbstractItemModel::dataChanged, this, update);
}

void InstanceFilterModel::trackInstance(MinecraftInstance* instance)
{
    if (!instance || m_trackedInstances.contains(instance))
        return;
    m_trackedInstances.insert(instance);

    connect(instance, &QObject::destroyed, this, [this, instance] {
        m_trackedInstances.remove(instance);
        m_metadata.remove(instance);
    });

    auto* profile = instance->getPackProfile();
    if (!profile)
        return;
    const auto invalidate = [this, instance] { invalidateInstance(instance); };
    connect(profile, &QAbstractItemModel::dataChanged, this, invalidate);
    connect(profile, &QAbstractItemModel::modelReset, this, invalidate);
    connect(profile, &QAbstractItemModel::rowsInserted, this, invalidate);
    connect(profile, &QAbstractItemModel::rowsRemoved, this, invalidate);
}

void InstanceFilterModel::invalidateInstance(MinecraftInstance* instance)
{
    m_metadata.remove(instance);
    // A profile reload can happen while metadataFor() is asking for the
    // status description.  Do not re-enter QML with dataChanged during a
    // data() call (which would look like a binding loop).
    if (m_computingMetadata)
        return;
    if (!m_list || !instance)
        return;
    const QModelIndex sourceIndex = m_list->getInstanceIndexById(instance->id());
    if (!sourceIndex.isValid())
        return;
    const QModelIndex proxyIndex = mapFromSource(sourceIndex);
    if (proxyIndex.isValid()) {
        emit dataChanged(proxyIndex, proxyIndex, { MinecraftVersionRole, LoaderRole, DescriptionRole });
    }
}

void InstanceFilterModel::clearMetadata()
{
    m_metadata.clear();
}

InstanceFilterModel::Metadata InstanceFilterModel::metadataFor(MinecraftInstance* instance) const
{
    const auto cached = m_metadata.constFind(instance);
    if (cached != m_metadata.constEnd())
        return cached.value();

    struct ComputingGuard {
        bool& flag;
        explicit ComputingGuard(bool& f) : flag(f) { flag = true; }
        ~ComputingGuard() { flag = false; }
    } guard(m_computingMetadata);

    Metadata meta;
    // Building the description first makes sure the pack profile has been
    // loaded from disk before its version and loader are read.
    meta.description = instance->getStatusbarDescription();

    const auto* profile = instance->getPackProfile();
    QString version = profile ? profile->getComponentVersion("net.minecraft") : QString();
    meta.minecraftVersion = version.isEmpty() ? QStringLiteral("unknown") : version;

    if (instance->isHorizon()) {
        meta.loader = QStringLiteral("Horizon");
    } else if (!profile) {
        meta.loader = QStringLiteral("Unknown");
    } else {
        meta.loader = QStringLiteral("Vanilla");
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
            const QString loaderVersion = profile->getComponentVersion(loader.uid);
            if (!loaderVersion.isEmpty()) {
                meta.loader = QStringLiteral("%1 %2").arg(QString::fromLatin1(loader.name), loaderVersion);
                break;
            }
        }
    }

    m_metadata.insert(instance, meta);
    return meta;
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
        case MinecraftVersionRole:
            return metadataFor(instance).minecraftVersion;
        case LoaderRole:
            return metadataFor(instance).loader;
        case IconKeyRole:
            return instance->iconKey();
        case RunningRole:
            return instance->isRunning();
        case CanLaunchRole:
            return instance->canLaunch();
        case BrokenRole:
            return instance->hasVersionBroken();
        case DescriptionRole:
            return metadataFor(instance).description;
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

    const QString group = m_list->getInstanceGroup(instance->id());
    if (!m_groupFilter.isEmpty() && group != m_groupFilter)
        return false;

    if (m_searchQuery.isEmpty())
        return true;

    const Metadata meta = metadataFor(instance);
    const QString haystack =
        QStringLiteral("%1 %2 %3 %4 %5").arg(instance->name(), instance->id(),
                                            meta.loader, group, meta.minecraftVersion);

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
