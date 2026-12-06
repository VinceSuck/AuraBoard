/*
 * Material Clock — persistent preferences.
 * SPDX-License-Identifier: MIT
 */
#include "Settings.h"
#include "Storage.h"

#include <QDir>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QLocale>
#include <QPalette>
#include <QStyleHints>
#include <QTimer>

Settings::Settings(QObject *parent)
    : QObject(parent)
    , m_store(Storage::filePath(QStringLiteral("settings.ini")), QSettings::IniFormat)
{
    const QString detectedFormat = QLocale::system().timeFormat(QLocale::ShortFormat);
    m_use24Hour = m_store.value(QStringLiteral("clock/use24Hour"),
                                detectedFormat.contains(QLatin1Char('H')))
                      .toBool();
    m_showSeconds = m_store.value(QStringLiteral("clock/showSeconds"), true).toBool();
    m_analogClock = m_store.value(QStringLiteral("clock/analog"), false).toBool();
    m_themeMode = m_store.value(QStringLiteral("appearance/theme"), QStringLiteral("dark")).toString();
    m_accent = m_store.value(QStringLiteral("appearance/accent"), QStringLiteral("#D0BCFF")).toString();
    m_useSystemAccent = m_store.value(QStringLiteral("appearance/systemAccent"), false).toBool();
    m_defaultSnooze = qBound(1, m_store.value(QStringLiteral("alarm/snooze"), 10).toInt(), 60);
    m_windowWidth = qBound(760, m_store.value(QStringLiteral("window/width"), 1180).toInt(), 10000);
    m_windowHeight = qBound(560, m_store.value(QStringLiteral("window/height"), 780).toInt(), 10000);
    m_windowX = m_store.value(QStringLiteral("window/x"), -1).toInt();
    m_windowY = m_store.value(QStringLiteral("window/y"), -1).toInt();

    if (m_themeMode != QLatin1String("dark") && m_themeMode != QLatin1String("light")
        && m_themeMode != QLatin1String("system")) {
        m_themeMode = QStringLiteral("dark");
    }

    reloadSystemAccent();

    if (QGuiApplication::styleHints()) {
        connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
                this, &Settings::detectSystemTheme);
    }
    if (auto *gui = qobject_cast<QGuiApplication *>(QCoreApplication::instance()))
        connect(gui, &QGuiApplication::paletteChanged, this, &Settings::detectSystemTheme);

    auto *watcher = new QFileSystemWatcher(this);
    const QString kdeGlobals = QDir::homePath() + QStringLiteral("/.config/kdeglobals");
    if (QFileInfo::exists(kdeGlobals))
        watcher->addPath(kdeGlobals);
    connect(watcher, &QFileSystemWatcher::fileChanged, this, [this, watcher, kdeGlobals]() {
        reloadSystemAccent();
        if (QFileInfo::exists(kdeGlobals) && !watcher->files().contains(kdeGlobals))
            watcher->addPath(kdeGlobals);
    });
    auto *accentPoll = new QTimer(this);
    accentPoll->setInterval(30000);
    connect(accentPoll, &QTimer::timeout, this, &Settings::reloadSystemAccent);
    accentPoll->start();

    detectSystemTheme();
}

void Settings::persist(const QString &key, const QVariant &value)
{
    m_store.setValue(key, value);
    m_store.sync();
}

void Settings::detectSystemTheme()
{
    bool dark = true;
    if (QGuiApplication::styleHints()) {
        dark = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    } else {
        dark = QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
    }
    if (dark != m_systemDark) {
        m_systemDark = dark;
        emit systemDarkChanged();
    }
}

bool Settings::systemDark() const
{
    return m_systemDark;
}

QColor Settings::parseKdeColor(const QString &value)
{
    const QString trimmed = value.trimmed();
    if (trimmed.isEmpty())
        return {};
    if (trimmed.startsWith(QLatin1Char('#')))
        return QColor(trimmed);
    const QStringList parts = trimmed.split(QLatin1Char(','));
    if (parts.size() >= 3) {
        const int r = qBound(0, parts.at(0).trimmed().toInt(), 255);
        const int g = qBound(0, parts.at(1).trimmed().toInt(), 255);
        const int b = qBound(0, parts.at(2).trimmed().toInt(), 255);
        return QColor(r, g, b);
    }
    return {};
}

void Settings::reloadSystemAccent()
{
    QColor accent;
    QSettings kde(QDir::homePath() + QStringLiteral("/.config/kdeglobals"), QSettings::IniFormat);
    accent = parseKdeColor(kde.value(QStringLiteral("General/AccentColor")).toString());
    if (!accent.isValid()) {
        accent = parseKdeColor(
            kde.value(QStringLiteral("Colors:Selection/BackgroundNormal")).toString());
    }
    if (!accent.isValid())
        accent = QColor(QStringLiteral("#5775B3"));
    if (accent != m_systemAccent) {
        m_systemAccent = accent;
        emit systemAccentChanged();
        if (m_useSystemAccent)
            emit effectiveAccentChanged();
    }
}

QColor Settings::effectiveAccent() const
{
    if (m_useSystemAccent)
        return m_systemAccent;
    QColor color(m_accent);
    return color.isValid() ? color : QColor(QStringLiteral("#D0BCFF"));
}

void Settings::setUse24Hour(bool value)
{
    if (value == m_use24Hour)
        return;
    m_use24Hour = value;
    persist(QStringLiteral("clock/use24Hour"), value);
    emit use24HourChanged();
}

void Settings::setShowSeconds(bool value)
{
    if (value == m_showSeconds)
        return;
    m_showSeconds = value;
    persist(QStringLiteral("clock/showSeconds"), value);
    emit showSecondsChanged();
}

void Settings::setAnalogClock(bool value)
{
    if (value == m_analogClock)
        return;
    m_analogClock = value;
    persist(QStringLiteral("clock/analog"), value);
    emit analogClockChanged();
}

void Settings::setThemeMode(const QString &value)
{
    if (value == m_themeMode)
        return;
    if (value != QLatin1String("dark") && value != QLatin1String("light")
        && value != QLatin1String("system"))
        return;
    m_themeMode = value;
    persist(QStringLiteral("appearance/theme"), value);
    emit themeModeChanged();
}

void Settings::setAccent(const QString &value)
{
    QColor color(value);
    if (!color.isValid())
        return;
    const QString normalized = color.name(QColor::HexRgb);
    if (normalized == m_accent)
        return;
    m_accent = normalized;
    persist(QStringLiteral("appearance/accent"), normalized);
    emit accentChanged();
    if (!m_useSystemAccent)
        emit effectiveAccentChanged();
}

void Settings::setUseSystemAccent(bool value)
{
    if (value == m_useSystemAccent)
        return;
    m_useSystemAccent = value;
    persist(QStringLiteral("appearance/systemAccent"), value);
    emit useSystemAccentChanged();
    emit effectiveAccentChanged();
}

void Settings::setDefaultSnooze(int value)
{
    value = qBound(1, value, 60);
    if (value == m_defaultSnooze)
        return;
    m_defaultSnooze = value;
    persist(QStringLiteral("alarm/snooze"), value);
    emit defaultSnoozeChanged();
}

void Settings::setWindowWidth(int value)
{
    value = qBound(720, value, 10000);
    if (value == m_windowWidth)
        return;
    m_windowWidth = value;
    persist(QStringLiteral("window/width"), value);
    emit windowGeometryChanged();
}

void Settings::setWindowHeight(int value)
{
    value = qBound(540, value, 10000);
    if (value == m_windowHeight)
        return;
    m_windowHeight = value;
    persist(QStringLiteral("window/height"), value);
    emit windowGeometryChanged();
}

void Settings::setWindowX(int value)
{
    if (value == m_windowX)
        return;
    m_windowX = value;
    persist(QStringLiteral("window/x"), value);
    emit windowGeometryChanged();
}

void Settings::setWindowY(int value)
{
    if (value == m_windowY)
        return;
    m_windowY = value;
    persist(QStringLiteral("window/y"), value);
    emit windowGeometryChanged();
}
