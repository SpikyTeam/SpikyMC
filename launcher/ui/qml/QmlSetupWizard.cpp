// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QMainWindow shell that hosts the Material 3 first-run setup wizard.
 */

#include "QmlSetupWizard.h"

#include <QCloseEvent>
#include <QDebug>
#include <QMessageBox>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickWidget>
#include <QUrl>
#include <QtQml/qqml.h>

#include "AccountController.h"
#include "Application.h"
#include "GlobalSettingsController.h"
#include "QmlTypes.h"
#include "SetupWizardController.h"

QmlSetupWizard::QmlSetupWizard(const QStringList& pages, QWidget* parent) : QMainWindow(parent)
{
    setWindowIcon(APPLICATION->logo());
    setWindowTitle(tr("%1 Quick Setup").arg(APPLICATION->applicationDisplayName()));
    setMinimumSize(760, 600);
    resize(920, 720);

    registerMd3Types();

    auto* quick = new QQuickWidget(this);
    quick->setResizeMode(QQuickWidget::SizeRootObjectToView);
    quick->setClearColor(Qt::transparent);
    configureMd3Engine(quick->engine());

    auto* settings = new GlobalSettingsController(this, this);
    settings->loadSettings();
    settings->refreshOptions();

    auto* accounts = new AccountController(this, this);
    auto* wizard = new SetupWizardController(pages, settings, accounts, this);

    quick->rootContext()->setContextProperty(QStringLiteral("setupWizard"), wizard);
    quick->rootContext()->setContextProperty(QStringLiteral("globalSettings"), settings);
    quick->rootContext()->setContextProperty(QStringLiteral("accountController"), accounts);

    connect(wizard, &SetupWizardController::finished, this, [this](int status) {
        if (m_done)
            return;
        m_done = true;
        close();
        emit finished(status);
    });
    connect(quick, &QQuickWidget::statusChanged, this, [this, quick](QQuickWidget::Status status) {
        if (status != QQuickWidget::Error)
            return;
        QString message;
        for (const auto& error : quick->errors()) {
            qWarning().noquote() << "QML error:" << error.toString();
            message += error.toString() + QLatin1Char('\n');
        }
        if (!message.isEmpty())
            QMessageBox::critical(this, tr("Interface failed to load"), message);
    });

    quick->setSource(QUrl(QStringLiteral("qrc:/qml/SetupWizard.qml")));
    setCentralWidget(quick);
}

QmlSetupWizard::~QmlSetupWizard() = default;

void QmlSetupWizard::closeEvent(QCloseEvent* event)
{
    event->accept();
    if (!m_done) {
        m_done = true;
        emit finished(0);
    }
}
