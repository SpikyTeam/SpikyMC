// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QMainWindow shell that hosts the Material 3 first-run setup wizard.
 */

#pragma once

#include <QMainWindow>
#include <QStringList>

class QCloseEvent;

class QmlSetupWizard : public QMainWindow {
    Q_OBJECT

   public:
    explicit QmlSetupWizard(const QStringList& pages, QWidget* parent = nullptr);
    ~QmlSetupWizard() override;

   signals:
    void finished(int status);

   protected:
    void closeEvent(QCloseEvent* event) override;

   private:
    bool m_done = false;
};
