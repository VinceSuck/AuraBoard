/*
 * AuraBoard — theme and design tokens.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ThemeController.h"

#include "settings/SettingsManager.h"

#include <QGuiApplication>
#include <QStyleHints>

namespace {

// Warm, paper-like light palette with a muted terracotta accent.
struct LightPalette {
    static QColor canvas() { return QColor("#F3F0EA"); }
    static QColor canvasAlt() { return QColor("#EBE7DF"); }
    static QColor surface() { return QColor("#FCFAF6"); }
    static QColor surfaceElevated() { return QColor("#FFFFFF"); }
    static QColor surfaceSunken() { return QColor("#EFEBE4"); }
    static QColor border() { return QColor("#E2DCD2"); }
    static QColor borderStrong() { return QColor("#C9C1B5"); }
    static QColor text() { return QColor("#292824"); }
    static QColor textSecondary() { return QColor("#655F56"); }
    static QColor textMuted() { return QColor("#989187"); }
    static QColor textOnAccent() { return QColor("#FFF8F4"); }
    static QColor accent() { return QColor("#B45F42"); }
    static QColor accentHover() { return QColor("#9F5137"); }
    static QColor accentSoft() { return QColor("#F4E2D9"); }
    static QColor accentSoftText() { return QColor("#8A4429"); }
    static QColor danger() { return QColor("#B9473C"); }
    static QColor dangerSoft() { return QColor("#F6E1DE"); }
    static QColor success() { return QColor("#5A7758"); }
    static QColor selection() { return QColor("#B45F42"); }
    static QColor guide() { return QColor(180, 95, 66, 190); }
    static QColor shadow() { return QColor(41, 40, 36, 34); }
    static QColor gridMinor() { return QColor(41, 40, 36, 14); }
    static QColor gridMajor() { return QColor(41, 40, 36, 26); }
};

// Deep charcoal palette, warm highlights, softened accent for glow.
struct DarkPalette {
    static QColor canvas() { return QColor("#151514"); }
    static QColor canvasAlt() { return QColor("#1B1B19"); }
    static QColor surface() { return QColor("#1E1E1C"); }
    static QColor surfaceElevated() { return QColor("#272725"); }
    static QColor surfaceSunken() { return QColor("#111110"); }
    static QColor border() { return QColor("#33322E"); }
    static QColor borderStrong() { return QColor("#4A4842"); }
    static QColor text() { return QColor("#F2EEE7"); }
    static QColor textSecondary() { return QColor("#B1AA9F"); }
    static QColor textMuted() { return QColor("#7E786E"); }
    static QColor textOnAccent() { return QColor("#20120D"); }
    static QColor accent() { return QColor("#E08C69"); }
    static QColor accentHover() { return QColor("#EDA07F"); }
    static QColor accentSoft() { return QColor("#3A2921"); }
    static QColor accentSoftText() { return QColor("#F0B69D"); }
    static QColor danger() { return QColor("#E27B70"); }
    static QColor dangerSoft() { return QColor("#3B2320"); }
    static QColor success() { return QColor("#92AF8B"); }
    static QColor selection() { return QColor("#E08C69"); }
    static QColor guide() { return QColor(224, 140, 105, 205); }
    static QColor shadow() { return QColor(0, 0, 0, 110); }
    static QColor gridMinor() { return QColor(242, 238, 231, 13); }
    static QColor gridMajor() { return QColor(242, 238, 231, 25); }
};

} // namespace

ThemeController::ThemeController(SettingsManager *settings, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
{
    updateDark();
    if (m_settings) {
        connect(m_settings, &SettingsManager::themeModeChanged, this,
                &ThemeController::updateDark);
    }
    // Follow the desktop colour scheme live while the mode is "system".
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
            &ThemeController::updateDark);
}

void ThemeController::updateDark()
{
    bool dark = false;
    const QString mode = m_settings ? m_settings->themeMode() : QStringLiteral("system");
    if (mode == QLatin1String("dark")) {
        dark = true;
    } else if (mode == QLatin1String("light")) {
        dark = false;
    } else {
        dark = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    }
    if (dark == m_dark)
        return;
    m_dark = dark;
    emit changed();
}

void ThemeController::setIconFontFamily(const QString &family)
{
    if (family.isEmpty() || family == m_iconFamily)
        return;
    m_iconFamily = family;
    emit changed();
}

#define AURA_COLOR(name, Light, Dark)                                                              \
    QColor ThemeController::name() const                                                           \
    {                                                                                              \
        return m_dark ? Dark##Palette::name() : Light##Palette::name();                            \
    }

AURA_COLOR(canvas, Light, Dark)
AURA_COLOR(canvasAlt, Light, Dark)
AURA_COLOR(surface, Light, Dark)
AURA_COLOR(surfaceElevated, Light, Dark)
AURA_COLOR(surfaceSunken, Light, Dark)
AURA_COLOR(border, Light, Dark)
AURA_COLOR(borderStrong, Light, Dark)
AURA_COLOR(text, Light, Dark)
AURA_COLOR(textSecondary, Light, Dark)
AURA_COLOR(textMuted, Light, Dark)
AURA_COLOR(textOnAccent, Light, Dark)
AURA_COLOR(accent, Light, Dark)
AURA_COLOR(accentHover, Light, Dark)
AURA_COLOR(accentSoft, Light, Dark)
AURA_COLOR(accentSoftText, Light, Dark)
AURA_COLOR(danger, Light, Dark)
AURA_COLOR(dangerSoft, Light, Dark)
AURA_COLOR(success, Light, Dark)
AURA_COLOR(selection, Light, Dark)
AURA_COLOR(guide, Light, Dark)
AURA_COLOR(shadow, Light, Dark)
AURA_COLOR(gridMinor, Light, Dark)
AURA_COLOR(gridMajor, Light, Dark)

#undef AURA_COLOR

QVariantList ThemeController::noteColors() const
{
    // Pastel paper swatches that remain readable with dark ink in both themes.
    static const QList<QColor> swatches = {
        QColor("#F6E7B2"), // butter
        QColor("#F3D6CE"), // blush
        QColor("#DCE8D5"), // sage
        QColor("#D6E3EE"), // sky
        QColor("#E8DDF2"), // lilac
        QColor("#F7EFE2"), // cream
        QColor("#F1DCC2"), // sand
        QColor("#D8E9E5"), // mint
    };
    QVariantList list;
    list.reserve(swatches.size());
    for (const QColor &c : swatches)
        list.append(c);
    return list;
}
