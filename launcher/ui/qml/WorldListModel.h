// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML adapter around the launcher's WorldList model.
 */

#pragma once

#include <QIdentityProxyModel>
#include <QString>

class WorldList;

class WorldListModel : public QIdentityProxyModel {
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY countChanged)

   public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        FolderNameRole,
        GameModeRole,
        LastPlayedRole,
        SizeRole,
        IconUrlRole,
        SeedRole,
    };
    Q_ENUM(Roles)

    explicit WorldListModel(WorldList* source, QObject* parent = nullptr);

    int count() const;
    bool empty() const;

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void openFolder();
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void copy(int row);

   signals:
    void countChanged();
    void operationFailed(const QString& reason);
    void operationFinished(const QString& message);

   private:
    WorldList* m_worlds = nullptr;
};
