// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly list model for mod platform (Modrinth/CurseForge) projects.
 */

#pragma once

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QVariant>

#include "modplatform/ModIndex.h"

class ModPlatformResultModel : public QAbstractListModel {
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)

   public:
    enum Roles {
        AddonIdRole = Qt::UserRole + 1,
        NameRole,
        DescriptionRole,
        AuthorRole,
        LogoUrlRole,
        WebsiteUrlRole,
        SelectedRole,
        SelectedVersionRole,
        InstalledRole,
        InstalledVersionRole,
        ArchivedRole,
        SlugRole,
        ResourceTypeRole,
    };
    Q_ENUM(Roles)

    explicit ModPlatformResultModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return static_cast<int>(m_packs.size()); }
    void clear();
    void append(const QList<ModPlatform::IndexedPack::Ptr>& packs);
    void replacePack(int row, const ModPlatform::IndexedPack::Ptr& pack);
    void notifyRow(int row);
    int indexOfAddon(const QString& addonId) const;
    Q_INVOKABLE QString addonIdAt(int row) const;
    ModPlatform::IndexedPack::Ptr packAt(int row) const;

    void setSelectionInfo(const QHash<QString, QString>& selected);
    void setInstalledInfo(const QHash<QString, QString>& installed);

   signals:
    void countChanged();

   private:
    QList<ModPlatform::IndexedPack::Ptr> m_packs;
    QHash<QString, QString> m_selected;
    QHash<QString, QString> m_installed;
};
