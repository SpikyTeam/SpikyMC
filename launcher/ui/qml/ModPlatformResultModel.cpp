// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly list model for mod platform (Modrinth/CurseForge) projects.
 */

#include "ModPlatformResultModel.h"

#include <QTextDocumentFragment>

namespace {
QString plainDescription(const QString& description)
{
    if (description.contains(QLatin1Char('<')) && description.contains(QLatin1Char('>')))
        return QTextDocumentFragment::fromHtml(description).toPlainText().simplified();
    return description.simplified();
}

QString authorNames(const ModPlatform::IndexedPack& pack)
{
    QStringList names;
    names.reserve(pack.authors.size());
    for (const auto& author : pack.authors) {
        if (!author.name.isEmpty())
            names.append(author.name);
    }
    return names.join(QStringLiteral(", "));
}
}  // namespace

ModPlatformResultModel::ModPlatformResultModel(QObject* parent) : QAbstractListModel(parent) {}

int ModPlatformResultModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_packs.size());
}

QVariant ModPlatformResultModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_packs.size())
        return {};
    const auto& pack = m_packs.at(index.row());
    if (!pack)
        return {};

    const QString addonId = pack->addonId.toString();
    switch (role) {
        case AddonIdRole:
            return addonId;
        case NameRole:
            return pack->name;
        case DescriptionRole:
            return plainDescription(pack->description);
        case AuthorRole:
            return authorNames(*pack);
        case LogoUrlRole:
            return pack->logoUrl;
        case WebsiteUrlRole:
            return pack->websiteUrl;
        case SelectedRole:
            return m_selected.contains(addonId);
        case SelectedVersionRole:
            return m_selected.value(addonId);
        case InstalledRole:
            return m_installed.contains(addonId);
        case InstalledVersionRole:
            return m_installed.value(addonId);
        case ArchivedRole:
            return pack->extraDataLoaded && pack->extraData.status == QStringLiteral("archived");
        case SlugRole:
            return pack->slug;
        case ResourceTypeRole:
            return static_cast<int>(pack->resourceType);
        default:
            return {};
    }
}

QHash<int, QByteArray> ModPlatformResultModel::roleNames() const
{
    return {
        { AddonIdRole, "addonId" },
        { NameRole, "name" },
        { DescriptionRole, "description" },
        { AuthorRole, "author" },
        { LogoUrlRole, "logoUrl" },
        { WebsiteUrlRole, "websiteUrl" },
        { SelectedRole, "selected" },
        { SelectedVersionRole, "selectedVersion" },
        { InstalledRole, "installed" },
        { InstalledVersionRole, "installedVersion" },
        { ArchivedRole, "archived" },
        { SlugRole, "slug" },
        { ResourceTypeRole, "resourceType" },
    };
}

void ModPlatformResultModel::clear()
{
    if (m_packs.isEmpty()) {
        m_selected.clear();
        m_installed.clear();
        return;
    }
    beginResetModel();
    m_packs.clear();
    m_selected.clear();
    m_installed.clear();
    endResetModel();
    emit countChanged();
}

void ModPlatformResultModel::append(const QList<ModPlatform::IndexedPack::Ptr>& packs)
{
    if (packs.isEmpty())
        return;
    beginInsertRows(QModelIndex(), static_cast<int>(m_packs.size()),
                    static_cast<int>(m_packs.size() + packs.size() - 1));
    m_packs.append(packs);
    endInsertRows();
    emit countChanged();
}

void ModPlatformResultModel::replacePack(int row, const ModPlatform::IndexedPack::Ptr& pack)
{
    if (row < 0 || row >= m_packs.size() || !pack)
        return;
    m_packs[row] = pack;
    const QModelIndex idx = index(row, 0);
    emit dataChanged(idx, idx);
}

void ModPlatformResultModel::notifyRow(int row)
{
    if (row < 0 || row >= m_packs.size())
        return;
    const QModelIndex idx = index(row, 0);
    emit dataChanged(idx, idx);
}

QString ModPlatformResultModel::addonIdAt(int row) const
{
    const auto pack = packAt(row);
    return pack ? pack->addonId.toString() : QString();
}

int ModPlatformResultModel::indexOfAddon(const QString& addonId) const
{
    for (int i = 0; i < m_packs.size(); ++i) {
        if (m_packs.at(i) && m_packs.at(i)->addonId.toString() == addonId)
            return i;
    }
    return -1;
}

ModPlatform::IndexedPack::Ptr ModPlatformResultModel::packAt(int row) const
{
    if (row < 0 || row >= m_packs.size())
        return {};
    return m_packs.at(row);
}

void ModPlatformResultModel::setSelectionInfo(const QHash<QString, QString>& selected)
{
    if (m_selected == selected)
        return;
    m_selected = selected;
    if (!m_packs.isEmpty())
        emit dataChanged(index(0, 0), index(static_cast<int>(m_packs.size()) - 1, 0), { SelectedRole, SelectedVersionRole });
}

void ModPlatformResultModel::setInstalledInfo(const QHash<QString, QString>& installed)
{
    if (m_installed == installed)
        return;
    m_installed = installed;
    if (!m_packs.isEmpty())
        emit dataChanged(index(0, 0), index(static_cast<int>(m_packs.size()) - 1, 0),
                         { InstalledRole, InstalledVersionRole });
}
