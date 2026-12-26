// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly list model over the instance's PackProfile components.
 */

#include "InstanceComponentModel.h"

#include "minecraft/Component.h"
#include "minecraft/PackProfile.h"

namespace {
QString severityString(ProblemSeverity severity)
{
    switch (severity) {
    case ProblemSeverity::Error:
        return QStringLiteral("error");
    case ProblemSeverity::Warning:
        return QStringLiteral("warning");
    default:
        return QStringLiteral("ok");
    }
}

QString problemsString(const QList<PatchProblem>& problems)
{
    QStringList lines;
    for (const auto& problem : problems) {
        QString line;
        if (problem.m_severity == ProblemSeverity::Error)
            line += QObject::tr("Error: ");
        else if (problem.m_severity == ProblemSeverity::Warning)
            line += QObject::tr("Warning: ");
        line += problem.m_description;
        lines.append(line);
    }
    return lines.join(QLatin1Char('\n'));
}
}  // namespace

InstanceComponentModel::InstanceComponentModel(PackProfile* profile, QObject* parent) : QAbstractListModel(parent), m_profile(profile)
{
    if (m_profile) {
        connect(m_profile, &QAbstractItemModel::modelReset, this, &InstanceComponentModel::profileReset);
        connect(m_profile, &QAbstractItemModel::rowsInserted, this, &InstanceComponentModel::profileReset);
        connect(m_profile, &QAbstractItemModel::rowsRemoved, this, &InstanceComponentModel::profileReset);
        connect(m_profile, &QAbstractItemModel::rowsMoved, this, &InstanceComponentModel::profileReset);
        connect(m_profile, &QAbstractItemModel::dataChanged, this, &InstanceComponentModel::profileDataChanged);
    }
    rebuildRows(true);
}

void InstanceComponentModel::rebuildRows(bool reset)
{
    if (reset)
        beginResetModel();
    m_rows.clear();
    if (m_profile) {
        const int total = m_profile->rowCount();
        const QString needle = m_search.trimmed();
        for (int i = 0; i < total; ++i) {
            auto component = m_profile->getComponent(i);
            if (!component)
                continue;
            if (!needle.isEmpty()) {
                const bool matches = component->getName().contains(needle, Qt::CaseInsensitive) ||
                                     component->getID().contains(needle, Qt::CaseInsensitive) ||
                                     component->getVersion().contains(needle, Qt::CaseInsensitive);
                if (!matches)
                    continue;
            }
            m_rows.append(i);
        }
    }
    if (reset)
        endResetModel();
    ++m_revision;
    emit countChanged();
    emit revisionChanged();
}

void InstanceComponentModel::profileReset()
{
    rebuildRows(true);
}

void InstanceComponentModel::profileDataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight)
{
    if (!m_profile)
        return;
    if (!m_search.trimmed().isEmpty()) {
        rebuildRows(true);
        return;
    }

    const int first = qMax(0, topLeft.row());
    const int last = qMin(rowCount() - 1, bottomRight.row());
    if (first <= last)
        emit dataChanged(index(first, 0), index(last, 0));
    ++m_revision;
    emit revisionChanged();
}

void InstanceComponentModel::setSearch(const QString& search)
{
    if (m_search == search)
        return;
    m_search = search;
    emit searchChanged();
    rebuildRows(true);
}

int InstanceComponentModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QString InstanceComponentModel::uidAt(int row) const
{
    if (!m_profile || row < 0 || row >= m_rows.size())
        return {};
    auto component = m_profile->getComponent(m_rows.at(row));
    return component ? component->getID() : QString();
}

int InstanceComponentModel::rowForUid(const QString& uid) const
{
    for (int row = 0; row < m_rows.size(); ++row) {
        if (uidAt(row) == uid)
            return row;
    }
    return -1;
}

QVariantMap InstanceComponentModel::infoForComponent(int profileRow) const
{
    QVariantMap map;
    if (!m_profile)
        return map;
    auto component = m_profile->getComponent(profileRow);
    if (!component)
        return map;

    const int total = m_profile->rowCount();
    const bool moveable = component->isMoveable();
    bool prevMoveable = false;
    bool nextMoveable = false;
    if (profileRow > 0) {
        if (auto prev = m_profile->getComponent(profileRow - 1))
            prevMoveable = prev->isMoveable();
    }
    if (profileRow + 1 < total) {
        if (auto next = m_profile->getComponent(profileRow + 1))
            nextMoveable = next->isMoveable();
    }

    const auto severity = component->getProblemSeverity();
    const auto problems = component->getProblems();
    const QString label = m_profile->data(m_profile->index(profileRow, PackProfile::VersionColumn), Qt::DisplayRole).toString();

    map.insert(QStringLiteral("uid"), component->getID());
    map.insert(QStringLiteral("name"), component->getName());
    map.insert(QStringLiteral("version"), component->getVersion());
    map.insert(QStringLiteral("versionLabel"), label.isEmpty() ? component->getVersion() : label);
    map.insert(QStringLiteral("enabled"), component->isEnabled());
    map.insert(QStringLiteral("canDisable"), component->canBeDisabled());
    map.insert(QStringLiteral("canRemove"), component->isRemovable());
    map.insert(QStringLiteral("canMoveUp"), moveable && profileRow > 0 && prevMoveable);
    map.insert(QStringLiteral("canMoveDown"), moveable && profileRow + 1 < total && nextMoveable);
    map.insert(QStringLiteral("canChangeVersion"), component->isVersionChangeable(false));
    map.insert(QStringLiteral("canCustomize"), component->isCustomizable());
    map.insert(QStringLiteral("canEdit"), component->isCustom());
    map.insert(QStringLiteral("canRevert"), component->isRevertible());
    map.insert(QStringLiteral("custom"), component->isCustom());
    map.insert(QStringLiteral("important"), component->m_important);
    map.insert(QStringLiteral("dependencyOnly"), component->m_dependencyOnly);
    map.insert(QStringLiteral("severity"), static_cast<int>(severity));
    map.insert(QStringLiteral("status"), severityString(severity));
    map.insert(QStringLiteral("problems"), problemsString(problems));
    map.insert(QStringLiteral("problemCount"), problems.size());
    return map;
}

QVariant InstanceComponentModel::data(const QModelIndex& index, int role) const
{
    if (!m_profile || !index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const int profileRow = m_rows.at(index.row());
    auto component = m_profile->getComponent(profileRow);
    if (!component)
        return {};

    const int total = m_profile->rowCount();
    switch (role) {
        case UidRole:
            return component->getID();
        case NameRole:
            return component->getName();
        case VersionRole:
            return component->getVersion();
        case VersionLabelRole: {
            const QString label =
                m_profile->data(m_profile->index(profileRow, PackProfile::VersionColumn), Qt::DisplayRole).toString();
            return label.isEmpty() ? component->getVersion() : label;
        }
        case EnabledRole:
            return component->isEnabled();
        case CanDisableRole:
            return component->canBeDisabled();
        case CanRemoveRole:
            return component->isRemovable();
        case CanMoveUpRole: {
            if (profileRow <= 0 || !component->isMoveable())
                return false;
            auto prev = m_profile->getComponent(profileRow - 1);
            return prev && prev->isMoveable();
        }
        case CanMoveDownRole: {
            if (profileRow + 1 >= total || !component->isMoveable())
                return false;
            auto next = m_profile->getComponent(profileRow + 1);
            return next && next->isMoveable();
        }
        case CanChangeVersionRole:
            return component->isVersionChangeable(false);
        case CanCustomizeRole:
            return component->isCustomizable();
        case CanEditRole:
            return component->isCustom();
        case CanRevertRole:
            return component->isRevertible();
        case CustomRole:
            return component->isCustom();
        case ImportantRole:
            return component->m_important;
        case DependencyOnlyRole:
            return component->m_dependencyOnly;
        case SeverityRole:
            return static_cast<int>(component->getProblemSeverity());
        case StatusRole:
            return severityString(component->getProblemSeverity());
        case ProblemsRole:
            return problemsString(component->getProblems());
        case ProblemCountRole:
            return component->getProblems().size();
        default:
            return {};
    }
}

QHash<int, QByteArray> InstanceComponentModel::roleNames() const
{
    return {
        { UidRole, "uid" },
        { NameRole, "name" },
        { VersionRole, "version" },
        { VersionLabelRole, "versionLabel" },
        { EnabledRole, "active" },
        { CanDisableRole, "canDisable" },
        { CanRemoveRole, "canRemove" },
        { CanMoveUpRole, "canMoveUp" },
        { CanMoveDownRole, "canMoveDown" },
        { CanChangeVersionRole, "canChangeVersion" },
        { CanCustomizeRole, "canCustomize" },
        { CanEditRole, "canEdit" },
        { CanRevertRole, "canRevert" },
        { CustomRole, "custom" },
        { ImportantRole, "important" },
        { DependencyOnlyRole, "dependencyOnly" },
        { SeverityRole, "severity" },
        { StatusRole, "status" },
        { ProblemsRole, "problems" },
        { ProblemCountRole, "problemCount" },
    };
}

QVariantMap InstanceComponentModel::infoForUid(const QString& uid) const
{
    if (!m_profile)
        return {};
    int profileRow = -1;
    const int total = m_profile->rowCount();
    for (int i = 0; i < total; ++i) {
        auto component = m_profile->getComponent(i);
        if (component && component->getID() == uid) {
            profileRow = i;
            break;
        }
    }
    if (profileRow < 0)
        return {};
    return infoForComponent(profileRow);
}
