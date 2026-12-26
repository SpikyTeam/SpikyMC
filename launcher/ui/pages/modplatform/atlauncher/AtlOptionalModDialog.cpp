// SPDX-License-Identifier: GPL-3.0-only
/*
 *  SpikyMC - Minecraft Launcher
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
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
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2021 Jamie Mansfield <jmansfield@cadixdev.org>
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "AtlOptionalModDialog.h"
#include "ui/qml/QmlPromptDialog.h"
#include "ui/qml/QmlTypes.h"
#include "Application.h"
#include "BuildConfig.h"
#include "Json.h"
#include "modplatform/atlauncher/ATLShareCode.h"

#include "net/ApiRequest.h"

AtlOptionalModListModel::AtlOptionalModListModel(QDialog* parent,
                                                 const ATLauncher::PackVersion& version,
                                                 QList<ATLauncher::VersionMod> mods)
    : QAbstractListModel(parent), m_dialog(parent), m_version(version), m_mods(std::move(mods))
{
    // fill mod index
    for (int i = 0; i < m_mods.size(); i++) {
        auto mod = m_mods.at(i);
        m_index[mod.name] = i;
    }

    // set initial state
    for (int i = 0; i < m_mods.size(); i++) {
        auto mod = m_mods.at(i);
        if (mod.selected)
            setMod(mod, i, true, false);
    }
}

QList<QString> AtlOptionalModListModel::getResult()
{
    QList<QString> result;

    for (const auto& mod : m_mods) {
        if (m_selection[mod.name]) {
            result.push_back(mod.name);
        }
    }

    return result;
}

int AtlOptionalModListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : m_mods.size();
}

QHash<int, QByteArray> AtlOptionalModListModel::roleNames() const
{
    return { { NameRole, "modName" }, { DescriptionRole, "description" }, { SelectedRole, "chosen" },
             { RecommendedRole, "recommended" }, { ColorRole, "accent" }, { HiddenRole, "hiddenMod" } };
}

QVariant AtlOptionalModListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_mods.size())
        return {};
    const auto& mod = m_mods.at(index.row());
    switch (role) {
        case NameRole: return mod.name;
        case DescriptionRole: return mod.description;
        case SelectedRole: return m_selection.value(mod.name);
        case RecommendedRole: return mod.recommended;
        case HiddenRole: return mod.effectively_hidden;
        case ColorRole: {
            const QColor color("#" + m_version.colours.value(mod.colour));
            return color.isValid() ? color.name() : QString();
        }
        default: return {};
    }
}

void AtlOptionalModListModel::install()
{
    if (!loading())
        m_dialog->accept();
}

void AtlOptionalModListModel::cancel()
{
    m_dialog->reject();
}

void AtlOptionalModListModel::useShareCode(const QString& code)
{
    if (loading() || code.trimmed().isEmpty())
        return;
    m_error.clear();
    m_jobPtr.reset(new NetJob("Atl::Request", APPLICATION->network()));
    emit requestChanged();
    auto url = BuildConfig.ATL_API_BASE_URL + "share-codes/" + QString::fromLatin1(QUrl::toPercentEncoding(code.trimmed()));
    auto [action, response] = Net::ApiRequest::makeByteArray(QUrl(url));
    m_jobPtr->addNetAction(action);

    connect(m_jobPtr.get(), &NetJob::succeeded, this, [this, response] { shareCodeSuccess(response); });
    connect(m_jobPtr.get(), &NetJob::failed, this, &AtlOptionalModListModel::shareCodeFailure);

    m_jobPtr->start();
}

void AtlOptionalModListModel::shareCodeSuccess(QByteArray* responsePtr)
{
    // NOTE(TheKodeToad): moving the response out to avoid it from being destroyed by jobPtr.reset()
    QByteArray responseData = std::move(*responsePtr);
    m_jobPtr.reset();

    auto doc = Json::requireDocument(responseData);
    if (!doc) {
        shareCodeFailure(doc.error());
        return;
    }
    auto obj = doc->object();

    ATLauncher::ShareCodeResponse response;
    auto result = ATLauncher::loadShareCodeResponse(response, obj);
    if (!result) {
        shareCodeFailure(result.error());
        return;
    }

    if (response.error) {
        shareCodeFailure(response.message);
        return;
    }

    if (!response.data.version.isEmpty() && !m_version.version.isEmpty() && response.data.version != m_version.version) {
        shareCodeFailure(tr("This code is for version %1.").arg(response.data.version));
        return;
    }
    QStringList names;
    for (const auto& mod : response.data.mods) {
        if (mod.selected)
            names.append(mod.name);
    }
    replaceSelection(names);
    emit requestChanged();
}

void AtlOptionalModListModel::shareCodeFailure(const QString& reason)
{
    m_jobPtr.reset();
    m_error = tr("Could not apply the share code: %1").arg(reason);
    emit requestChanged();
}

void AtlOptionalModListModel::selectRecommended()
{
    QStringList names;
    for (const auto& mod : std::as_const(m_mods))
        if (mod.recommended)
            names.append(mod.name);
    replaceSelection(names);
}

void AtlOptionalModListModel::clearAll()
{
    replaceSelection({});
}

void AtlOptionalModListModel::replaceSelection(const QStringList& names)
{
    m_selection.clear();
    m_dependents.clear();
    for (const auto& name : names) {
        const int row = m_index.value(name, -1);
        if (row >= 0)
            setMod(m_mods.at(row), row, true, false);
    }
    if (!m_mods.isEmpty())
        emit dataChanged(index(0), index(m_mods.size() - 1), { SelectedRole });
}

void AtlOptionalModListModel::toggle(int row)
{
    if (loading() || row < 0 || row >= m_mods.size())
        return;
    const auto& mod = m_mods.at(row);
    auto enable = !m_selection[mod.name];

    // If there is a warning for the mod, display that first (if we would be enabling the mod)
    if (enable && !mod.warning.isEmpty() && m_version.warnings.contains(mod.warning)) {
        if (!QmlPromptDialog::confirm(m_dialog, tr("Enable %1?").arg(mod.name), m_version.warnings.value(mod.warning),
                                      tr("Enable"), tr("Cancel"))) {
            return;
        }
    }

    setMod(mod, row, enable);
}

void AtlOptionalModListModel::setMod(const ATLauncher::VersionMod& mod, int index, bool enable, bool shouldEmit)
{
    if (m_selection[mod.name] == enable)
        return;

    m_selection[mod.name] = enable;

    // disable other mods in the group, if applicable
    if (enable && !mod.group.isEmpty()) {
        for (int i = 0; i < m_mods.size(); i++) {
            if (index == i)
                continue;
            auto other = m_mods.at(i);

            if (mod.group == other.group) {
                setMod(other, i, false, shouldEmit);
            }
        }
    }

    for (const auto& dependencyName : mod.depends) {
        auto dependencyIndex = m_index.value(dependencyName, -1);
        if (dependencyIndex < 0)
            continue;
        auto dependencyMod = m_mods.at(dependencyIndex);

        // enable/disable dependencies
        if (enable) {
            setMod(dependencyMod, dependencyIndex, true, shouldEmit);
        }

        // if the dependency is 'effectively hidden', then track which mods
        // depend on it - so we can efficiently disable it when no more dependents
        // depend on it.
        auto& dependents = m_dependents[dependencyName];

        if (enable) {
            dependents.append(mod.name);
        } else {
            dependents.removeAll(mod.name);

            // if there are no longer any dependents, let's disable the mod
            if (dependencyMod.effectively_hidden && dependents.isEmpty()) {
                setMod(dependencyMod, dependencyIndex, false, shouldEmit);
            }
        }
    }

    // disable mods that depend on this one, if disabling
    if (!enable) {
        auto dependents = m_dependents[mod.name];
        for (const auto& dependencyName : dependents) {
            auto dependencyIndex = m_index[dependencyName];
            auto dependencyMod = m_mods.at(dependencyIndex);

            setMod(dependencyMod, dependencyIndex, false, shouldEmit);
        }
    }

    if (shouldEmit) {
        emit dataChanged(this->index(index), this->index(index), { SelectedRole });
    }
}

AtlOptionalModDialog::AtlOptionalModDialog(QWidget* parent, const ATLauncher::PackVersion& version, QList<ATLauncher::VersionMod> mods)
    : QDialog(parent), listModel(new AtlOptionalModListModel(this, version, std::move(mods)))
{
    setWindowTitle(tr("Optional mods"));
    setMinimumSize(520, 440);
    resize(740, 600);
    setupMd3Dialog(this, "AtlModsPrompt.qml", "atlMods", listModel);
}
