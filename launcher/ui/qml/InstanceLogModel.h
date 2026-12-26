// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Log model for the instance window.  While a game is running it mirrors the
 * live launch log; otherwise it falls back to the tail of the newest log file.
 */

#pragma once

#include <QIdentityProxyModel>
#include <QObjectPtr.h>
#include <QString>
#include <QStringListModel>

#include "launch/LogModel.h"

class LaunchTask;
class MinecraftInstance;

class InstanceLogModel : public QIdentityProxyModel {
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool live READ live NOTIFY sourceChanged)
    Q_PROPERTY(QString sourceLabel READ sourceLabel NOTIFY sourceChanged)

   public:
    enum Roles {
        TextRole = Qt::UserRole + 1,
        LevelRole,
    };
    Q_ENUM(Roles)

    explicit InstanceLogModel(MinecraftInstance* instance, QObject* parent = nullptr);

    int count() const;
    bool live() const { return !m_liveModel.isNull(); }
    QString sourceLabel() const { return m_sourceLabel; }

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE QString toPlainText() const;
    Q_INVOKABLE void clear();
    Q_INVOKABLE void reload();

   public slots:
    void attachTask(LaunchTask* task);

   signals:
    void countChanged();
    void sourceChanged();

   private:
    void setSource(QAbstractItemModel* model, const QString& label);
    void loadLatestLog();

    MinecraftInstance* m_instance = nullptr;
    shared_qobject_ptr<LogModel> m_liveModel;
    QStringListModel* m_fileModel = nullptr;
    QString m_sourceLabel;
    QList<QMetaObject::Connection> m_sourceConnections;
};
