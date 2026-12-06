/*
 * Material Clock — persistent preferences.
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <QColor>
#include <QObject>
#include <QSettings>
#include <QString>

class Settings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool use24Hour READ use24Hour WRITE setUse24Hour NOTIFY use24HourChanged)
    Q_PROPERTY(bool showSeconds READ showSeconds WRITE setShowSeconds NOTIFY showSecondsChanged)
    Q_PROPERTY(bool analogClock READ analogClock WRITE setAnalogClock NOTIFY analogClockChanged)
    Q_PROPERTY(QString themeMode READ themeMode WRITE setThemeMode NOTIFY themeModeChanged)
    Q_PROPERTY(QString accent READ accent WRITE setAccent NOTIFY accentChanged)
    Q_PROPERTY(bool useSystemAccent READ useSystemAccent WRITE setUseSystemAccent NOTIFY useSystemAccentChanged)
    Q_PROPERTY(QColor systemAccent READ systemAccent NOTIFY systemAccentChanged)
    Q_PROPERTY(QColor effectiveAccent READ effectiveAccent NOTIFY effectiveAccentChanged)
    Q_PROPERTY(int defaultSnooze READ defaultSnooze WRITE setDefaultSnooze NOTIFY defaultSnoozeChanged)
    Q_PROPERTY(int windowWidth READ windowWidth WRITE setWindowWidth NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowHeight READ windowHeight WRITE setWindowHeight NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowX READ windowX WRITE setWindowX NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowY READ windowY WRITE setWindowY NOTIFY windowGeometryChanged)
    Q_PROPERTY(bool systemDark READ systemDark NOTIFY systemDarkChanged)

public:
    explicit Settings(QObject *parent = nullptr);

    bool use24Hour() const { return m_use24Hour; }
    void setUse24Hour(bool value);
    bool showSeconds() const { return m_showSeconds; }
    void setShowSeconds(bool value);
    bool analogClock() const { return m_analogClock; }
    void setAnalogClock(bool value);
    QString themeMode() const { return m_themeMode; }
    void setThemeMode(const QString &value);
    QString accent() const { return m_accent; }
    void setAccent(const QString &value);
    bool useSystemAccent() const { return m_useSystemAccent; }
    void setUseSystemAccent(bool value);
    QColor systemAccent() const { return m_systemAccent; }
    QColor effectiveAccent() const;
    int defaultSnooze() const { return m_defaultSnooze; }
    void setDefaultSnooze(int value);
    int windowWidth() const { return m_windowWidth; }
    void setWindowWidth(int value);
    int windowHeight() const { return m_windowHeight; }
    void setWindowHeight(int value);
    int windowX() const { return m_windowX; }
    void setWindowX(int value);
    int windowY() const { return m_windowY; }
    void setWindowY(int value);
    bool systemDark() const;

    Q_INVOKABLE void reloadSystemAccent();

signals:
    void use24HourChanged();
    void showSecondsChanged();
    void analogClockChanged();
    void themeModeChanged();
    void accentChanged();
    void useSystemAccentChanged();
    void systemAccentChanged();
    void effectiveAccentChanged();
    void defaultSnoozeChanged();
    void windowGeometryChanged();
    void systemDarkChanged();

private:
    void persist(const QString &key, const QVariant &value);
    void detectSystemTheme();
    static QColor parseKdeColor(const QString &value);

    QSettings m_store;
    bool m_use24Hour = true;
    bool m_showSeconds = true;
    bool m_analogClock = false;
    QString m_themeMode = QStringLiteral("dark");
    QString m_accent = QStringLiteral("#D0BCFF");
    bool m_useSystemAccent = false;
    QColor m_systemAccent = QColor(QStringLiteral("#5775B3"));
    int m_defaultSnooze = 10;
    int m_windowWidth = 1180;
    int m_windowHeight = 780;
    int m_windowX = -1;
    int m_windowY = -1;
    bool m_systemDark = true;
};
