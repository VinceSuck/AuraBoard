/*
 * Material Clock — alarm data model and scheduling rules.
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <QDate>
#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QTime>
#include <QTimeZone>

struct Alarm {
    QString id;
    int hour = 7;
    int minute = 0;
    QString label;
    quint8 days = 0; // bit 0 = Monday … bit 6 = Sunday. 0 = one time.
    bool enabled = true;
    QString sound = QStringLiteral("radar");
    int snoozeMinutes = 10;
    bool gradual = true;
    QDateTime snoozeUntil;
    QDateTime lastFired;

    static QString newId();
    static Alarm fromJson(const QJsonObject &object);
    QJsonObject toJson() const;

    QString timeText() const;
    QString daysText() const;
    QString nextAlarmText(const QDateTime &now) const;

    QDateTime mostRecentOccurrence(const QDateTime &now) const;
    QDateTime nextOccurrence(const QDateTime &now) const;
    bool dueAt(const QDateTime &now) const;
    bool snoozed(const QDateTime &now) const;

    static QStringList weekdayNames();
    static QString weekdaySummary(quint8 days);
};
