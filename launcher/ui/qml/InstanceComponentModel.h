// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly list model over the instance's PackProfile components.
 */

#pragma once

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QString>
#include <QVariantMap>

class PackProfile;

class InstanceComponentModel : public QAbstractListModel {
    Q_OBJECT

    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

   public:
    enum Roles {
        UidRole = Qt::UserRole + 1,
        NameRole,
        VersionRole,
        VersionLabelRole,
        EnabledRole,
        CanDisableRole,
        CanRemoveRole,
        CanMoveUpRole,
        CanMoveDownRole,
        CanChangeVersionRole,
        CanCustomizeRole,
        CanEditRole,
        CanRevertRole,
        CustomRole,
        ImportantRole,
        DependencyOnlyRole,
        SeverityRole,
        StatusRole,
        ProblemsRole,
        ProblemCountRole,
    };
    Q_ENUM(Roles)

    explicit InstanceComponentModel(PackProfile* profile, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString search() const { return m_search; }
    void setSearch(const QString& search);
    int count() const { return rowCount(); }
    int revision() const { return m_revision; }

    Q_INVOKABLE int rowForUid(const QString& uid) const;
    Q_INVOKABLE QString uidAt(int row) const;
    Q_INVOKABLE QVariantMap infoForUid(const QString& uid) const;

   signals:
    void searchChanged();
    void countChanged();
    void revisionChanged();

   private:
    QVariantMap infoForComponent(int profileRow) const;
    void rebuildRows(bool reset);
    void profileReset();
    void profileDataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight);

    PackProfile* m_profile = nullptr;
    QList<int> m_rows;
    QString m_search;
    int m_revision = 0;
};
