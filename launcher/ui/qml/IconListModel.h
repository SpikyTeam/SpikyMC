// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly proxy over the launcher icon list.
 */

#pragma once

#include <QSortFilterProxyModel>
#include <QString>

class IconList;

class IconListModel : public QSortFilterProxyModel {
    Q_OBJECT

    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged)
    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY categoryChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

   public:
    enum Roles {
        KeyRole = Qt::UserRole + 200,
        NameRole,
        BuiltinRole,
    };
    Q_ENUM(Roles)

    explicit IconListModel(IconList* icons, QObject* parent = nullptr);

    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString search() const { return m_search; }
    void setSearch(const QString& search);

    QString category() const { return m_category; }
    void setCategory(const QString& category);

    int count() const { return rowCount(); }
    Q_INVOKABLE QString keyAt(int row) const;
    Q_INVOKABLE bool isBuiltin(const QString& key) const;
    Q_INVOKABLE void addFromFiles();
    Q_INVOKABLE void removeIcon(const QString& key);
    Q_INVOKABLE void openFolder();

   signals:
    void searchChanged();
    void categoryChanged();
    void countChanged();

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

   private:
    IconList* m_icons = nullptr;
    QString m_search;
    QString m_category = QStringLiteral("all");
};
