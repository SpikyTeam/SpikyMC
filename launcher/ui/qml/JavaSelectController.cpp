// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QML-facing controller for choosing one of the detected Java installations.
 */

#include "JavaSelectController.h"

#include <utility>

#include "Application.h"
#include "java/JavaInstallList.h"

JavaSelectController::JavaSelectController(const QString& title, QObject* parent)
    : QObject(parent), m_title(title)
{}

JavaInstallPtr JavaSelectController::selectedInstall() const
{
    return m_detected.value(m_selectedIndex);
}

void JavaSelectController::start()
{
    if (m_started)
        return;
    m_started = true;
    load(true);
}

void JavaSelectController::refresh()
{
    if (m_detecting)
        return;
    load(true);
}

void JavaSelectController::select(int index)
{
    if (index < 0 || index >= m_installations.size() || index == m_selectedIndex)
        return;
    m_selectedIndex = index;
    emit changed();
}

void JavaSelectController::confirm()
{
    if (m_detecting || !confirmEnabled())
        return;
    emit acceptRequested();
}

void JavaSelectController::cancel()
{
    emit cancelRequested();
}

void JavaSelectController::load(bool forceReload)
{
    auto* javas = APPLICATION->javalist();
    if (!javas) {
        m_detecting = false;
        m_errorText = tr("Java installations could not be listed.");
        emit changed();
        return;
    }

    m_detecting = true;
    m_errorText.clear();
    m_statusText = tr("Detecting Java installations…");
    emit changed();

    Task::Ptr task = javas->getLoadTask(forceReload);
    if (!task) {
        m_detecting = false;
        m_statusText.clear();
        rebuild();
        return;
    }
    m_task = task;

    auto finish = [this] {
        m_detecting = false;
        m_statusText.clear();
        rebuild();
    };

    connect(task.get(), &Task::status, this, [this](const QString& status) {
        if (status.isEmpty() || m_statusText == status)
            return;
        m_statusText = status;
        emit changed();
    });
    connect(task.get(), &Task::finished, this, finish);
    connect(task.get(), &Task::failed, this, [this](const QString& reason) {
        m_errorText = tr("Failed to detect Java installations:\n%1").arg(reason);
    });
    if (task->isFinished())
        finish();
}

void JavaSelectController::rebuild(const QString& preferredPath)
{
    QString wantedPath = preferredPath;
    if (wantedPath.isEmpty() && m_selectedIndex >= 0 && m_selectedIndex < m_installations.size())
        wantedPath = m_installations.at(m_selectedIndex).toMap().value(QStringLiteral("path")).toString();

    QVariantList items;
    m_detected.clear();
    if (auto* javas = APPLICATION->javalist()) {
        const int count = javas->count();
        items.reserve(count);
        for (int i = 0; i < count; ++i) {
            const auto java = std::dynamic_pointer_cast<JavaInstall>(javas->at(i));
            if (!java)
                continue;
            m_detected.append(java);
            QString label = java->id.toString();
            if (!java->arch.isEmpty())
                label += QStringLiteral(" (%1)").arg(java->arch);
            items.append(QVariantMap{
                {QStringLiteral("index"), items.size()},
                {QStringLiteral("path"), java->path},
                {QStringLiteral("version"), java->id.toString()},
                {QStringLiteral("arch"), java->arch},
                {QStringLiteral("label"), label},
                {QStringLiteral("is64bit"), java->is_64bit},
            });
        }
    }

    int selected = -1;
    if (!wantedPath.isEmpty()) {
        for (int i = 0; i < items.size(); ++i) {
            if (items.at(i).toMap().value(QStringLiteral("path")).toString() == wantedPath) {
                selected = i;
                break;
            }
        }
    }
    if (selected < 0 && !items.isEmpty())
        selected = 0;

    m_installations = items;
    m_selectedIndex = selected;
    emit installationsChanged();
    emit changed();
}
