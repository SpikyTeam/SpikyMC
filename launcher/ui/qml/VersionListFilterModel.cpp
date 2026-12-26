// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Filtering proxy over the launcher's version lists for the QML interface.
 */

#include "VersionListFilterModel.h"

#include "BaseVersionList.h"

VersionListFilterModel::VersionListFilterModel(QObject* parent) : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);

    const auto update = [this] { refreshCounters(); };
    connect(this, &QAbstractItemModel::modelReset, this, update);
    connect(this, &QAbstractItemModel::rowsInserted, this, update);
    connect(this, &QAbstractItemModel::rowsRemoved, this, update);
    connect(this, &QAbstractItemModel::layoutChanged, this, update);
}

void VersionListFilterModel::setSearch(const QString& search)
{
    if (m_search == search)
        return;
    m_search = search;
    invalidateFilter();
    emit searchChanged();
    refreshCounters();
}

void VersionListFilterModel::setShowReleases(bool value)
{
    if (m_showReleases == value)
        return;
    m_showReleases = value;
    invalidateFilter();
    emit typeFilterChanged();
    refreshCounters();
}

void VersionListFilterModel::setShowSnapshots(bool value)
{
    if (m_showSnapshots == value)
        return;
    m_showSnapshots = value;
    invalidateFilter();
    emit typeFilterChanged();
    refreshCounters();
}

void VersionListFilterModel::setShowOld(bool value)
{
    if (m_showOld == value)
        return;
    m_showOld = value;
    invalidateFilter();
    emit typeFilterChanged();
    refreshCounters();
}

void VersionListFilterModel::setShowExperiments(bool value)
{
    if (m_showExperiments == value)
        return;
    m_showExperiments = value;
    invalidateFilter();
    emit typeFilterChanged();
    refreshCounters();
}

void VersionListFilterModel::setTypeFilterEnabled(bool value)
{
    if (m_typeFilterEnabled == value)
        return;
    m_typeFilterEnabled = value;
    invalidateFilter();
    emit typeFilterChanged();
    refreshCounters();
}

void VersionListFilterModel::setFilterByParent(bool value){
    if (m_filterByParent == value)
        return;
    m_filterByParent = value;
    invalidateFilter();
    emit parentFilterChanged();
    refreshCounters();
}

void VersionListFilterModel::setParentVersion(const QString& version)
{
    if (m_parentVersion == version)
        return;
    m_parentVersion = version;
    invalidateFilter();
    emit parentFilterChanged();
    refreshCounters();
}

void VersionListFilterModel::setParentFilterAllowsEmpty(bool value)
{
    if (m_parentFilterAllowsEmpty == value)
        return;
    m_parentFilterAllowsEmpty = value;
    invalidateFilter();
    emit parentFilterChanged();
    refreshCounters();
}

QString VersionListFilterModel::versionAt(int row) const
{
    if (row < 0 || row >= rowCount())
        return {};
    return index(row, 0).data(BaseVersionList::VersionRole).toString();
}

QString VersionListFilterModel::recommendedVersion() const
{
    for (int row = 0; row < rowCount(); row++) {
        const QModelIndex idx = index(row, 0);
        if (idx.data(BaseVersionList::RecommendedRole).toBool())
            return idx.data(BaseVersionList::VersionRole).toString();
    }
    return {};
}

QString VersionListFilterModel::firstVersion() const
{
    if (rowCount() == 0)
        return {};
    return index(0, 0).data(BaseVersionList::VersionRole).toString();
}

bool VersionListFilterModel::containsVersion(const QString& version) const
{
    if (version.isEmpty())
        return false;
    for (int row = 0; row < rowCount(); row++) {
        if (index(row, 0).data(BaseVersionList::VersionRole).toString() == version)
            return true;
    }
    return false;
}

bool VersionListFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    QAbstractItemModel* source = sourceModel();
    if (!source)
        return false;

    const QModelIndex idx = source->index(sourceRow, 0, sourceParent);
    if (!idx.isValid())
        return false;

    if (m_filterByParent) {
        const QString parent = idx.data(BaseVersionList::ParentVersionRole).toString();
        if (parent != m_parentVersion && !(m_parentFilterAllowsEmpty && parent.isEmpty()))
            return false;
    }

    const QString version = idx.data(BaseVersionList::VersionRole).toString();
    if (!m_search.isEmpty() && !version.contains(m_search, Qt::CaseInsensitive))
        return false;

    const bool anyTypeFilter = m_typeFilterEnabled && (m_showReleases || m_showSnapshots || m_showOld || m_showExperiments);
    if (!anyTypeFilter)
        return true;

    const QString type = idx.data(BaseVersionList::TypeRole).toString();
    if (m_showReleases && type.contains(QStringLiteral("release"), Qt::CaseInsensitive))
        return true;
    if (m_showSnapshots && type.contains(QStringLiteral("snapshot"), Qt::CaseInsensitive))
        return true;
    if (m_showOld && (type.contains(QStringLiteral("old_alpha"), Qt::CaseInsensitive) ||
                      type.contains(QStringLiteral("old_beta"), Qt::CaseInsensitive)))
        return true;
    if (m_showExperiments && type.contains(QStringLiteral("experiment"), Qt::CaseInsensitive))
        return true;

    return false;
}

void VersionListFilterModel::refreshCounters()
{
    emit countChanged();
}
