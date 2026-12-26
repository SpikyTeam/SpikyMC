// SPDX-License-Identifier: GPL-3.0-only
/*
 * SpikyMC - Minecraft Launcher
 * Material Design 3 design tokens exposed to QML.
 */

#pragma once

#include <QColor>
#include <QObject>
#include <QString>

#if defined(Q_OS_LINUX) && defined(WITH_QTDBUS)
#include <QDBusVariant>
#endif

/*!
 * Material Design 3 colour, shape and type tokens.
 *
 * A single instance is registered as the QML singleton `Md3` (module
 * `SpikyMC 1.0`).  The palette is a hand-tuned Material 3 scheme generated
 * from the SpikyMC brand green (#52A535).
 */
class Md3Theme : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool dark READ dark NOTIFY changed)
    Q_PROPERTY(QString fontFamily READ fontFamily NOTIFY changed)
    Q_PROPERTY(QColor systemAccent READ systemAccent NOTIFY changed)

    // Type scale (sp)
    Q_PROPERTY(qreal displayLarge READ displayLarge CONSTANT)
    Q_PROPERTY(qreal displayMedium READ displayMedium CONSTANT)
    Q_PROPERTY(qreal displaySmall READ displaySmall CONSTANT)
    Q_PROPERTY(qreal headlineLarge READ headlineLarge CONSTANT)
    Q_PROPERTY(qreal headlineMedium READ headlineMedium CONSTANT)
    Q_PROPERTY(qreal headlineSmall READ headlineSmall CONSTANT)
    Q_PROPERTY(qreal titleLarge READ titleLarge CONSTANT)
    Q_PROPERTY(qreal titleMedium READ titleMedium CONSTANT)
    Q_PROPERTY(qreal titleSmall READ titleSmall CONSTANT)
    Q_PROPERTY(qreal bodyLarge READ bodyLarge CONSTANT)
    Q_PROPERTY(qreal bodyMedium READ bodyMedium CONSTANT)
    Q_PROPERTY(qreal bodySmall READ bodySmall CONSTANT)
    Q_PROPERTY(qreal labelLarge READ labelLarge CONSTANT)
    Q_PROPERTY(qreal labelMedium READ labelMedium CONSTANT)
    Q_PROPERTY(qreal labelSmall READ labelSmall CONSTANT)

    // Shape scale (px)
    Q_PROPERTY(qreal shapeExtraSmall READ shapeExtraSmall NOTIFY changed)
    Q_PROPERTY(qreal shapeSmall READ shapeSmall NOTIFY changed)
    Q_PROPERTY(qreal shapeMedium READ shapeMedium NOTIFY changed)
    Q_PROPERTY(qreal shapeLarge READ shapeLarge NOTIFY changed)
    Q_PROPERTY(qreal shapeExtraLarge READ shapeExtraLarge NOTIFY changed)
    Q_PROPERTY(qreal shapeFull READ shapeFull CONSTANT)

    // Colour roles
    Q_PROPERTY(QColor primary READ primary NOTIFY changed)
    Q_PROPERTY(QColor onPrimary READ onPrimary NOTIFY changed)
    Q_PROPERTY(QColor primaryContainer READ primaryContainer NOTIFY changed)
    Q_PROPERTY(QColor onPrimaryContainer READ onPrimaryContainer NOTIFY changed)
    Q_PROPERTY(QColor secondary READ secondary NOTIFY changed)
    Q_PROPERTY(QColor onSecondary READ onSecondary NOTIFY changed)
    Q_PROPERTY(QColor secondaryContainer READ secondaryContainer NOTIFY changed)
    Q_PROPERTY(QColor onSecondaryContainer READ onSecondaryContainer NOTIFY changed)
    Q_PROPERTY(QColor tertiary READ tertiary NOTIFY changed)
    Q_PROPERTY(QColor onTertiary READ onTertiary NOTIFY changed)
    Q_PROPERTY(QColor tertiaryContainer READ tertiaryContainer NOTIFY changed)
    Q_PROPERTY(QColor onTertiaryContainer READ onTertiaryContainer NOTIFY changed)
    Q_PROPERTY(QColor error READ error NOTIFY changed)
    Q_PROPERTY(QColor onError READ onError NOTIFY changed)
    Q_PROPERTY(QColor errorContainer READ errorContainer NOTIFY changed)
    Q_PROPERTY(QColor onErrorContainer READ onErrorContainer NOTIFY changed)
    Q_PROPERTY(QColor surface READ surface NOTIFY changed)
    Q_PROPERTY(QColor onSurface READ onSurface NOTIFY changed)
    Q_PROPERTY(QColor onSurfaceVariant READ onSurfaceVariant NOTIFY changed)
    Q_PROPERTY(QColor surfaceVariant READ surfaceVariant NOTIFY changed)
    Q_PROPERTY(QColor surfaceDim READ surfaceDim NOTIFY changed)
    Q_PROPERTY(QColor surfaceBright READ surfaceBright NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainerLowest READ surfaceContainerLowest NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainerLow READ surfaceContainerLow NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainer READ surfaceContainer NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainerHigh READ surfaceContainerHigh NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainerHighest READ surfaceContainerHighest NOTIFY changed)
    Q_PROPERTY(QColor outline READ outline NOTIFY changed)
    Q_PROPERTY(QColor outlineVariant READ outlineVariant NOTIFY changed)
    Q_PROPERTY(QColor inverseSurface READ inverseSurface NOTIFY changed)
    Q_PROPERTY(QColor inverseOnSurface READ inverseOnSurface NOTIFY changed)
    Q_PROPERTY(QColor inversePrimary READ inversePrimary NOTIFY changed)
    Q_PROPERTY(QColor scrim READ scrim NOTIFY changed)
    Q_PROPERTY(QColor shadow READ shadow NOTIFY changed)
    Q_PROPERTY(QColor success READ success NOTIFY changed)
    Q_PROPERTY(QColor onSuccess READ onSuccess NOTIFY changed)

   public:
    explicit Md3Theme(QObject* parent = nullptr);

    bool dark() const { return m_dark; }
    QColor systemAccent() const;
    Q_INVOKABLE void configure(const QString& mode, const QString& accent, int rounding, bool neutral, const QString& font);
    Q_INVOKABLE void restore();

    QString fontFamily() const;

    qreal displayLarge() const { return 57; }
    qreal displayMedium() const { return 45; }
    qreal displaySmall() const { return 36; }
    qreal headlineLarge() const { return 32; }
    qreal headlineMedium() const { return 28; }
    qreal headlineSmall() const { return 24; }
    qreal titleLarge() const { return 22; }
    qreal titleMedium() const { return 16; }
    qreal titleSmall() const { return 14; }
    qreal bodyLarge() const { return 16; }
    qreal bodyMedium() const { return 14; }
    qreal bodySmall() const { return 12; }
    qreal labelLarge() const { return 14; }
    qreal labelMedium() const { return 12; }
    qreal labelSmall() const { return 11; }

    qreal shapeExtraSmall() const { return 4 * m_rounding; }
    qreal shapeSmall() const { return 8 * m_rounding; }
    qreal shapeMedium() const { return 12 * m_rounding; }
    qreal shapeLarge() const { return 16 * m_rounding; }
    qreal shapeExtraLarge() const { return 28 * m_rounding; }
    qreal shapeFull() const { return 9999; }

    QColor primary() const;
    QColor onPrimary() const;
    QColor primaryContainer() const;
    QColor onPrimaryContainer() const;
    QColor secondary() const;
    QColor onSecondary() const;
    QColor secondaryContainer() const;
    QColor onSecondaryContainer() const;
    QColor tertiary() const;
    QColor onTertiary() const;
    QColor tertiaryContainer() const;
    QColor onTertiaryContainer() const;
    QColor error() const;
    QColor onError() const;
    QColor errorContainer() const;
    QColor onErrorContainer() const;
    QColor surface() const;
    QColor onSurface() const;
    QColor onSurfaceVariant() const;
    QColor surfaceVariant() const;
    QColor surfaceDim() const;
    QColor surfaceBright() const;
    QColor surfaceContainerLowest() const;
    QColor surfaceContainerLow() const;
    QColor surfaceContainer() const;
    QColor surfaceContainerHigh() const;
    QColor surfaceContainerHighest() const;
    QColor outline() const;
    QColor outlineVariant() const;
    QColor inverseSurface() const;
    QColor inverseOnSurface() const;
    QColor inversePrimary() const;
    QColor scrim() const;
    QColor shadow() const;
    QColor success() const;
    QColor onSuccess() const;

   signals:
    void changed();

#if defined(Q_OS_LINUX) && defined(WITH_QTDBUS)
   private slots:
    void portalSettingChanged(const QString& nameSpace, const QString& key, const QDBusVariant& value);
#endif

   private:
    struct Scheme {
        QColor primary, onPrimary, primaryContainer, onPrimaryContainer;
        QColor secondary, onSecondary, secondaryContainer, onSecondaryContainer;
        QColor tertiary, onTertiary, tertiaryContainer, onTertiaryContainer;
        QColor error, onError, errorContainer, onErrorContainer;
        QColor surface, onSurface, onSurfaceVariant, surfaceVariant;
        QColor surfaceDim, surfaceBright;
        QColor surfaceContainerLowest, surfaceContainerLow, surfaceContainer, surfaceContainerHigh, surfaceContainerHighest;
        QColor outline, outlineVariant;
        QColor inverseSurface, inverseOnSurface, inversePrimary;
        QColor scrim, shadow, success, onSuccess;
    };

    const Scheme& scheme() const { return m_current; }
    void refresh();
    void setSystemAccent(const QColor& color);
    bool eventFilter(QObject* watched, QEvent* event) override;
#if defined(Q_OS_LINUX) && defined(WITH_QTDBUS)
    void initSystemAccent();
    void queryPortalAccent(const QString& method, bool fallbackToRead);
#endif

    bool m_dark = false;
    bool m_neutral = false;
    qreal m_rounding = 1;
    QString m_mode, m_accent, m_customFont;
    QColor m_systemAccent;
    bool m_portalAccent = false;
    Scheme m_current;
    mutable QString m_fontFamily;
    Scheme m_lightScheme;
    Scheme m_darkScheme;
};
