// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Material Design 3 design tokens exposed to QML.
 */

#include "Md3Theme.h"
#include "QmlTypes.h"

#include <cmath>
#include <QEvent>
#include <QGuiApplication>
#include <QFont>
#include <QFontInfo>
#include <QPalette>
#include <QStyleHints>
#if defined(Q_OS_LINUX) && defined(WITH_QTDBUS)
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusSignature>
#include <QDBusVariant>
#endif

namespace {
QColor c(const char* value)
{
    return QColor(QString::fromLatin1(value));
}

QColor paletteSystemAccent()
{
    const QColor accent = QGuiApplication::palette().color(QPalette::Active, QPalette::Accent);
    return accent.isValid() && accent.alpha() ? accent : QColor();
}
#if defined(Q_OS_LINUX) && defined(WITH_QTDBUS)
QColor parsePortalColor(QVariant value)
{
    const auto variantType = QMetaType::fromType<QDBusVariant>();
    const auto argumentType = QMetaType::fromType<QDBusArgument>();
    while (value.metaType() == variantType)
        value = value.value<QDBusVariant>().variant();

    if (value.metaType() == argumentType) {
        const QDBusArgument arg = qvariant_cast<QDBusArgument>(value);
        if (arg.currentType() != QDBusArgument::StructureType || arg.currentSignature() != QStringLiteral("(ddd)"))
            return {};
        arg.beginStructure();
        double red = 0, green = 0, blue = 0;
        arg >> red >> green >> blue;
        arg.endStructure();
        return QColor::fromRgbF(qBound(0.0, red, 1.0), qBound(0.0, green, 1.0), qBound(0.0, blue, 1.0));
    }
    return {};
}
#endif

double luminance(const QColor& color)
{
    const auto linear = [](double x) { return x <= 0.04045 ? x / 12.92 : std::pow((x + 0.055) / 1.055, 2.4); };
    return 0.2126 * linear(color.redF()) + 0.7152 * linear(color.greenF()) + 0.0722 * linear(color.blueF());
}

// Keep the contrast of each original Material role, including for very bright accents.
QColor recolor(const QColor& role, double hue, double saturation)
{
    const double target = luminance(role);
    double low = 0, high = 1;
    for (int i = 0; i < 12; ++i) {
        const double mid = (low + high) / 2;
        if (luminance(QColor::fromHslF(hue, saturation, mid)) < target)
            low = mid;
        else
            high = mid;
    }
    return QColor::fromHslF(hue, saturation, (low + high) / 2);
}
}  // namespace

Md3Theme::Md3Theme(QObject* parent) : QObject(parent)
{
    // Light scheme, generated from the SpikyMC brand green with Material 3
    // tonal palette rules.  Surfaces carry a barely perceptible green tint.
    m_lightScheme.primary = c("#3E6837");
    m_lightScheme.onPrimary = c("#FFFFFF");
    m_lightScheme.primaryContainer = c("#BFEFB1");
    m_lightScheme.onPrimaryContainer = c("#002204");
    m_lightScheme.secondary = c("#52634F");
    m_lightScheme.onSecondary = c("#FFFFFF");
    m_lightScheme.secondaryContainer = c("#D5E8CF");
    m_lightScheme.onSecondaryContainer = c("#101F0F");
    m_lightScheme.tertiary = c("#38656A");
    m_lightScheme.onTertiary = c("#FFFFFF");
    m_lightScheme.tertiaryContainer = c("#BCEBF0");
    m_lightScheme.onTertiaryContainer = c("#002022");
    m_lightScheme.error = c("#BA1A1A");
    m_lightScheme.onError = c("#FFFFFF");
    m_lightScheme.errorContainer = c("#FFDAD6");
    m_lightScheme.onErrorContainer = c("#410002");
    m_lightScheme.surface = c("#F7FBF1");
    m_lightScheme.onSurface = c("#181D17");
    m_lightScheme.onSurfaceVariant = c("#424940");
    m_lightScheme.surfaceVariant = c("#DEE5D8");
    m_lightScheme.surfaceDim = c("#D7DBD2");
    m_lightScheme.surfaceBright = c("#F7FBF1");
    m_lightScheme.surfaceContainerLowest = c("#FFFFFF");
    m_lightScheme.surfaceContainerLow = c("#F1F5EC");
    m_lightScheme.surfaceContainer = c("#EBEFE6");
    m_lightScheme.surfaceContainerHigh = c("#E5E9E0");
    m_lightScheme.surfaceContainerHighest = c("#DFE4DA");
    m_lightScheme.outline = c("#72796F");
    m_lightScheme.outlineVariant = c("#C2C9BD");
    m_lightScheme.inverseSurface = c("#2D322C");
    m_lightScheme.inverseOnSurface = c("#EEF2E9");
    m_lightScheme.inversePrimary = c("#A3D397");
    m_lightScheme.scrim = c("#000000");
    m_lightScheme.shadow = c("#000000");
    m_lightScheme.success = c("#2F6B3E");
    m_lightScheme.onSuccess = c("#FFFFFF");

    // Dark scheme, same hue family.  Surfaces use tonal values 6-24.
    m_darkScheme.primary = c("#A3D397");
    m_darkScheme.onPrimary = c("#0B3909");
    m_darkScheme.primaryContainer = c("#26531F");
    m_darkScheme.onPrimaryContainer = c("#BFEFB1");
    m_darkScheme.secondary = c("#B9CCB3");
    m_darkScheme.onSecondary = c("#243422");
    m_darkScheme.secondaryContainer = c("#3B4B38");
    m_darkScheme.onSecondaryContainer = c("#D5E8CF");
    m_darkScheme.tertiary = c("#A0CFD4");
    m_darkScheme.onTertiary = c("#00363B");
    m_darkScheme.tertiaryContainer = c("#1F4D51");
    m_darkScheme.onTertiaryContainer = c("#BCEBF0");
    m_darkScheme.error = c("#FFB4AB");
    m_darkScheme.onError = c("#690005");
    m_darkScheme.errorContainer = c("#93000A");
    m_darkScheme.onErrorContainer = c("#FFDAD6");
    m_darkScheme.surface = c("#10140F");
    m_darkScheme.onSurface = c("#DFE4DA");
    m_darkScheme.onSurfaceVariant = c("#C2C9BD");
    m_darkScheme.surfaceVariant = c("#424940");
    m_darkScheme.surfaceDim = c("#10140F");
    m_darkScheme.surfaceBright = c("#363A34");
    m_darkScheme.surfaceContainerLowest = c("#0B0F0A");
    m_darkScheme.surfaceContainerLow = c("#181D17");
    m_darkScheme.surfaceContainer = c("#1C211B");
    m_darkScheme.surfaceContainerHigh = c("#262B25");
    m_darkScheme.surfaceContainerHighest = c("#31362F");
    m_darkScheme.outline = c("#8C9388");
    m_darkScheme.outlineVariant = c("#424940");
    m_darkScheme.inverseSurface = c("#DFE4DA");
    m_darkScheme.inverseOnSurface = c("#2D322C");
    m_darkScheme.inversePrimary = c("#3E6837");
    m_darkScheme.scrim = c("#000000");
    m_darkScheme.shadow = c("#000000");
    m_darkScheme.success = c("#8FD89C");
    m_darkScheme.onSuccess = c("#00390F");
    m_current = m_lightScheme;
    m_systemAccent = paletteSystemAccent();
    qGuiApp->installEventFilter(this);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &Md3Theme::refresh);
#if defined(Q_OS_LINUX) && defined(WITH_QTDBUS)
    initSystemAccent();
#endif
}

QColor Md3Theme::systemAccent() const
{
    if (m_systemAccent.isValid() && m_systemAccent.alpha())
        return m_systemAccent;
    const QColor accent = paletteSystemAccent();
    return accent.isValid() ? accent : c("#52A535");
}

void Md3Theme::setSystemAccent(const QColor& color)
{
    if (!color.isValid() || !color.alpha() || color == m_systemAccent)
        return;
    m_systemAccent = color;
    if (m_accent == QStringLiteral("system"))
        refresh();
    else
        emit changed();
}

#if defined(Q_OS_LINUX) && defined(WITH_QTDBUS)
void Md3Theme::initSystemAccent()
{
    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.interface())
        return;

    bus.connect(QStringLiteral("org.freedesktop.portal.Desktop"), QStringLiteral("/org/freedesktop/portal/desktop"),
                QStringLiteral("org.freedesktop.portal.Settings"), QStringLiteral("SettingChanged"), this,
                SLOT(portalSettingChanged(QString,QString,QDBusVariant)));
    queryPortalAccent(QStringLiteral("ReadOne"), true);
}

void Md3Theme::queryPortalAccent(const QString& method, bool fallbackToRead)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.portal.Desktop"), QStringLiteral("/org/freedesktop/portal/desktop"),
        QStringLiteral("org.freedesktop.portal.Settings"), method);
    message << QStringLiteral("org.freedesktop.appearance") << QStringLiteral("accent-color");

    auto* watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, fallbackToRead](QDBusPendingCallWatcher* call) {
        const QDBusPendingReply<QDBusVariant> reply = *call;
        call->deleteLater();
        if (reply.isError()) {
            if (fallbackToRead)
                queryPortalAccent(QStringLiteral("Read"), false);
            return;
        }
        const QColor accent = parsePortalColor(reply.value().variant());
        if (accent.isValid()) {
            m_portalAccent = true;
            setSystemAccent(accent);
        }
    });
}

void Md3Theme::portalSettingChanged(const QString& nameSpace, const QString& key, const QDBusVariant& value)
{
    if (nameSpace != QLatin1String("org.freedesktop.appearance") || key != QLatin1String("accent-color"))
        return;
    const QColor accent = parsePortalColor(value.variant());
    if (accent.isValid()) {
        m_portalAccent = true;
        setSystemAccent(accent);
    }
}
#endif

bool Md3Theme::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == qGuiApp
        && (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::ThemeChange)) {
        if (!m_portalAccent) {
            const QColor paletteAccent = paletteSystemAccent();
            if (paletteAccent.isValid() && paletteAccent != m_systemAccent)
                m_systemAccent = paletteAccent;
        }
        refresh();
    }
    return false;
}

void Md3Theme::restore()
{
    applyMd3ThemeFromSettings(this);
}

void Md3Theme::configure(const QString& mode, const QString& accent, int rounding, bool neutral, const QString& font)
{
    m_mode = mode;
    m_accent = accent;
    m_rounding = qBound(0, rounding, 150) / 100.0;
    m_neutral = neutral;
    m_customFont = font;
    refresh();
}

void Md3Theme::refresh()
{
    const auto system = QGuiApplication::styleHints()->colorScheme();
    const bool systemDark = system == Qt::ColorScheme::Dark ||
                            (system == Qt::ColorScheme::Unknown && QGuiApplication::palette().window().color().lightness() < 128);
    m_dark = m_mode == "dark" || (m_mode != "light" && systemDark);
    auto& p = m_current;
    p = m_dark ? m_darkScheme : m_lightScheme;
    const QColor accent = m_accent == "system" ? systemAccent() : QColor(m_accent);
    const bool custom = accent.isValid() && accent != c("#52A535");
    const double hue = custom ? qMax(0.f, accent.hslHueF()) : 0;
    const double saturation = custom ? accent.hslSaturationF() : 0;
    if (custom) {
        for (auto* role : { &p.primary, &p.onPrimary, &p.primaryContainer, &p.onPrimaryContainer, &p.inversePrimary })
            *role = recolor(*role, hue, saturation * 0.85);
        for (auto* role : { &p.secondary, &p.onSecondary, &p.secondaryContainer, &p.onSecondaryContainer })
            *role = recolor(*role, hue, saturation * 0.36);
        for (auto* role : { &p.tertiary, &p.onTertiary, &p.tertiaryContainer, &p.onTertiaryContainer })
            *role = recolor(*role, std::fmod(hue + 0.2, 1.0), saturation * 0.56);
    }
    if (custom || m_neutral) {
        for (auto* role : { &p.surface, &p.onSurface, &p.onSurfaceVariant, &p.surfaceVariant, &p.surfaceDim, &p.surfaceBright,
                            &p.surfaceContainerLowest, &p.surfaceContainerLow, &p.surfaceContainer, &p.surfaceContainerHigh,
                            &p.surfaceContainerHighest, &p.outline, &p.outlineVariant, &p.inverseSurface, &p.inverseOnSurface })
            *role = recolor(*role, hue, m_neutral ? 0 : saturation * 0.16);
    }
    emit changed();
}

QString Md3Theme::fontFamily() const
{
    if (!m_customFont.isEmpty())
        return m_customFont;
    if (m_fontFamily.isEmpty()) {
        // Respect the font chosen by Application ("Google Sans" when bundled),
        // otherwise fall back to a sensible cross-platform stack.
        const QString appFont = QGuiApplication::font().family();
        if (QFontInfo(QFont(appFont)).exactMatch())
            m_fontFamily = appFont;
        else
            m_fontFamily = QStringLiteral("Google Sans");
    }
    return m_fontFamily;
}

#define MD3_COLOR_GETTER(name)      \
    QColor Md3Theme::name() const   \
    {                               \
        return scheme().name;       \
    }

MD3_COLOR_GETTER(primary)
MD3_COLOR_GETTER(onPrimary)
MD3_COLOR_GETTER(primaryContainer)
MD3_COLOR_GETTER(onPrimaryContainer)
MD3_COLOR_GETTER(secondary)
MD3_COLOR_GETTER(onSecondary)
MD3_COLOR_GETTER(secondaryContainer)
MD3_COLOR_GETTER(onSecondaryContainer)
MD3_COLOR_GETTER(tertiary)
MD3_COLOR_GETTER(onTertiary)
MD3_COLOR_GETTER(tertiaryContainer)
MD3_COLOR_GETTER(onTertiaryContainer)
MD3_COLOR_GETTER(error)
MD3_COLOR_GETTER(onError)
MD3_COLOR_GETTER(errorContainer)
MD3_COLOR_GETTER(onErrorContainer)
MD3_COLOR_GETTER(surface)
MD3_COLOR_GETTER(onSurface)
MD3_COLOR_GETTER(onSurfaceVariant)
MD3_COLOR_GETTER(surfaceVariant)
MD3_COLOR_GETTER(surfaceDim)
MD3_COLOR_GETTER(surfaceBright)
MD3_COLOR_GETTER(surfaceContainerLowest)
MD3_COLOR_GETTER(surfaceContainerLow)
MD3_COLOR_GETTER(surfaceContainer)
MD3_COLOR_GETTER(surfaceContainerHigh)
MD3_COLOR_GETTER(surfaceContainerHighest)
MD3_COLOR_GETTER(outline)
MD3_COLOR_GETTER(outlineVariant)
MD3_COLOR_GETTER(inverseSurface)
MD3_COLOR_GETTER(inverseOnSurface)
MD3_COLOR_GETTER(inversePrimary)
MD3_COLOR_GETTER(scrim)
MD3_COLOR_GETTER(shadow)
MD3_COLOR_GETTER(success)
MD3_COLOR_GETTER(onSuccess)

#undef MD3_COLOR_GETTER
