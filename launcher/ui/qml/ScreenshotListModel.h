// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Simple directory-backed model for an instance's screenshots.
 */

#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QFileInfoList>
#include <QList>
#include <QSize>
#include <QString>

class ScreenshotListModel : public QAbstractListModel {
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY countChanged)
    Q_PROPERTY(QString folder READ folder CONSTANT)

   public:
    enum Roles {
        FileNameRole = Qt::UserRole + 1,
        UrlRole,
        WidthRole,
        HeightRole,
        SizeRole,
        ModifiedRole,
    };
    Q_ENUM(Roles)

    explicit ScreenshotListModel(const QString& folder, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return m_shots.size(); }
    bool empty() const { return m_shots.isEmpty(); }
    QString folder() const { return m_folder; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void openFolder();
    Q_INVOKABLE bool remove(int row);
    Q_INVOKABLE void open(int row);

   signals:
    void countChanged();

   private:
    struct Shot {
        QString path;
        QString fileName;
        QString url;
        QSize size;
        qint64 bytes = 0;
        QDateTime modified;
    };

    QString m_folder;
    QList<Shot> m_shots;
};
