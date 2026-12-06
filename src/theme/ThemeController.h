/*
 * AuraBoard — theme and design tokens.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QColor>
#include <QObject>
#include <QStringList>
#include <QVariantList>

class SettingsManager;

/*!
 * Central design-token provider.  Every colour, radius, spacing step and
 * animation duration used by the QML frontend comes from here so that both
 * themes stay consistent and no arbitrary colours leak into the UI.
 */
class ThemeController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool dark READ dark NOTIFY changed)

    Q_PROPERTY(QColor canvas READ canvas NOTIFY changed)
    Q_PROPERTY(QColor canvasAlt READ canvasAlt NOTIFY changed)
    Q_PROPERTY(QColor surface READ surface NOTIFY changed)
    Q_PROPERTY(QColor surfaceElevated READ surfaceElevated NOTIFY changed)
    Q_PROPERTY(QColor surfaceSunken READ surfaceSunken NOTIFY changed)
    Q_PROPERTY(QColor border READ border NOTIFY changed)
    Q_PROPERTY(QColor borderStrong READ borderStrong NOTIFY changed)
    Q_PROPERTY(QColor text READ text NOTIFY changed)
    Q_PROPERTY(QColor textSecondary READ textSecondary NOTIFY changed)
    Q_PROPERTY(QColor textMuted READ textMuted NOTIFY changed)
    Q_PROPERTY(QColor textOnAccent READ textOnAccent NOTIFY changed)
    Q_PROPERTY(QColor accent READ accent NOTIFY changed)
    Q_PROPERTY(QColor accentHover READ accentHover NOTIFY changed)
    Q_PROPERTY(QColor accentSoft READ accentSoft NOTIFY changed)
    Q_PROPERTY(QColor accentSoftText READ accentSoftText NOTIFY changed)
    Q_PROPERTY(QColor danger READ danger NOTIFY changed)
    Q_PROPERTY(QColor dangerSoft READ dangerSoft NOTIFY changed)
    Q_PROPERTY(QColor success READ success NOTIFY changed)
    Q_PROPERTY(QColor selection READ selection NOTIFY changed)
    Q_PROPERTY(QColor guide READ guide NOTIFY changed)
    Q_PROPERTY(QColor shadow READ shadow NOTIFY changed)
    Q_PROPERTY(QColor gridMinor READ gridMinor NOTIFY changed)
    Q_PROPERTY(QColor gridMajor READ gridMajor NOTIFY changed)
    Q_PROPERTY(QVariantList noteColors READ noteColors NOTIFY changed)

    Q_PROPERTY(QString fontFamily READ fontFamily CONSTANT)
    Q_PROPERTY(QString displayFamily READ displayFamily CONSTANT)
    Q_PROPERTY(QString iconFontFamily READ iconFontFamily CONSTANT)

    Q_PROPERTY(int radiusSm READ radiusSm CONSTANT)
    Q_PROPERTY(int radiusMd READ radiusMd CONSTANT)
    Q_PROPERTY(int radiusLg READ radiusLg CONSTANT)
    Q_PROPERTY(int radiusXl READ radiusXl CONSTANT)
    Q_PROPERTY(int spaceXs READ spaceXs CONSTANT)
    Q_PROPERTY(int spaceSm READ spaceSm CONSTANT)
    Q_PROPERTY(int spaceMd READ spaceMd CONSTANT)
    Q_PROPERTY(int spaceLg READ spaceLg CONSTANT)
    Q_PROPERTY(int spaceXl READ spaceXl CONSTANT)
    Q_PROPERTY(int fontSizeSmall READ fontSizeSmall CONSTANT)
    Q_PROPERTY(int fontSizeBody READ fontSizeBody CONSTANT)
    Q_PROPERTY(int fontSizeSubtitle READ fontSizeSubtitle CONSTANT)
    Q_PROPERTY(int fontSizeTitle READ fontSizeTitle CONSTANT)
    Q_PROPERTY(int animFast READ animFast CONSTANT)
    Q_PROPERTY(int animNormal READ animNormal CONSTANT)
    Q_PROPERTY(int animSlow READ animSlow CONSTANT)

public:
    explicit ThemeController(SettingsManager *settings, QObject *parent = nullptr);

    bool dark() const { return m_dark; }

    QColor canvas() const;
    QColor canvasAlt() const;
    QColor surface() const;
    QColor surfaceElevated() const;
    QColor surfaceSunken() const;
    QColor border() const;
    QColor borderStrong() const;
    QColor text() const;
    QColor textSecondary() const;
    QColor textMuted() const;
    QColor textOnAccent() const;
    QColor accent() const;
    QColor accentHover() const;
    QColor accentSoft() const;
    QColor accentSoftText() const;
    QColor danger() const;
    QColor dangerSoft() const;
    QColor success() const;
    QColor selection() const;
    QColor guide() const;
    QColor shadow() const;
    QColor gridMinor() const;
    QColor gridMajor() const;
    QVariantList noteColors() const;

    QString fontFamily() const { return QStringLiteral("Roboto"); }
    QString displayFamily() const { return QStringLiteral("Roboto"); }
    QString iconFontFamily() const { return m_iconFamily; }

    int radiusSm() const { return 8; }
    int radiusMd() const { return 12; }
    int radiusLg() const { return 18; }
    int radiusXl() const { return 24; }
    int spaceXs() const { return 4; }
    int spaceSm() const { return 8; }
    int spaceMd() const { return 12; }
    int spaceLg() const { return 16; }
    int spaceXl() const { return 24; }
    int fontSizeSmall() const { return 11; }
    int fontSizeBody() const { return 13; }
    int fontSizeSubtitle() const { return 15; }
    int fontSizeTitle() const { return 21; }
    int animFast() const { return 130; }
    int animNormal() const { return 210; }
    int animSlow() const { return 330; }

    void setIconFontFamily(const QString &family);

signals:
    void changed();

private:
    void updateDark();

    SettingsManager *m_settings = nullptr;
    QString m_iconFamily = QStringLiteral("Material Icons Round");
    bool m_dark = false;
};
