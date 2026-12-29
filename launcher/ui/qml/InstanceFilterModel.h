// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly filtering proxy over the launcher's InstanceList model.
 */

#pragma once

#include <QCollator>
#include <QHash>
#include <QSet>
#include <QSortFilterProxyModel>
#include <QString>

class InstanceList;
class MinecraftInstance;

class InstanceFilterModel : public QSortFilterProxyModel {
    Q_OBJECT

    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY searchQueryChanged)
    Q_PROPERTY(QString groupFilter READ groupFilter WRITE setGroupFilter NOTIFY groupFilterChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int runningCount READ runningCount NOTIFY runningCountChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY countChanged)

   public:
    enum Roles {
        IdRole = Qt::UserRole + 100,
        NameRole,
        GroupRole,
        MinecraftVersionRole,
        LoaderRole,
        IconKeyRole,
        RunningRole,
        CanLaunchRole,
        BrokenRole,
        DescriptionRole,
        LastPlayedRole,
        PlaytimeRole,
    };
    Q_ENUM(Roles)

    explicit InstanceFilterModel(InstanceList* list, QObject* parent = nullptr);

    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString& query);

    QString groupFilter() const { return m_groupFilter; }
    void setGroupFilter(const QString& group);

    int count() const { return rowCount(); }
    bool empty() const { return rowCount() == 0; }
    int runningCount() const;

    Q_INVOKABLE QString idAt(int row) const;

   signals:
    void searchQueryChanged();
    void groupFilterChanged();
    void countChanged();
    void runningCountChanged();

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;
    bool lessThan(const QModelIndex& left, const QModelIndex& right) const override;

   private:
    struct Metadata {
        QString minecraftVersion;
        QString loader;
        QString description;
    };

    void refreshCounters();
    void trackInstance(MinecraftInstance* instance);
    void invalidateInstance(MinecraftInstance* instance);
    void clearMetadata();
    Metadata metadataFor(MinecraftInstance* instance) const;

    InstanceList* m_list = nullptr;
    QString m_searchQuery;
    QString m_groupFilter;
    QCollator m_collator;
    mutable QHash<MinecraftInstance*, Metadata> m_metadata;
    mutable bool m_computingMetadata = false;
    QSet<MinecraftInstance*> m_trackedInstances;
};
