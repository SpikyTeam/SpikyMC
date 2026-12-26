// SPDX-License-Identifier: GPL-3.0-only
/*
 *  SpikyMC - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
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
 *      Copyright 2013-2021 MultiMC Contributors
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

#include <iostream>

#if defined(__GLIBC__)
#include <malloc.h>
#endif

#include <QQuickStyle>
#include <QTimer>

#include "Application.h"

#if defined Q_OS_WIN32
#include "console/WindowsConsole.h"
#endif

int main(int argc, char* argv[])
{
#if defined Q_OS_WIN32
    // used on Windows to attach the standard IO streams
    console::WindowsConsoleGuard _consoleGuard;
#endif

#if defined(Q_OS_LINUX) || defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    // The launcher is a lightweight, mostly static interface.  The Qt Quick
    // software renderer avoids loading the whole OpenGL driver stack (Mesa
    // LLVM/Gallium alone can add >100 MiB RSS), while still keeping every
    // Material 3 control and animation working.  Users can request the GPU
    // path explicitly with QT_QUICK_BACKEND/QSG_RHI_BACKEND.
    if (!qEnvironmentVariableIsSet("QT_QUICK_BACKEND") && !qEnvironmentVariableIsSet("QSG_RHI_BACKEND"))
        qputenv("QT_QUICK_BACKEND", "software");
#endif

#if defined(__GLIBC__)
    // Return freed startup memory to the OS more eagerly.  Qt allocates a lot
    // of temporary containers and caches while loading the QML engine; with
    // the default thresholds glibc keeps those pages in the process heap.
    mallopt(M_TRIM_THRESHOLD, 128 * 1024);
    mallopt(M_MMAP_THRESHOLD, 128 * 1024);
    mallopt(M_TOP_PAD, 128 * 1024);
#endif

    // Use the unstyled control set as a base for our Material 3 components.
    // This has to happen before any QML engine loads Qt Quick Controls.
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Q_INIT_RESOURCE(qml);
    Q_INIT_RESOURCE(i18n);

    // initialize Qt
    Application app(argc, argv);
    switch (app.status()) {
        case Application::StartingUp:
        case Application::Initialized: {
            Q_INIT_RESOURCE(multimc);
            Q_INIT_RESOURCE(documents);
            Q_INIT_RESOURCE(spikymc_icons);
            Q_INIT_RESOURCE(spikymc);
            Q_INIT_RESOURCE(shaders);
#if defined(__GLIBC__)
            QTimer::singleShot(1500, [] { malloc_trim(0); });
#endif
            return app.exec();
        }
        case Application::Failed:
            return 1;
        case Application::Succeeded:
            return 0;
        default:
            return -1;
    }
}
