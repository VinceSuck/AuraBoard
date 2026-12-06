/*
 * Material Clock — Material You inspired color system.
 * SPDX-License-Identifier: MIT
 */
#include "Theme.h"
#include "Settings.h"

#include <QtMath>

namespace {

QColor hslColor(qreal hue, qreal saturation, qreal lightness, qreal alpha = 1.0)
{
    hue = std::fmod(hue, 1.0);
    if (hue < 0)
        hue += 1.0;
    return QColor::fromHslF(qBound<qreal>(0.0, hue, 1.0),
                            qBound<qreal>(0.0, saturation, 1.0),
                            qBound<qreal>(0.0, lightness, 1.0),
                            qBound<qreal>(0.0, alpha, 1.0));
}

qreal hueOf(const QColor &color)
{
    const qreal hue = color.hslHueF();
    return hue < 0 ? 0.78 : hue;
}

} // namespace

Theme::Theme(Settings *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    connect(settings, &Settings::effectiveAccentChanged, this, &Theme::rebuild);
    connect(settings, &Settings::themeModeChanged, this, &Theme::rebuild);
    connect(settings, &Settings::systemDarkChanged, this, &Theme::rebuild);
    rebuild();
}

QColor Theme::alpha(const QColor &color, qreal opacity) const
{
    QColor result = color;
    result.setAlphaF(qBound<qreal>(0.0, opacity, 1.0));
    return result;
}

QColor Theme::mix(const QColor &a, const QColor &b, qreal amount) const
{
    amount = qBound<qreal>(0.0, amount, 1.0);
    return QColor::fromRgbF(a.redF() * (1 - amount) + b.redF() * amount,
                            a.greenF() * (1 - amount) + b.greenF() * amount,
                            a.blueF() * (1 - amount) + b.blueF() * amount,
                            a.alphaF() * (1 - amount) + b.alphaF() * amount);
}

QColor Theme::tonal(const QColor &base, qreal lightness, qreal saturation,
                    qreal hueShift) const
{
    const qreal hue = hueOf(base) + hueShift;
    const qreal sat = saturation < 0 ? base.hslSaturationF() : saturation;
    return hslColor(hue, sat, lightness);
}

void Theme::rebuild()
{
    const QString mode = m_settings->themeMode();
    m_dark = mode == QLatin1String("dark")
             || (mode == QLatin1String("system") && m_settings->systemDark());
    m_accent = m_settings->effectiveAccent();
    const qreal h = hueOf(m_accent);
    const qreal seedSat = qBound<qreal>(0.35, m_accent.hslSaturationF(), 0.95);

    if (m_dark) {
        m_surface = hslColor(h, 0.10, 0.070);
        m_surfaceDim = hslColor(h, 0.09, 0.050);
        m_surfaceBright = hslColor(h, 0.08, 0.220);
        m_surfaceContainerLowest = hslColor(h, 0.10, 0.045);
        m_surfaceContainerLow = hslColor(h, 0.09, 0.095);
        m_surfaceContainer = hslColor(h, 0.08, 0.120);
        m_surfaceContainerHigh = hslColor(h, 0.08, 0.150);
        m_surfaceContainerHighest = hslColor(h, 0.07, 0.185);
        m_surfaceVariant = hslColor(h, 0.07, 0.200);
        m_onSurface = hslColor(h, 0.035, 0.945);
        m_onSurfaceVariant = hslColor(h, 0.075, 0.730);

        m_primary = hslColor(h, qMax<qreal>(0.55, seedSat * 0.72), 0.790);
        m_onPrimary = hslColor(h, 0.50, 0.170);
        m_primaryContainer = hslColor(h, qMax<qreal>(0.34, seedSat * 0.45), 0.300);
        m_onPrimaryContainer = hslColor(h, 0.55, 0.925);

        m_secondary = hslColor(h, 0.28, 0.800);
        m_onSecondary = hslColor(h, 0.28, 0.190);
        m_secondaryContainer = hslColor(h, 0.24, 0.280);
        m_onSecondaryContainer = hslColor(h, 0.38, 0.920);

        m_tertiary = hslColor(h + 0.145, 0.42, 0.790);
        m_onTertiary = hslColor(h + 0.145, 0.42, 0.180);
        m_tertiaryContainer = hslColor(h + 0.145, 0.34, 0.300);
        m_onTertiaryContainer = hslColor(h + 0.145, 0.45, 0.925);

        m_error = QColor(QStringLiteral("#FFB4AB"));
        m_onError = QColor(QStringLiteral("#690005"));
        m_errorContainer = QColor(QStringLiteral("#93000A"));
        m_onErrorContainer = QColor(QStringLiteral("#FFDAD6"));

        m_outline = hslColor(h, 0.055, 0.535);
        m_outlineVariant = hslColor(h, 0.055, 0.300);

        m_inverseSurface = hslColor(h, 0.04, 0.910);
        m_inverseOnSurface = hslColor(h, 0.06, 0.190);
        m_inversePrimary = hslColor(h, qMax<qreal>(0.50, seedSat * 0.72), 0.420);
    } else {
        m_surface = hslColor(h, 0.30, 0.985);
        m_surfaceDim = hslColor(h, 0.18, 0.870);
        m_surfaceBright = hslColor(h, 0.22, 0.995);
        m_surfaceContainerLowest = hslColor(h, 0.22, 1.000);
        m_surfaceContainerLow = hslColor(h, 0.24, 0.968);
        m_surfaceContainer = hslColor(h, 0.22, 0.945);
        m_surfaceContainerHigh = hslColor(h, 0.20, 0.920);
        m_surfaceContainerHighest = hslColor(h, 0.18, 0.895);
        m_surfaceVariant = hslColor(h, 0.12, 0.895);
        m_onSurface = hslColor(h, 0.10, 0.115);
        m_onSurfaceVariant = hslColor(h, 0.075, 0.380);

        m_primary = hslColor(h, qMax<qreal>(0.48, seedSat * 0.62), 0.400);
        m_onPrimary = hslColor(h, 0.25, 0.995);
        m_primaryContainer = hslColor(h, qMax<qreal>(0.55, seedSat * 0.60), 0.900);
        m_onPrimaryContainer = hslColor(h, qMax<qreal>(0.45, seedSat * 0.55), 0.205);

        m_secondary = hslColor(h, 0.28, 0.420);
        m_onSecondary = hslColor(h, 0.22, 0.995);
        m_secondaryContainer = hslColor(h, 0.36, 0.900);
        m_onSecondaryContainer = hslColor(h, 0.32, 0.205);

        m_tertiary = hslColor(h + 0.145, 0.35, 0.420);
        m_onTertiary = hslColor(h + 0.145, 0.20, 0.995);
        m_tertiaryContainer = hslColor(h + 0.145, 0.45, 0.900);
        m_onTertiaryContainer = hslColor(h + 0.145, 0.40, 0.205);

        m_error = QColor(QStringLiteral("#BA1A1A"));
        m_onError = QColor(QStringLiteral("#FFFFFF"));
        m_errorContainer = QColor(QStringLiteral("#FFDAD6"));
        m_onErrorContainer = QColor(QStringLiteral("#410002"));

        m_outline = hslColor(h, 0.06, 0.500);
        m_outlineVariant = hslColor(h, 0.06, 0.800);

        m_inverseSurface = hslColor(h, 0.06, 0.190);
        m_inverseOnSurface = hslColor(h, 0.05, 0.940);
        m_inversePrimary = hslColor(h, qMax<qreal>(0.55, seedSat * 0.72), 0.790);
    }

    m_shadow = QColor(0, 0, 0);
    m_scrim = QColor(0, 0, 0);
    emit changed();
}
