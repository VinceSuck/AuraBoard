/*
 * Material Clock — Material You inspired color system.
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <QColor>
#include <QObject>

class Settings;

class Theme : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool dark READ dark NOTIFY changed)
    Q_PROPERTY(QColor accent READ accent NOTIFY changed)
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
    Q_PROPERTY(QColor surfaceDim READ surfaceDim NOTIFY changed)
    Q_PROPERTY(QColor surfaceBright READ surfaceBright NOTIFY changed)
    Q_PROPERTY(QColor surfaceVariant READ surfaceVariant NOTIFY changed)
    Q_PROPERTY(QColor onSurfaceVariant READ onSurfaceVariant NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainerLowest READ surfaceContainerLowest NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainerLow READ surfaceContainerLow NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainer READ surfaceContainer NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainerHigh READ surfaceContainerHigh NOTIFY changed)
    Q_PROPERTY(QColor surfaceContainerHighest READ surfaceContainerHighest NOTIFY changed)
    Q_PROPERTY(QColor outline READ outline NOTIFY changed)
    Q_PROPERTY(QColor outlineVariant READ outlineVariant NOTIFY changed)
    Q_PROPERTY(QColor shadow READ shadow NOTIFY changed)
    Q_PROPERTY(QColor scrim READ scrim NOTIFY changed)
    Q_PROPERTY(QColor inverseSurface READ inverseSurface NOTIFY changed)
    Q_PROPERTY(QColor inverseOnSurface READ inverseOnSurface NOTIFY changed)
    Q_PROPERTY(QColor inversePrimary READ inversePrimary NOTIFY changed)

public:
    explicit Theme(Settings *settings, QObject *parent = nullptr);

    bool dark() const { return m_dark; }
    QColor accent() const { return m_accent; }
    QColor primary() const { return m_primary; }
    QColor onPrimary() const { return m_onPrimary; }
    QColor primaryContainer() const { return m_primaryContainer; }
    QColor onPrimaryContainer() const { return m_onPrimaryContainer; }
    QColor secondary() const { return m_secondary; }
    QColor onSecondary() const { return m_onSecondary; }
    QColor secondaryContainer() const { return m_secondaryContainer; }
    QColor onSecondaryContainer() const { return m_onSecondaryContainer; }
    QColor tertiary() const { return m_tertiary; }
    QColor onTertiary() const { return m_onTertiary; }
    QColor tertiaryContainer() const { return m_tertiaryContainer; }
    QColor onTertiaryContainer() const { return m_onTertiaryContainer; }
    QColor error() const { return m_error; }
    QColor onError() const { return m_onError; }
    QColor errorContainer() const { return m_errorContainer; }
    QColor onErrorContainer() const { return m_onErrorContainer; }
    QColor surface() const { return m_surface; }
    QColor onSurface() const { return m_onSurface; }
    QColor surfaceDim() const { return m_surfaceDim; }
    QColor surfaceBright() const { return m_surfaceBright; }
    QColor surfaceVariant() const { return m_surfaceVariant; }
    QColor onSurfaceVariant() const { return m_onSurfaceVariant; }
    QColor surfaceContainerLowest() const { return m_surfaceContainerLowest; }
    QColor surfaceContainerLow() const { return m_surfaceContainerLow; }
    QColor surfaceContainer() const { return m_surfaceContainer; }
    QColor surfaceContainerHigh() const { return m_surfaceContainerHigh; }
    QColor surfaceContainerHighest() const { return m_surfaceContainerHighest; }
    QColor outline() const { return m_outline; }
    QColor outlineVariant() const { return m_outlineVariant; }
    QColor shadow() const { return m_shadow; }
    QColor scrim() const { return m_scrim; }
    QColor inverseSurface() const { return m_inverseSurface; }
    QColor inverseOnSurface() const { return m_inverseOnSurface; }
    QColor inversePrimary() const { return m_inversePrimary; }

    Q_INVOKABLE QColor alpha(const QColor &color, qreal opacity) const;
    Q_INVOKABLE QColor mix(const QColor &a, const QColor &b, qreal amount) const;
    Q_INVOKABLE QColor tonal(const QColor &base, qreal lightness, qreal saturation = -1.0,
                             qreal hueShift = 0.0) const;

signals:
    void changed();

private:
    void rebuild();

    Settings *m_settings = nullptr;
    bool m_dark = true;
    QColor m_accent;
    QColor m_primary, m_onPrimary, m_primaryContainer, m_onPrimaryContainer;
    QColor m_secondary, m_onSecondary, m_secondaryContainer, m_onSecondaryContainer;
    QColor m_tertiary, m_onTertiary, m_tertiaryContainer, m_onTertiaryContainer;
    QColor m_error, m_onError, m_errorContainer, m_onErrorContainer;
    QColor m_surface, m_onSurface, m_surfaceDim, m_surfaceBright;
    QColor m_surfaceVariant, m_onSurfaceVariant;
    QColor m_surfaceContainerLowest, m_surfaceContainerLow, m_surfaceContainer;
    QColor m_surfaceContainerHigh, m_surfaceContainerHighest;
    QColor m_outline, m_outlineVariant, m_shadow, m_scrim;
    QColor m_inverseSurface, m_inverseOnSurface, m_inversePrimary;
};
