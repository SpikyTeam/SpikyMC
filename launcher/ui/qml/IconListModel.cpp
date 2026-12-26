// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly proxy over the launcher icon list.
 */

#include "IconListModel.h"

#include <QFileDialog>

#include "Application.h"
#include "DesktopServices.h"
#include "icons/IconList.h"
#include "icons/IconUtils.h"

IconListModel::IconListModel(IconList* icons, QObject* parent) : QSortFilterProxyModel(parent), m_icons(icons)
{
    setSourceModel(icons);
    setFilterCaseSensitivity(Qt::CaseInsensitive);

    const auto update = [this] { emit countChanged(); };
    connect(this, &QAbstractItemModel::modelReset, this, update);
    connect(this, &QAbstractItemModel::rowsInserted, this, update);
    connect(this, &QAbstractItemModel::rowsRemoved, this, update);
}

QVariant IconListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid())
        return {};

    const QModelIndex source = mapToSource(index);
    if (!source.isValid())
        return {};

    switch (role) {
        case KeyRole:
            return source.data(Qt::UserRole);
        case NameRole:
            return source.data(Qt::DisplayRole);
        case BuiltinRole: {
            const QString key = source.data(Qt::UserRole).toString();
            const MMCIcon* icon = m_icons ? m_icons->icon(key) : nullptr;
            return icon && icon->isBuiltIn();
        }
        default:
            return {};
    }
}

QHash<int, QByteArray> IconListModel::roleNames() const
{
    return {
        { KeyRole, "iconKey" },
        { NameRole, "name" },
        { BuiltinRole, "builtin" },
    };
}

void IconListModel::setSearch(const QString& search)
{
    if (m_search == search)
        return;
    m_search = search;
    invalidateFilter();
    emit searchChanged();
    emit countChanged();
}

QString IconListModel::keyAt(int row) const
{
    if (row < 0 || row >= rowCount())
        return {};
    return index(row, 0).data(KeyRole).toString();
}

bool IconListModel::isBuiltin(const QString& key) const
{
    if (!m_icons || key.isEmpty())
        return false;
    const MMCIcon* icon = m_icons->icon(key);
    return icon && icon->isBuiltIn();
}

void IconListModel::setCategory(const QString& category)
{
    if (m_category == category)
        return;
    m_category = category;
    invalidateFilter();
    emit categoryChanged();
    emit countChanged();
}

void IconListModel::addFromFiles()
{
    const QStringList files = QFileDialog::getOpenFileNames(nullptr, tr("Select Icons"), QString(),
                                                           tr("Icons (%1)").arg(IconUtils::getIconFilter()));
    if (!files.isEmpty())
        APPLICATION->icons()->installIcons(files);
}

void IconListModel::removeIcon(const QString& key)
{
    if (key.isEmpty())
        return;
    if (APPLICATION->icons()->trashIcon(key))
        return;
    APPLICATION->icons()->deleteIcon(key);
}

void IconListModel::openFolder()
{
    DesktopServices::openPath(APPLICATION->icons()->getDirectory(), true);
}

bool IconListModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    const QModelIndex idx = sourceModel() ? sourceModel()->index(sourceRow, 0, sourceParent) : QModelIndex();
    if (!idx.isValid())
        return false;

    const QString searchNeedle = m_search;
    if (!searchNeedle.isEmpty()) {
        const bool matches = idx.data(Qt::DisplayRole).toString().contains(searchNeedle, Qt::CaseInsensitive) ||
                             idx.data(Qt::UserRole).toString().contains(searchNeedle, Qt::CaseInsensitive);
        if (!matches)
            return false;
    }

    if (m_category.isEmpty() || m_category == QStringLiteral("all"))
        return true;

    const QString key = idx.data(Qt::UserRole).toString();
    const MMCIcon* icon = m_icons ? m_icons->icon(key) : nullptr;
    if (!icon)
        return false;

    const bool builtin = icon->isBuiltIn();
    const bool legacy = builtin && icon->name().endsWith(QStringLiteral("_legacy"), Qt::CaseInsensitive);
    const QString name = icon->name();
    const bool modpack = !builtin &&
                         (name.startsWith(QStringLiteral("curseforge_"), Qt::CaseInsensitive) ||
                          name.startsWith(QStringLiteral("modrinth_"), Qt::CaseInsensitive) ||
                          name.startsWith(QStringLiteral("ftb_"), Qt::CaseInsensitive) ||
                          name.startsWith(QStringLiteral("technic_"), Qt::CaseInsensitive) ||
                          name.startsWith(QStringLiteral("atl_"), Qt::CaseInsensitive));

    if (m_category == QStringLiteral("modern"))
        return builtin && !legacy;
    if (m_category == QStringLiteral("legacy"))
        return legacy;
    if (m_category == QStringLiteral("modpacks"))
        return modpack;
    if (m_category == QStringLiteral("custom"))
        return !builtin && !modpack;
    return true;
}
