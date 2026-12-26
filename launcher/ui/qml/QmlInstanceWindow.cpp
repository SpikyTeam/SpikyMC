// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 */

#include "QmlInstanceWindow.h"

#include <QCloseEvent>
#include <QDebug>
#include <QMessageBox>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickWidget>
#include <QUrl>
#include <QtQml/qqml.h>

#include "Application.h"
#include "InstanceSettingsController.h"
#include "InstanceVersionController.h"
#include "InstanceWindowController.h"
#include "QmlTypes.h"
#include "icons/IconList.h"
#include "minecraft/MinecraftInstance.h"
#include "settings/SettingsObject.h"

QmlInstanceWindow::QmlInstanceWindow(MinecraftInstance* instance, QWidget* parent) : QMainWindow(parent), m_instance(instance)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowIcon(APPLICATION->icons()->getIcon(instance->iconKey()));
    updateTitle();
#ifndef QT_NO_ACCESSIBILITY
    setAccessibleName(tr("Instance window: %1").arg(instance->name()));
#endif
    setMinimumSize(760, 520);
    resize(1100, 760);

    registerMd3Types();

    m_quick = new QQuickWidget(this);
    m_quick->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quick->setClearColor(Qt::transparent);
    configureMd3Engine(m_quick->engine());

    m_controller = new InstanceWindowController(instance, this, this);
    m_quick->rootContext()->setContextProperty(QStringLiteral("instanceWindow"), m_controller);

    m_settings = new InstanceSettingsController(instance, this, this);
    m_quick->rootContext()->setContextProperty(QStringLiteral("instanceSettings"), m_settings);

    m_version = new InstanceVersionController(instance, this, this);
    m_quick->rootContext()->setContextProperty(QStringLiteral("instanceVersion"), m_version);

    connect(m_controller, &InstanceWindowController::closeRequested, this, &QWidget::close);
    connect(m_controller, &InstanceWindowController::infoChanged, this, &QmlInstanceWindow::updateTitle);
    connect(m_settings, &InstanceSettingsController::toastRequested, m_controller, &InstanceWindowController::toastRequested);
    connect(m_settings, &InstanceSettingsController::errorOccurred, m_controller, &InstanceWindowController::errorOccurred);
    connect(m_version, &InstanceVersionController::toastRequested, m_controller, &InstanceWindowController::toastRequested);
    connect(m_version, &InstanceVersionController::errorOccurred, m_controller, &InstanceWindowController::errorOccurred);
    connect(m_version, &InstanceVersionController::packChanged, m_settings, &InstanceSettingsController::refreshPackInfo);
    connect(m_version, &InstanceVersionController::packChanged, m_controller, &InstanceWindowController::refreshInfo);
    connect(m_quick, &QQuickWidget::statusChanged, this, [this](QQuickWidget::Status status) {
        if (status == QQuickWidget::Error)
            showQmlError();
    });

    m_quick->setSource(QUrl(QStringLiteral("qrc:/qml/InstanceWindow.qml")));
    setCentralWidget(m_quick);

    APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("InstanceWindowGeometry"), QString());
    const auto geometry = APPLICATION->settings()->get("InstanceWindowGeometry").toString().toUtf8();
    if (!geometry.isEmpty())
        restoreGeometry(QByteArray::fromBase64(geometry));

    show();
}

QmlInstanceWindow::~QmlInstanceWindow() = default;

QString QmlInstanceWindow::instanceId() const
{
    return m_instance ? m_instance->id() : QString();
}

bool QmlInstanceWindow::selectPage(const QString& pageId)
{
    m_controller->requestPage(pageId);
    return true;
}

void QmlInstanceWindow::showQmlError()
{
    const auto errors = m_quick->errors();
    QString message;
    for (const auto& error : errors) {
        qWarning().noquote() << "QML error:" << error.toString();
        message += error.toString() + QLatin1Char('\n');
    }
    if (!message.isEmpty())
        QMessageBox::critical(this, tr("Interface failed to load"), message);
}

void QmlInstanceWindow::updateTitle()
{
    if (!m_instance)
        return;
    setWindowTitle(tr("%1 — %2").arg(m_instance->name(), APPLICATION->applicationDisplayName()));
}

void QmlInstanceWindow::closeEvent(QCloseEvent* event)
{
    APPLICATION->settings()->set("InstanceWindowGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    event->accept();
    emit isClosing();
}
