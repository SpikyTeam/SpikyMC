// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Blocking Material 3 dialog for installing managed Java runtimes.
 */

#pragma once

#include <QDialog>
#include <QString>

class JavaInstallController;
class MinecraftInstance;
class QCloseEvent;

class QmlJavaInstallDialog : public QDialog {
    Q_OBJECT

   public:
    ~QmlJavaInstallDialog() override;

    static bool install(QWidget* parent, MinecraftInstance* instance = nullptr, const QString& uid = QString());

   protected:
    void reject() override;
    void closeEvent(QCloseEvent* event) override;

   private:
    explicit QmlJavaInstallDialog(QWidget* parent, MinecraftInstance* instance, const QString& uid);
    void buildUi();

    MinecraftInstance* m_instance = nullptr;
    QString m_uid;
    JavaInstallController* m_controller = nullptr;
};
