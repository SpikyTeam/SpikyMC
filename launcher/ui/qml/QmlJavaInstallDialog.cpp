// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Blocking Material 3 dialog for installing managed Java runtimes.
 */

#include "QmlJavaInstallDialog.h"

#include <QCloseEvent>

#include "JavaInstallController.h"
#include "QmlTypes.h"

QmlJavaInstallDialog::QmlJavaInstallDialog(QWidget* parent, MinecraftInstance* instance, const QString& uid)
    : QDialog(parent), m_instance(instance), m_uid(uid)
{
    setWindowTitle(tr("Install Java"));
}

QmlJavaInstallDialog::~QmlJavaInstallDialog() = default;

void QmlJavaInstallDialog::buildUi()
{
    setMinimumSize(620, 520);
    resize(920, 660);
    m_controller = new JavaInstallController(m_instance, this, m_uid);

    connect(m_controller, &JavaInstallController::acceptRequested, this, &QDialog::accept);
    connect(m_controller, &JavaInstallController::cancelRequested, this, &QDialog::reject);

    setupMd3Dialog(this, QStringLiteral("JavaInstallPrompt.qml"), QStringLiteral("javaInstall"), m_controller);
    m_controller->start();
}

void QmlJavaInstallDialog::reject()
{
    if (m_controller && m_controller->busy()) {
        m_controller->abortDownload();
        return;
    }
    QDialog::reject();
}

void QmlJavaInstallDialog::closeEvent(QCloseEvent* event)
{
    if (m_controller && m_controller->busy()) {
        m_controller->abortDownload();
        event->ignore();
        return;
    }
    QDialog::closeEvent(event);
}

bool QmlJavaInstallDialog::install(QWidget* parent, MinecraftInstance* instance, const QString& uid)
{
    QmlJavaInstallDialog dialog(parent, instance, uid);
    dialog.buildUi();
    return dialog.exec() == QDialog::Accepted && dialog.m_controller && dialog.m_controller->succeeded();
}
