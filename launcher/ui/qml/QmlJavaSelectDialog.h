// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Blocking Material 3 dialog for selecting an installed Java runtime.
 */

#pragma once

#include <QDialog>
#include <QString>

#include "java/JavaInstall.h"

class JavaSelectController;

class QmlJavaSelectDialog : public QDialog {
    Q_OBJECT

   public:
    ~QmlJavaSelectDialog() override;

    static JavaInstallPtr select(QWidget* parent, const QString& title);

   private:
    explicit QmlJavaSelectDialog(QWidget* parent, const QString& title);
    void buildUi();

    QString m_title;
    JavaSelectController* m_controller = nullptr;
};
