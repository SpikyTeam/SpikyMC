// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-friendly list model over the launcher's SkinList.
 */

#pragma once

#include <QAbstractListModel>
#include <QStringList>

class SkinList;

class SkinListModel : public QAbstractListModel {
    Q_OBJECT

    Q_PROPERTY(int count READ rowCount NOTIFY changed)
    Q_PROPERTY(int revision READ revision NOTIFY changed)

   public:
    enum Roles {
        NameRole = Qt::UserRole + 220,
        KeyRole,
        ModelRole,
        CapeIdRole,
        UrlRole,
        IsCurrentRole,
        ValidRole,
    };
    Q_ENUM(Roles)

    explicit SkinListModel(QObject* parent = nullptr);
    ~SkinListModel() override;

    void setSkinList(SkinList* list);
    void setCurrentSkinUrl(const QString& url);
    QString currentSkinUrl() const { return m_currentSkinUrl; }
    int revision() const { return m_revision; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE QString keyAt(int row) const { return keyForRow(row); }

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

   signals:
    void changed();

   private:
    void onSourceChanged();
    void syncImages();
    QString keyForRow(int row) const;

    SkinList* m_list = nullptr;
    QString m_currentSkinUrl;
    QStringList m_registeredKeys;
    int m_revision = 0;
};
