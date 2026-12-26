// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly proxy over the launcher's AccountList model.
 */

#include "AccountListModel.h"

#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"

namespace {
QString statusLabel(AccountState state)
{
    switch (state) {
        case AccountState::Online:
            return QObject::tr("Ready");
        case AccountState::Offline:
            return QObject::tr("Offline mode");
        case AccountState::Working:
            return QObject::tr("Signing in...");
        case AccountState::Errored:
            return QObject::tr("Needs attention");
        case AccountState::Expired:
            return QObject::tr("Session expired");
        case AccountState::Disabled:
            return QObject::tr("Disabled");
        case AccountState::Gone:
            return QObject::tr("Missing");
        case AccountState::Unchecked:
        default:
            return QObject::tr("Not checked");
    }
}
}  // namespace

AccountListModel::AccountListModel(AccountList* list, QObject* parent)
    : QIdentityProxyModel(parent), m_list(list)
{
    setSourceModel(list);
    const auto update = [this] {
        m_revision++;
        emit countChanged();
        emit defaultAccountChanged();
        emit revisionChanged();
        if (rowCount() > 0)
            emit dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1));
    };
    connect(this, &QAbstractItemModel::modelReset, this, update);
    connect(this, &QAbstractItemModel::rowsInserted, this, update);
    connect(this, &QAbstractItemModel::rowsRemoved, this, update);
    connect(this, &QAbstractItemModel::layoutChanged, this, update);
    connect(this, &QAbstractItemModel::dataChanged, this, [this] { emit revisionChanged(); });
    connect(list, &AccountList::defaultAccountChanged, this, update);
    connect(list, &AccountList::listChanged, this, update);
    connect(list, &AccountList::listActivityChanged, this, update);
}

QVariant AccountListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid())
        return {};

    auto account = m_list->at(index.row());
    if (!account)
        return {};

    switch (role) {
        case InternalIdRole:
            return account->internalId();
        case NameRole:
            return account->profileName();
        case TypeRole:
            return account->typeString();
        case TypeLabelRole:
            switch (account->accountType()) {
                case AccountType::MSA:
                    return QObject::tr("Microsoft");
                case AccountType::Ely:
                    return QObject::tr("Ely.by");
                case AccountType::Offline:
                    return QObject::tr("Offline");
            }
            return QObject::tr("Unknown");
        case StatusRole:
            return statusLabel(account->accountState());
        case IsDefaultRole:
            return m_list->defaultAccount() == account;
        case ActiveRole:
            return account->isActive();
        case ErrorRole:
            return account->lastError();
        case NeedsRefreshRole:
            return account->shouldRefresh();
        case HasFaceRole:
            return account->hasFace();
        case ProviderRole:
            switch (account->accountType()) {
                case AccountType::MSA:
                    return QStringLiteral("msa");
                case AccountType::Ely:
                    return QStringLiteral("ely");
                case AccountType::Offline:
                    return QStringLiteral("offline");
            }
            return QStringLiteral("unknown");
        default:
            return {};
    }
}

QHash<int, QByteArray> AccountListModel::roleNames() const
{
    return {
        { InternalIdRole, "internalId" },
        { NameRole, "name" },
        { TypeRole, "type" },
        { TypeLabelRole, "typeLabel" },
        { StatusRole, "status" },
        { IsDefaultRole, "isDefault" },
        { ActiveRole, "active" },
        { ErrorRole, "error" },
        { NeedsRefreshRole, "needsRefresh" },
        { HasFaceRole, "hasFace" },
        { ProviderRole, "provider" },
    };
}

QString AccountListModel::defaultAccountName() const
{
    const auto account = m_list->defaultAccount();
    return account ? account->profileName() : QString();
}

bool AccountListModel::defaultAccountHasFace() const
{
    const auto account = m_list->defaultAccount();
    return account && account->hasFace();
}
