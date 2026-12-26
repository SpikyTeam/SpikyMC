// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly proxy over the launcher's AccountList model.
 */

#pragma once

#include <QIdentityProxyModel>

class AccountList;

class AccountListModel : public QIdentityProxyModel {
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY countChanged)
    Q_PROPERTY(QString defaultAccountName READ defaultAccountName NOTIFY defaultAccountChanged)
    Q_PROPERTY(bool defaultAccountHasFace READ defaultAccountHasFace NOTIFY defaultAccountChanged)
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

   public:
    enum Roles {
        InternalIdRole = Qt::UserRole + 120,
        NameRole,
        TypeRole,
        TypeLabelRole,
        StatusRole,
        IsDefaultRole,
        ActiveRole,
        ErrorRole,
        NeedsRefreshRole,
        HasFaceRole,
        ProviderRole,
    };
    Q_ENUM(Roles)

    explicit AccountListModel(AccountList* list, QObject* parent = nullptr);

    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return rowCount(); }
    bool empty() const { return rowCount() == 0; }
    QString defaultAccountName() const;
    bool defaultAccountHasFace() const;
    int revision() const { return m_revision; }

   signals:
    void countChanged();
    void defaultAccountChanged();
    void revisionChanged();

   private:
    AccountList* m_list = nullptr;
    int m_revision = 0;
};
