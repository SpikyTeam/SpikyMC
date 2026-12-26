// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 */

#include "QmlTypes.h"

#include <QGuiApplication>
#include <QDialog>
#include <QQmlContext>
#include <QQuickWidget>
#include <QVBoxLayout>
#include <QList>
#include <QPointer>
#include <QQmlEngine>
#include <QtQml/qqml.h>

#include "AccountController.h"
#include "AccountListModel.h"
#include "GlobalSettingsController.h"
#include "SkinController.h"
#include "SkinListModel.h"
#include "SkinPreview3D.h"
#include "Application.h"
#include "IconListModel.h"
#include "ImageProviders.h"
#include "InstanceComponentModel.h"
#include "InstanceExportController.h"
#include "ModPlatformResultModel.h"
#include "SetupWizardController.h"
#include "ModpackBrowserController.h"
#include "ResourceBrowserController.h"
#include "InstanceFilterModel.h"
#include "InstanceLogModel.h"
#include "InstanceSettingsController.h"
#include "InstanceVersionController.h"
#include "InstanceWindowController.h"
#include "JavaInstallController.h"
#include "JavaSelectController.h"
#include "Md3Theme.h"
#include "NewInstanceController.h"
#include "ResourceListModel.h"
#include "ScreenshotListModel.h"
#include "ServerListModel.h"
#include "VersionListFilterModel.h"
#include "WorldListModel.h"
#include "settings/Setting.h"
#include "settings/SettingsObject.h"

namespace {
QList<QPointer<Md3Theme>>& themeRegistry()
{
    static QList<QPointer<Md3Theme>> themes;
    return themes;
}

QList<QPointer<QQmlEngine>>& engineRegistry()
{
    static QList<QPointer<QQmlEngine>> engines;
    return engines;
}

// Each QML engine gets its own Md3 singleton: QML does not allow one object to
// be shared between engines, and the launcher hosts one engine per window
// (main window plus any number of instance windows).
QObject* createMd3Theme(QQmlEngine* engine, QJSEngine*)
{
    auto* theme = new Md3Theme();
    applyMd3ThemeFromSettings(theme);
    themeRegistry().append(theme);
    QObject::connect(theme, &QObject::destroyed, qApp, [theme] {
        themeRegistry().removeAll(theme);
    });
    Q_UNUSED(engine);
    return theme;
}
}  // namespace

void registerMd3Types()
{
    static bool registered = false;
    if (registered)
        return;
    registered = true;

    qmlRegisterSingletonType<Md3Theme>("SpikyMC", 1, 0, "Md3", createMd3Theme);

    qmlRegisterUncreatableType<InstanceFilterModel>("SpikyMC", 1, 0, "InstanceModel",
                                                    QStringLiteral("Provided by the launcher bridge"));
    qmlRegisterUncreatableType<AccountListModel>("SpikyMC", 1, 0, "AccountModel",
                                                 QStringLiteral("Provided by the launcher bridge"));
    qmlRegisterUncreatableType<AccountController>("SpikyMC", 1, 0, "AccountController",
                                                  QStringLiteral("Provided by the launcher bridge"));
    qmlRegisterUncreatableType<SkinController>("SpikyMC", 1, 0, "SkinController",
                                               QStringLiteral("Provided by the account controller"));
    qmlRegisterUncreatableType<SkinListModel>("SpikyMC", 1, 0, "SkinListModel",
                                              QStringLiteral("Provided by the skin controller"));
    qmlRegisterType<SkinPreview3D>("SpikyMC", 1, 0, "SkinPreview3D");
    qmlRegisterUncreatableType<VersionListFilterModel>("SpikyMC", 1, 0, "VersionListFilterModel",
                                                       QStringLiteral("Provided by the new instance controller"));
    qmlRegisterUncreatableType<IconListModel>("SpikyMC", 1, 0, "IconListModel",
                                              QStringLiteral("Provided by the new instance controller"));
    qmlRegisterUncreatableType<NewInstanceController>("SpikyMC", 1, 0, "NewInstanceController",
                                                      QStringLiteral("Provided by the launcher bridge"));
    qmlRegisterUncreatableType<GlobalSettingsController>("SpikyMC", 1, 0, "GlobalSettingsController",
                                                         QStringLiteral("Provided by the launcher bridge"));

    qmlRegisterUncreatableType<InstanceWindowController>("SpikyMC", 1, 0, "InstanceWindowController",
                                                         QStringLiteral("Provided by the instance window"));
    qmlRegisterUncreatableType<InstanceSettingsController>("SpikyMC", 1, 0, "InstanceSettingsController",
                                                           QStringLiteral("Provided by the instance window"));
    qmlRegisterUncreatableType<InstanceComponentModel>("SpikyMC", 1, 0, "InstanceComponentModel",
                                                       QStringLiteral("Provided by the instance version controller"));
    qmlRegisterUncreatableType<InstanceVersionController>("SpikyMC", 1, 0, "InstanceVersionController",
                                                          QStringLiteral("Provided by the instance window"));
    qmlRegisterUncreatableType<ResourceListModel>("SpikyMC", 1, 0, "ResourceListModel",
                                                  QStringLiteral("Provided by the instance window"));
    qmlRegisterUncreatableType<WorldListModel>("SpikyMC", 1, 0, "WorldListModel",
                                               QStringLiteral("Provided by the instance window"));
    qmlRegisterUncreatableType<ServerListModel>("SpikyMC", 1, 0, "ServerListModel",
                                                QStringLiteral("Provided by the instance window"));
    qmlRegisterUncreatableType<ScreenshotListModel>("SpikyMC", 1, 0, "ScreenshotListModel",
                                                    QStringLiteral("Provided by the instance window"));
    qmlRegisterUncreatableType<InstanceLogModel>("SpikyMC", 1, 0, "InstanceLogModel",
                                                 QStringLiteral("Provided by the instance window"));
    qmlRegisterUncreatableType<ModPlatformResultModel>("SpikyMC", 1, 0, "ModPlatformResultModel",
                                                       QStringLiteral("Provided by a mod platform controller"));
    qmlRegisterUncreatableType<ResourceBrowserController>("SpikyMC", 1, 0, "ResourceBrowserController",
                                                          QStringLiteral("Provided by the instance window"));
    qmlRegisterUncreatableType<ModpackBrowserController>("SpikyMC", 1, 0, "ModpackBrowserController",
                                                         QStringLiteral("Provided by the new instance controller"));
    qmlRegisterUncreatableType<InstanceExportModel>("SpikyMC", 1, 0, "InstanceExportModel",
                                                    QStringLiteral("Provided by the export controller"));
    qmlRegisterUncreatableType<InstanceExportController>("SpikyMC", 1, 0, "InstanceExportController",
                                                         QStringLiteral("Provided by the launcher bridge"));
    qmlRegisterUncreatableType<SetupWizardController>("SpikyMC", 1, 0, "SetupWizardController",
                                                      QStringLiteral("Provided by the setup wizard"));
    qmlRegisterUncreatableType<JavaSelectController>("SpikyMC", 1, 0, "JavaSelectController",
                                                     QStringLiteral("Provided by the Java selection dialog"));
    qmlRegisterUncreatableType<JavaInstallController>("SpikyMC", 1, 0, "JavaInstallController",
                                                      QStringLiteral("Provided by the Java install dialog"));
}

void configureMd3Engine(QQmlEngine* engine)
{
    if (!engine)
        return;
    auto& engines = engineRegistry();
    if (!engines.contains(engine)) {
        engines.append(engine);
        QObject::connect(engine, &QObject::destroyed, qApp, [engine] {
            auto& registered = engineRegistry();
            registered.removeIf([engine](const QPointer<QQmlEngine>& item) { return item.isNull() || item.data() == engine; });
        });
    }
    engine->addImageProvider(QStringLiteral("spikyicon"), new InstanceIconProvider());
    engine->addImageProvider(QStringLiteral("spikyface"), new AccountFaceProvider());
    engine->addImageProvider(QStringLiteral("spikysvg"), new SvgIconProvider());
    engine->addImageProvider(QStringLiteral("spikyqr"), new QrCodeProvider());
    engine->addImageProvider(QStringLiteral("spikyskin"), new SkinImageProvider());
}

void retranslateQmlEngines()
{
    for (const auto& engine : engineRegistry()) {
        if (engine)
            engine->retranslate();
    }
}

void setupMd3Dialog(QDialog* dialog, const QString& file, const QString& contextName, QObject* controller)
{
    registerMd3Types();
    dialog->setWindowModality(Qt::WindowModal);
    dialog->setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    auto* view = new QQuickWidget(dialog);
    if (controller->parent() == dialog)
        controller->setParent(view);
    view->setResizeMode(QQuickWidget::SizeRootObjectToView);
    configureMd3Engine(view->engine());
    view->rootContext()->setContextProperty(contextName, controller);
    auto* layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(view);
    view->setSource(QUrl(QStringLiteral("qrc:/qml/") + file));
    if (view->status() == QQuickWidget::Error) {
        qWarning() << view->errors();
        QMetaObject::invokeMethod(dialog, &QDialog::reject, Qt::QueuedConnection);
    }
}

void applyMd3ThemeFromSettings(Md3Theme* theme)
{
    if (!theme)
        return;

    // Data migration and startup failures can precede settings initialization.
    auto value = [](const QString& key, const QVariant& fallback) {
        auto* settings = APPLICATION->settings();
        return settings ? settings->getOrRegisterSetting(key, fallback)->get() : fallback;
    };
    theme->configure(value("ThemeMode", "system").toString(), value("ThemeAccent", "#52a535").toString(),
                     value("ThemeRounding", 100).toInt(), value("ThemeNeutral", false).toBool(), value("ThemeFont", QString()).toString());
}

void applyMd3ThemeFromSettings()
{
    for (const auto& theme : themeRegistry()) {
        if (theme)
            applyMd3ThemeFromSettings(theme);
    }
}
