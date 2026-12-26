// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML controller for exporting an instance to a zip archive, including a
 * checkable file list backed by the instance's .packignore file.
 */

#pragma once

#include <QAbstractListModel>
#include <QFileInfo>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QVector>

#include "QObjectPtr.h"
#include "tasks/Task.h"

class MinecraftInstance;
class QWidget;

class InstanceExportModel : public QAbstractListModel {
    Q_OBJECT

    Q_PROPERTY(int count READ count NOTIFY countChanged)

   public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        PathRole,
        DepthRole,
        IsDirRole,
        CheckStateRole,
    };
    Q_ENUM(Roles)

    struct Row {
        QString name;
        QString path;
        int depth = 0;
        bool isDir = false;
    };

    explicit InstanceExportModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return static_cast<int>(m_rows.size()); }
    void setRows(QVector<Row> rows);
    void setBlockedPaths(const QSet<QString>& blocked);
    const QSet<QString>& blockedPaths() const { return m_blocked; }
    int checkStateAt(int row) const;
    Q_INVOKABLE void toggle(int row);

   signals:
    void countChanged();
    void changed();

   private:
    QVector<Row> m_rows;
    QSet<QString> m_blocked;
};

class InstanceExportController : public QObject {
    Q_OBJECT

    Q_PROPERTY(InstanceExportModel* model READ model CONSTANT)
    Q_PROPERTY(QString instanceId READ instanceId NOTIFY instanceChanged)
    Q_PROPERTY(QString instanceName READ instanceName NOTIFY instanceChanged)
    Q_PROPERTY(QString summary READ summary NOTIFY summaryChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString status READ status NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY busyChanged)

   public:
    explicit InstanceExportController(QWidget* parentWidget = nullptr, QObject* parent = nullptr);
    ~InstanceExportController() override;

    InstanceExportModel* model() const { return m_model; }
    QString instanceId() const { return m_instanceId; }
    QString instanceName() const { return m_instanceName; }
    QString summary() const;
    bool busy() const { return m_busy; }
    QString status() const { return m_status; }
    double progress() const { return m_progress; }

    Q_INVOKABLE void openFor(const QString& instanceId);
    Q_INVOKABLE void close();
    Q_INVOKABLE void toggleRow(int row);
    Q_INVOKABLE QVariantMap packDefaults() const;
    Q_INVOKABLE void setPackMode(bool enabled);
    Q_INVOKABLE void exportArchive(const QVariantMap& options);
    Q_INVOKABLE void cancelExport();
    Q_INVOKABLE void openInstanceFolder();

   signals:
    void instanceChanged();
    void summaryChanged();
    void busyChanged();
    void exportFinished(const QString& path);
    void toastRequested(const QString& message);
    void errorOccurred(const QString& title, const QString& message);

   private:
    void buildRows();
    void startExport(Task::Ptr task, const QString& output);
    void loadIgnoreFile();
    void saveIgnoreFile();
    void saveIcon();
    bool isAlwaysIgnored(const QString& relativePath, const QFileInfo& info) const;
    bool shouldExclude(const QFileInfo& file) const;
    QString ignoreFilePath() const;
    void setBusy(bool busy, const QString& status = QString(), double progress = -1.0);
    void releaseTask(Task::Ptr& task);

    QWidget* m_parentWidget = nullptr;
    InstanceExportModel* m_model = nullptr;
    QPointer<MinecraftInstance> m_instance;
    bool m_packMode = false;
    QSet<QString> m_indexDirs;
    QString m_instanceId;
    QString m_instanceName;
    QString m_gamePrefix;
    Task::Ptr m_task;
    bool m_busy = false;
    QString m_status;
    double m_progress = -1.0;
};
