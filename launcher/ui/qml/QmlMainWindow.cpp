// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * QMainWindow shell that hosts the Material 3 QML user interface.
 */

#include "QmlMainWindow.h"

#include <QCloseEvent>
#include <QDebug>
#include <QDir>
#include <QMessageBox>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickWidget>
#include <QUrl>
#include <QtQml/qqml.h>

#include "AccountController.h"
#include "AccountListModel.h"
#include "Application.h"
#include "BuildConfig.h"
#include "FileSystem.h"
#include "GlobalSettingsController.h"
#include "LauncherBridge.h"
#include "QmlPromptDialog.h"
#include "QmlTypes.h"
#include "settings/SettingsObject.h"

QmlMainWindow::QmlMainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowIcon(APPLICATION->logo());
    setWindowTitle(APPLICATION->applicationDisplayName());
#ifndef QT_NO_ACCESSIBILITY
    setAccessibleName(BuildConfig.LAUNCHER_DISPLAYNAME);
#endif
    setMinimumSize(760, 520);
    resize(1180, 780);

    registerMd3Types();

    m_quick = new QQuickWidget(this);
    m_quick->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quick->setClearColor(Qt::transparent);
    configureMd3Engine(m_quick->engine());

    m_bridge = new LauncherBridge(this, this);
    m_quick->rootContext()->setContextProperty(QStringLiteral("launcher"), m_bridge);
    m_quick->rootContext()->setContextProperty(QStringLiteral("globalSettings"), m_bridge->globalSettings());
    m_quick->rootContext()->setContextProperty(QStringLiteral("accountController"), m_bridge->accountController());

    connect(m_bridge, &LauncherBridge::selectedInstanceIdChanged, this, [this] {
        const auto info = m_bridge->instanceInfo(m_bridge->selectedInstanceId());
        const QString name = info.value(QStringLiteral("name")).toString();
        if (name.isEmpty())
            setWindowTitle(APPLICATION->applicationDisplayName());
        else
            setWindowTitle(tr("%1 — %2").arg(name, APPLICATION->applicationDisplayName()));
    });

    connect(m_quick, &QQuickWidget::statusChanged, this, [this](QQuickWidget::Status status) {
        if (status == QQuickWidget::Error)
            showQmlError();
    });

    connect(APPLICATION, &Application::globalSettingsRequestedInQml, this, [this](const QString& page) {
        show();
        raise();
        activateWindow();
        m_bridge->showGlobalSettings(page);
    });

    m_quick->setSource(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    setCentralWidget(m_quick);
}

QmlMainWindow::~QmlMainWindow() = default;

void QmlMainWindow::showQmlError()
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

void QmlMainWindow::updatesAllowedChanged(bool allowed)
{
    Q_UNUSED(allowed);
    // The bridge subscribes to Application::updateAllowedChanged directly so
    // bindings update without a detour through the window.
}

void QmlMainWindow::processURLs(QList<QUrl> urls)
{
    for (const auto& url : urls) {
        if (url.isEmpty() || url.toString().trimmed().isEmpty())
            continue;
        m_bridge->importUrl(url.toString());
        break;  // one dropped file at a time, like the legacy window
    }
    raise();
    activateWindow();
}

void QmlMainWindow::checkInstancePathForProblems()
{
    const QString instanceFolder = APPLICATION->settings()->get("InstanceDir").toString();
    if (FS::checkProblemticPathJava(QDir(instanceFolder))) {
        QmlPromptDialog::information(
            this, tr("Your instance folder contains '!' and this is known to cause Java problems!"),
            tr("You have two options:\n"
               " - change the instance folder in Settings\n"
               " - move this installation of %1 to a different folder")
                .arg(BuildConfig.LAUNCHER_DISPLAYNAME));
    }

    const QString folderName = QDir(instanceFolder).absolutePath();
    const auto tempFolderText =
        tr("This is a problem:\n"
           " - The launcher will likely be deleted without warning by the operating system\n"
           " - close the launcher now and extract it to a real location, not a temporary folder");
    if (folderName.contains(QStringLiteral("Rar$"), Qt::CaseInsensitive)) {
        QmlPromptDialog::information(
            this, tr("Your instance folder contains 'Rar$' - that means you haven't extracted the launcher archive!"),
            tempFolderText);
    } else if (folderName.startsWith(QDir::tempPath()) || folderName.contains(QStringLiteral("/TempState/"))) {
        QmlPromptDialog::information(this, tr("Your instance folder is in a temporary folder: '%1'!").arg(QDir::tempPath()),
                                     tempFolderText);
    }
}

void QmlMainWindow::closeEvent(QCloseEvent* event)
{
    APPLICATION->settings()->set("MainWindowState", QString::fromUtf8(saveState().toBase64()));
    APPLICATION->settings()->set("MainWindowGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    event->accept();
    emit isClosing();
}
