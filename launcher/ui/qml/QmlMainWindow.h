// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QMainWindow shell that hosts the Material 3 QML user interface.
 */

#pragma once

#include <QList>
#include <QMainWindow>
#include <QUrl>

class LauncherBridge;
class QCloseEvent;
class QQuickWidget;

class QmlMainWindow : public QMainWindow {
    Q_OBJECT

   public:
    explicit QmlMainWindow(QWidget* parent = nullptr);
    ~QmlMainWindow() override;

    void updatesAllowedChanged(bool allowed);
    void processURLs(QList<QUrl> urls);
    void checkInstancePathForProblems();

   signals:
    void isClosing();

   protected:
    void closeEvent(QCloseEvent* event) override;

   private:
    void showQmlError();

    LauncherBridge* m_bridge = nullptr;
    QQuickWidget* m_quick = nullptr;
};
