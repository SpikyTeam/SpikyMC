// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Blocking Material 3 dialog for selecting an installed Java runtime.
 */

#include "QmlJavaSelectDialog.h"

#include "JavaSelectController.h"
#include "QmlTypes.h"

QmlJavaSelectDialog::QmlJavaSelectDialog(QWidget* parent, const QString& title)
    : QDialog(parent), m_title(title)
{
    setWindowTitle(title);
}

QmlJavaSelectDialog::~QmlJavaSelectDialog() = default;

void QmlJavaSelectDialog::buildUi()
{
    setMinimumSize(440, 440);
    resize(620, 560);
    m_controller = new JavaSelectController(m_title, this);

    connect(m_controller, &JavaSelectController::acceptRequested, this, &QDialog::accept);
    connect(m_controller, &JavaSelectController::cancelRequested, this, &QDialog::reject);

    setupMd3Dialog(this, QStringLiteral("JavaSelectPrompt.qml"), QStringLiteral("javaSelect"), m_controller);
    m_controller->start();
}

JavaInstallPtr QmlJavaSelectDialog::select(QWidget* parent, const QString& title)
{
    QmlJavaSelectDialog dialog(parent, title);
    dialog.buildUi();
    if (dialog.exec() != QDialog::Accepted)
        return {};
    return dialog.m_controller ? dialog.m_controller->selectedInstall() : JavaInstallPtr{};
}
