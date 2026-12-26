// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Blocking Material 3 sign-in dialog used while launching (reauthentication).
 */

#include "QmlSignInDialog.h"

#include <QDebug>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickWidget>
#include <QUrl>
#include <QVBoxLayout>

#include "AccountController.h"
#include "QmlPromptDialog.h"
#include "QmlTypes.h"

QmlSignInDialog::QmlSignInDialog(QWidget* parent) : QDialog(parent)
{
    setWindowModality(Qt::WindowModal);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setWindowTitle(tr("Sign in"));
}

QmlSignInDialog::~QmlSignInDialog() = default;

void QmlSignInDialog::buildUi()
{
    registerMd3Types();

    resize(600, 660);

    m_quick = new QQuickWidget(this);
    m_quick->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quick->setClearColor(Qt::transparent);
    configureMd3Engine(m_quick->engine());

    m_controller = new AccountController(this, this);
    m_quick->rootContext()->setContextProperty(QStringLiteral("accountController"), m_controller);

    connect(m_quick, &QQuickWidget::statusChanged, this, [this](QQuickWidget::Status status) {
        if (status != QQuickWidget::Error)
            return;
        for (const auto& error : m_quick->errors())
            qWarning().noquote() << "QML error:" << error.toString();
    });

    connect(m_controller, &AccountController::toastRequested, this, [this] {
        if (m_started)
            m_succeeded = true;
    });
    connect(m_controller, &AccountController::signInChanged, this, &QmlSignInDialog::onSignInChanged);
    connect(m_controller, &AccountController::errorOccurred, this, [this](const QString& title, const QString& message) {
        m_errorTitle = title;
        m_errorMessage = message;
        if (!m_finished) {
            m_finished = true;
            reject();
        }
    });

    m_quick->setSource(QUrl(QStringLiteral("qrc:/qml/SignInPrompt.qml")));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_quick);
}

void QmlSignInDialog::start(const QString& provider)
{
    m_started = true;
    m_succeeded = false;
    m_controller->signIn(provider);
}

void QmlSignInDialog::onSignInChanged()
{
    if (!m_started || m_finished || !m_controller)
        return;
    if (m_controller->signingIn())
        return;
    if (m_succeeded) {
        m_finished = true;
        accept();
    } else if (m_controller->signInFormActive() || !m_controller->signInError().isEmpty()) {
        // Keep the dialog open for inline credential errors or a retryable OAuth error.
        return;
    } else {
        m_finished = true;
        reject();
    }
}

bool QmlSignInDialog::signIn(QWidget* parent, const QString& provider)
{
    QmlSignInDialog dialog(parent);
    dialog.buildUi();
    QMetaObject::invokeMethod(
        &dialog, [&dialog, provider] { dialog.start(provider); }, Qt::QueuedConnection);

    const int result = dialog.exec();
    dialog.m_finished = true;
    if (dialog.m_controller &&
        (dialog.m_controller->signingIn() || dialog.m_controller->signInFormActive()))
        dialog.m_controller->cancelSignIn();

    if (!dialog.m_errorMessage.isEmpty()) {
        QmlPromptDialog::information(parent, dialog.m_errorTitle, dialog.m_errorMessage);
        return false;
    }
    return result == QDialog::Accepted;
}
