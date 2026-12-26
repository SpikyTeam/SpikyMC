// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * List model that exposes an instance's resource folders (mods, resource packs,
 * shader packs, data packs) to QML with friendly role names.
 */

#pragma once

#include <QSortFilterProxyModel>
#include <QString>

class ResourceFolderModel;

class ResourceListModel : public QSortFilterProxyModel {
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY countChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString kind READ kind CONSTANT)
    Q_PROPERTY(QString folder READ folder NOTIFY folderChanged)

   public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        VersionRole,
        EnabledRole,
        ProviderRole,
        SizeRole,
        FileNameRole,
        IssuesRole,
        LockedRole,
    };
    Q_ENUM(Roles)

    explicit ResourceListModel(ResourceFolderModel* source, const QString& kind, QObject* parent = nullptr);
    ~ResourceListModel() override;

    int count() const;
    bool empty() const;
    bool busy() const { return m_busy; }
    QString kind() const { return m_kind; }
    QString folder() const;

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setFilter(const QString& text);
    Q_INVOKABLE void setEnabled(int row, bool enabled);
    Q_INVOKABLE void remove(int row, const QString& expectedFile);
    Q_INVOKABLE void reveal(int row);
    Q_INVOKABLE void openFolder();
    Q_INVOKABLE void installFromDisk();
    Q_INVOKABLE QString nameAt(int row) const;

    ResourceFolderModel* folderModel() const { return m_folder; }

   signals:
    void countChanged();
    void busyChanged();
    void folderChanged();

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

   private:
    void startWatching();
    void stopWatching();
    void setBusy(bool busy);

    ResourceFolderModel* m_folder = nullptr;
    QString m_kind;
    QString m_filterText;
    bool m_busy = false;
    bool m_watching = false;
};
