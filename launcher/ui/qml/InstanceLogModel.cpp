// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 */

#include "InstanceLogModel.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

#include "FileSystem.h"
#include "launch/LaunchTask.h"
#include "minecraft/MinecraftInstance.h"

namespace {
constexpr int kMaxFileLines = 4000;
constexpr qint64 kMaxFileBytes = 512 * 1024;
}  // namespace

InstanceLogModel::InstanceLogModel(MinecraftInstance* instance, QObject* parent)
    : QIdentityProxyModel(parent), m_instance(instance), m_fileModel(new QStringListModel(this))
{
    m_sourceLabel = tr("No log available");
    setSource(m_fileModel, m_sourceLabel);
    loadLatestLog();
}

int InstanceLogModel::count() const
{
    return rowCount();
}

QVariant InstanceLogModel::data(const QModelIndex& index, int role) const
{
    if (role == TextRole)
        return QIdentityProxyModel::data(index, Qt::DisplayRole);
    if (role == LevelRole)
        return QIdentityProxyModel::data(index, LogModel::LevelRole);
    return QIdentityProxyModel::data(index, role);
}

QHash<int, QByteArray> InstanceLogModel::roleNames() const
{
    return { { TextRole, "text" }, { LevelRole, "level" } };
}

QString InstanceLogModel::toPlainText() const
{
    if (m_liveModel)
        return m_liveModel->toPlainText();

    QString out;
    const QStringList lines = m_fileModel->stringList();
    out.reserve(lines.size() * 80);
    for (const QString& line : lines)
        out.append(line + QLatin1Char('\n'));
    return out;
}

void InstanceLogModel::clear()
{
    if (m_liveModel) {
        m_liveModel->clear();
    } else {
        m_fileModel->setStringList({});
        emit countChanged();
    }
}

void InstanceLogModel::reload()
{
    if (!m_liveModel)
        loadLatestLog();
}

void InstanceLogModel::attachTask(LaunchTask* task)
{
    if (!task) {
        m_liveModel.reset();
        loadLatestLog();
        return;
    }

    auto logModel = task->getLogModel();
    if (!logModel || logModel.get() == m_liveModel.get())
        return;

    m_liveModel = logModel;
    setSource(m_liveModel.get(), tr("Live console"));
}

void InstanceLogModel::setSource(QAbstractItemModel* model, const QString& label)
{
    for (const auto& connection : m_sourceConnections)
        disconnect(connection);
    m_sourceConnections.clear();

    setSourceModel(model);
    m_sourceLabel = label;

    if (model) {
        auto notify = [this] { emit countChanged(); };
        m_sourceConnections << connect(model, &QAbstractItemModel::rowsInserted, this, notify);
        m_sourceConnections << connect(model, &QAbstractItemModel::rowsRemoved, this, notify);
        m_sourceConnections << connect(model, &QAbstractItemModel::modelReset, this, notify);
    }

    emit countChanged();
    emit sourceChanged();
}

void InstanceLogModel::loadLatestLog()
{
    if (!m_instance) {
        setSource(m_fileModel, tr("No log available"));
        return;
    }

    const QDir logsDir(FS::PathCombine(m_instance->gameRoot(), QStringLiteral("logs")));
    QString path = logsDir.absoluteFilePath(QStringLiteral("latest.log"));
    QString label = QStringLiteral("logs/latest.log");

    if (!QFileInfo::exists(path)) {
        const QFileInfoList entries = logsDir.entryInfoList({ QStringLiteral("*.log") }, QDir::Files, QDir::Time);
        if (entries.isEmpty()) {
            m_fileModel->setStringList({});
            setSource(m_fileModel, tr("No log available"));
            return;
        }
        path = entries.first().absoluteFilePath();
        label = QStringLiteral("logs/") + entries.first().fileName();
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        m_fileModel->setStringList({});
        setSource(m_fileModel, tr("Cannot read logs"));
        return;
    }

    const qint64 size = file.size();
    if (size > kMaxFileBytes)
        file.seek(size - kMaxFileBytes);

    QString text = QString::fromUtf8(file.readAll());
    file.close();

    QStringList lines = text.split(QLatin1Char('\n'), Qt::KeepEmptyParts);
    if (size > kMaxFileBytes && !lines.isEmpty())
        lines.removeFirst();  // the first line is likely cut in half
    for (QString& line : lines)
        line.remove(QLatin1Char('\r'));
    while (lines.size() > kMaxFileLines)
        lines.removeFirst();
    if (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();

    m_fileModel->setStringList(lines);
    setSource(m_fileModel, label);
}
