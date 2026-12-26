// SPDX-License-Identifier: GPL-3.0-only
/*
 *  SpikyMC - Minecraft Launcher
 *  Copyright (c) 2024 Leia uwu <leia@tutamail.com>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "PrintServers.h"
#include "QHostInfo"

PrintServers::PrintServers(LaunchTask* parent, const QStringList& servers) : LaunchStep(parent)
{
    m_servers = servers;
}

void PrintServers::executeTask()
{
    if (m_servers.isEmpty()) {
        emitSucceeded();
        return;
    }

    // This step is purely informational. Never let a slow or broken DNS
    // resolver delay the actual launch for minutes.
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, &PrintServers::finish);
    m_timeout.start(3000);

    for (const QString& server : m_servers) {
        QHostInfo::lookupHost(server, this, &PrintServers::resolveServer);
    }
}

void PrintServers::resolveServer(const QHostInfo& host_info)
{
    if (m_finished) {
        return;
    }

    QString server = host_info.hostName();
    QString addresses = server + " resolves to:\n  ";

    const auto resolved = host_info.addresses();
    if (!resolved.isEmpty()) {
        for (int i = 0; i < resolved.size(); ++i) {
            addresses += resolved.at(i).toString();
            if (i + 1 < resolved.size()) {
                addresses += ", ";
            }
        }
    } else {
        addresses += "N/A";
    }
    addresses += "\n";

    m_server_to_address.insert(server, addresses);

    // print server info in order once all servers are resolved
    if (m_server_to_address.size() >= m_servers.size()) {
        finish();
    }
}

void PrintServers::finish()
{
    if (m_finished) {
        return;
    }
    m_finished = true;
    m_timeout.stop();

    for (const QString& server : m_servers) {
        const QString text = m_server_to_address.value(server, server + " resolves to:\n  N/A (timed out)\n");
        emit logLine(text, MessageLevel::Launcher);
    }
    emitSucceeded();
}

bool PrintServers::canAbort() const
{
    return true;
}
