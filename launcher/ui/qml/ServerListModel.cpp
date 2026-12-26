// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 */

#include "ServerListModel.h"

#include <QDir>
#include <QFileInfo>
#include <QUrl>
#include <sstream>

#include <io/stream_reader.h>
#include <tag_compound.h>
#include <tag_list.h>
#include <tag_primitive.h>
#include <tag_string.h>

#include "DesktopServices.h"
#include "FileSystem.h"

ServerListModel::ServerListModel(const QString& filePath, QObject* parent) : QAbstractListModel(parent), m_filePath(filePath)
{
    load();
}

int ServerListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_servers.size());
}

QVariant ServerListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_servers.size())
        return {};

    const Server& server = m_servers.at(index.row());
    switch (role) {
        case NameRole:
            return server.name;
        case AddressRole:
            return server.address;
        case HasIconRole:
            return !server.icon.isEmpty();
        default:
            return {};
    }
}

QHash<int, QByteArray> ServerListModel::roleNames() const
{
    return {
        { NameRole, "name" },
        { AddressRole, "address" },
        { HasIconRole, "hasIcon" },
    };
}

void ServerListModel::reload()
{
    beginResetModel();
    load();
    endResetModel();
    emit countChanged();
}

void ServerListModel::add(const QString& name, const QString& address)
{
    const QString trimmedName = name.trimmed();
    const QString trimmedAddress = address.trimmed();
    if (trimmedAddress.isEmpty()) {
        emit operationFailed(tr("The server address cannot be empty."));
        return;
    }

    Server server;
    server.name = trimmedName.isEmpty() ? trimmedAddress : trimmedName;
    server.address = trimmedAddress;

    beginInsertRows(QModelIndex(), static_cast<int>(m_servers.size()), static_cast<int>(m_servers.size()));
    m_servers.append(server);
    endInsertRows();
    emit countChanged();

    if (!save())
        emit operationFailed(tr("The server list could not be written to disk."));
}

bool ServerListModel::remove(int row)
{
    if (row < 0 || row >= m_servers.size())
        return false;

    beginRemoveRows(QModelIndex(), row, row);
    m_servers.removeAt(row);
    endRemoveRows();
    emit countChanged();

    if (!save())
        emit operationFailed(tr("The server list could not be written to disk."));
    return true;
}

QString ServerListModel::addressAt(int row) const
{
    if (row < 0 || row >= m_servers.size())
        return {};
    return m_servers.at(row).address;
}

void ServerListModel::openFolder()
{
    DesktopServices::openPath(QFileInfo(m_filePath).absolutePath(), true);
}

bool ServerListModel::load()
{
    m_servers.clear();

    if (!QFileInfo::exists(m_filePath))
        return true;

    try {
        auto res = FS::read(m_filePath);
        if (!res)
            return false;

        const QByteArray input = res.value();
        std::istringstream stream(std::string(input.constData(), static_cast<size_t>(input.size())));
        const auto pair = nbt::io::read_compound(stream);
        if (pair.first != "" || !pair.second)
            return false;

        if (!pair.second->has_key("servers"))
            return true;

        auto& list = pair.second->at("servers").as<nbt::tag_list>();
        for (auto iter = list.begin(); iter != list.end(); ++iter) {
            auto& tag = (*iter).as<nbt::tag_compound>();

            Server server;
            server.address = QString::fromUtf8(std::string(tag["ip"]).c_str());
            server.name = QString::fromUtf8(std::string(tag["name"]).c_str());
            if (server.name.isEmpty())
                server.name = server.address;

            if (tag.has_key("icon", nbt::tag_type::String)) {
                const std::string base64(tag["icon"]);
                server.icon = QByteArray::fromBase64(base64.c_str());
            }

            if (tag.has_key("acceptTextures", nbt::tag_type::Byte))
                server.acceptsTextures = tag["acceptTextures"].as<nbt::tag_byte>().get() ? 1 : 2;

            m_servers.append(server);
        }
        return true;
    } catch (...) {
        return false;
    }
}

bool ServerListModel::save()
{
    try {
        if (!FS::ensureFilePathExists(m_filePath))
            return false;

        nbt::tag_compound out;
        nbt::tag_list list;
        for (const Server& server : m_servers) {
            nbt::tag_compound entry;
            entry.insert("name", server.name.trimmed().toUtf8().toStdString());
            entry.insert("ip", server.address.trimmed().toUtf8().toStdString());
            if (!server.icon.isEmpty())
                entry.insert("icon", server.icon.toBase64().toStdString());
            if (server.acceptsTextures != 0)
                entry.insert("acceptTextures", nbt::tag_byte(server.acceptsTextures == 1));
            list.push_back(std::move(entry));
        }
        out.insert("servers", nbt::value(std::move(list)));

        std::ostringstream stream;
        nbt::io::write_tag("", out, stream);
        const QByteArray data(stream.str().data(), static_cast<int>(stream.str().size()));
        return FS::write(m_filePath, data).has_value();
    } catch (...) {
        return false;
    }
}
