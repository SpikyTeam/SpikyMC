// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly list model over the launcher's SkinList.
 */

#include "SkinListModel.h"

#include <utility>

#include "ImageProviders.h"
#include "minecraft/skins/SkinList.h"
#include "minecraft/skins/SkinModel.h"

SkinListModel::SkinListModel(QObject* parent) : QAbstractListModel(parent) {}

SkinListModel::~SkinListModel()
{
    for (const QString& key : std::as_const(m_registeredKeys))
        SkinImageStore::removeImage(key);
}

void SkinListModel::setSkinList(SkinList* list)
{
    if (m_list == list)
        return;
    if (m_list)
        m_list->disconnect(this);
    m_list = list;
    if (m_list) {
        connect(m_list, &QAbstractItemModel::modelReset, this, &SkinListModel::onSourceChanged);
        connect(m_list, &QAbstractItemModel::rowsInserted, this, &SkinListModel::onSourceChanged);
        connect(m_list, &QAbstractItemModel::rowsRemoved, this, &SkinListModel::onSourceChanged);
        connect(m_list, &QAbstractItemModel::layoutChanged, this, &SkinListModel::onSourceChanged);
        connect(m_list, &QAbstractItemModel::dataChanged, this, &SkinListModel::onSourceChanged);
    }
    // A different SkinList means a different account's library.
    for (const QString& key : std::as_const(m_registeredKeys))
        SkinImageStore::removeImage(key);
    m_registeredKeys.clear();
    refresh();
}

void SkinListModel::setCurrentSkinUrl(const QString& url)
{
    if (m_currentSkinUrl == url)
        return;
    m_currentSkinUrl = url;
    if (rowCount() > 0)
        emit dataChanged(index(0, 0), index(rowCount() - 1, 0), { IsCurrentRole });
}

void SkinListModel::refresh()
{
    syncImages();
    beginResetModel();
    endResetModel();
    m_revision++;
    emit changed();
}

void SkinListModel::onSourceChanged()
{
    refresh();
}

void SkinListModel::syncImages()
{
    for (const QString& key : std::as_const(m_registeredKeys))
        SkinImageStore::removeImage(key);
    m_registeredKeys.clear();
    if (!m_list)
        return;

    const int rows = m_list->rowCount();
    for (int row = 0; row < rows; ++row) {
        const QString name = m_list->data(m_list->index(row, 0), Qt::DisplayRole).toString();
        const SkinModel* skin = m_list->skin(name);
        if (!skin)
            continue;
        const QString previewKey = QStringLiteral("preview/") + name;
        const QString textureKey = QStringLiteral("texture/") + name;
        SkinImageStore::setImage(previewKey, skin->getPreview());
        SkinImageStore::setImage(textureKey, skin->getTexture());
        m_registeredKeys.append(previewKey);
        m_registeredKeys.append(textureKey);
    }
}

QString SkinListModel::keyForRow(int row) const
{
    if (!m_list || row < 0 || row >= m_list->rowCount())
        return {};
    return m_list->data(m_list->index(row, 0), Qt::DisplayRole).toString();
}

int SkinListModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid() || !m_list)
        return 0;
    return m_list->rowCount();
}

QVariant SkinListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || !m_list)
        return {};
    const QString key = keyForRow(index.row());
    const SkinModel* skin = m_list->skin(key);
    if (!skin)
        return {};

    switch (role) {
        case NameRole:
        case Qt::DisplayRole:
            return skin->name();
        case KeyRole:
            return skin->name();
        case ModelRole:
            return skin->getModel() == SkinModel::SLIM ? QStringLiteral("slim") : QStringLiteral("classic");
        case CapeIdRole:
            return skin->getCapeId();
        case UrlRole:
            return skin->getURL();
        case IsCurrentRole:
            return !m_currentSkinUrl.isEmpty() && skin->getURL() == m_currentSkinUrl;
        case ValidRole:
            return skin->isValid();
        default:
            return {};
    }
}

QHash<int, QByteArray> SkinListModel::roleNames() const
{
    return {
        { NameRole, "name" },
        { KeyRole, "key" },
        { ModelRole, "variant" },
        { CapeIdRole, "capeId" },
        { UrlRole, "url" },
        { IsCurrentRole, "isCurrent" },
        { ValidRole, "valid" },
    };
}
