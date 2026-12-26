// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QMainWindow shell for the Material 3 instance window.
 */

#pragma once

#include <QMainWindow>

class InstanceSettingsController;
class InstanceVersionController;
class InstanceWindowController;
class MinecraftInstance;
class QCloseEvent;
class QQuickWidget;

class QmlInstanceWindow : public QMainWindow {
    Q_OBJECT

   public:
    explicit QmlInstanceWindow(MinecraftInstance* instance, QWidget* parent = nullptr);
    ~QmlInstanceWindow() override;

    QString instanceId() const;
    bool selectPage(const QString& pageId);
    bool saveAll() { return true; }

   signals:
    void isClosing();

   protected:
    void closeEvent(QCloseEvent* event) override;

   private:
    void showQmlError();
    void updateTitle();

    MinecraftInstance* m_instance = nullptr;
    InstanceWindowController* m_controller = nullptr;
    InstanceSettingsController* m_settings = nullptr;
    InstanceVersionController* m_version = nullptr;
    QQuickWidget* m_quick = nullptr;
};
