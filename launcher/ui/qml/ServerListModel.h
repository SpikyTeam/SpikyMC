// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Read/write model for an instance's servers.dat.
 */

#pragma once

#include <QAbstractListModel>
#include <QByteArray>
#include <QList>
#include <QString>

class ServerListModel : public QAbstractListModel {
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY countChanged)

   public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        AddressRole,
        HasIconRole,
    };
    Q_ENUM(Roles)

    explicit ServerListModel(const QString& filePath, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return m_servers.size(); }
    bool empty() const { return m_servers.isEmpty(); }

    Q_INVOKABLE void reload();
    Q_INVOKABLE void add(const QString& name, const QString& address);
    Q_INVOKABLE bool remove(int row);
    Q_INVOKABLE QString addressAt(int row) const;
    Q_INVOKABLE void openFolder();

   signals:
    void countChanged();
    void operationFailed(const QString& reason);

   private:
    struct Server {
        QString name;
        QString address;
        QByteArray icon;
        int acceptsTextures = 0;  // 0 = ask, 1 = always, 2 = never
    };

    bool load();
    bool save();

    QString m_filePath;
    QList<Server> m_servers;
};
