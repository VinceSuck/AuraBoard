/*
 * Material Clock — alarm data model and scheduling rules.
 * SPDX-License-Identifier: MIT
 */
#include "AlarmData.h"

#include <QJsonValue>
#include <QLocale>
#include <QUuid>

QString Alarm::newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

Alarm Alarm::fromJson(const QJsonObject &object)
{
    Alarm alarm;
    alarm.id = object.value(QStringLiteral("id")).toString();
    if (alarm.id.isEmpty())
        alarm.id = newId();
    alarm.hour = qBound(0, object.value(QStringLiteral("hour")).toInt(7), 23);
    alarm.minute = qBound(0, object.value(QStringLiteral("minute")).toInt(0), 59);
    alarm.label = object.value(QStringLiteral("label")).toString();
    alarm.days = static_cast<quint8>(object.value(QStringLiteral("days")).toInt(0) & 0x7f);
    alarm.enabled = object.value(QStringLiteral("enabled")).toBool(true);
    alarm.sound = object.value(QStringLiteral("sound")).toString(QStringLiteral("radar"));
    alarm.snoozeMinutes = qBound(1, object.value(QStringLiteral("snooze")).toInt(10), 60);
    alarm.gradual = object.value(QStringLiteral("gradual")).toBool(true);

    const QString snooze = object.value(QStringLiteral("snoozeUntil")).toString();
    if (!snooze.isEmpty())
        alarm.snoozeUntil = QDateTime::fromString(snooze, Qt::ISODate);
    const QString fired = object.value(QStringLiteral("lastFired")).toString();
    if (!fired.isEmpty())
        alarm.lastFired = QDateTime::fromString(fired, Qt::ISODate);
    return alarm;
}

QJsonObject Alarm::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), id);
    object.insert(QStringLiteral("hour"), hour);
    object.insert(QStringLiteral("minute"), minute);
    object.insert(QStringLiteral("label"), label);
    object.insert(QStringLiteral("days"), static_cast<int>(days));
    object.insert(QStringLiteral("enabled"), enabled);
    object.insert(QStringLiteral("sound"), sound);
    object.insert(QStringLiteral("snooze"), snoozeMinutes);
    object.insert(QStringLiteral("gradual"), gradual);
    if (snoozeUntil.isValid())
        object.insert(QStringLiteral("snoozeUntil"), snoozeUntil.toString(Qt::ISODate));
    if (lastFired.isValid())
        object.insert(QStringLiteral("lastFired"), lastFired.toString(Qt::ISODate));
    return object;
}

QString Alarm::timeText() const
{
    return QStringLiteral("%1:%2")
        .arg(hour, 2, 10, QLatin1Char('0'))
        .arg(minute, 2, 10, QLatin1Char('0'));
}

QStringList Alarm::weekdayNames()
{
    return {QStringLiteral("Mon"), QStringLiteral("Tue"), QStringLiteral("Wed"),
            QStringLiteral("Thu"), QStringLiteral("Fri"), QStringLiteral("Sat"),
            QStringLiteral("Sun")};
}

QString Alarm::weekdaySummary(quint8 days)
{
    if (days == 0)
        return QStringLiteral("Once");
    if (days == 0x1f)
        return QStringLiteral("Weekdays");
    if (days == 0x60)
        return QStringLiteral("Weekends");
    if (days == 0x7f)
        return QStringLiteral("Every day");
    const QStringList names = weekdayNames();
    QStringList parts;
    for (int i = 0; i < 7; ++i) {
        if (days & (1u << i))
            parts.append(names.at(i));
    }
    return parts.join(QStringLiteral(", "));
}

QString Alarm::daysText() const
{
    return weekdaySummary(days);
}

static QDateTime alarmMoment(const QDate &date, int hour, int minute)
{
    const QTime time(hour, minute);
    QDateTime moment(date, time, QTimeZone::systemTimeZone());
    if (!moment.isValid()) {
        // A daylight-saving spring-forward gap: move to the next full hour.
        moment = QDateTime(date, QTime(qMin(23, hour + 1), minute),
                           QTimeZone::systemTimeZone());
    }
    if (!moment.isValid())
        moment = QDateTime(date, time);
    return moment;
}

QDateTime Alarm::mostRecentOccurrence(const QDateTime &now) const
{
    if (snoozeUntil.isValid() && now >= snoozeUntil
        && (!lastFired.isValid() || lastFired < snoozeUntil)) {
        return snoozeUntil;
    }

    const QDate today = now.date();
    QDateTime best;
    for (int back = 0; back <= 8; ++back) {
        const QDate date = today.addDays(-back);
        const int weekdayBit = date.dayOfWeek() - 1;
        if (days != 0 && !(days & (1u << weekdayBit)))
            continue;
        const QDateTime candidate = alarmMoment(date, hour, minute);
        if (!candidate.isValid() || candidate > now)
            continue;
        if (!best.isValid() || candidate > best)
            best = candidate;
        if (back == 0)
            break;
    }
    return best;
}

QDateTime Alarm::nextOccurrence(const QDateTime &now) const
{
    if (snoozeUntil.isValid() && snoozeUntil > now)
        return snoozeUntil;

    QDateTime best;
    for (int ahead = 0; ahead <= 8; ++ahead) {
        const QDate date = now.date().addDays(ahead);
        const int weekdayBit = date.dayOfWeek() - 1;
        if (days != 0 && !(days & (1u << weekdayBit)))
            continue;
        const QDateTime candidate = alarmMoment(date, hour, minute);
        if (!candidate.isValid() || candidate <= now)
            continue;
        if (!best.isValid() || candidate < best)
            best = candidate;
        break;
    }
    if (!best.isValid() && days == 0) {
        const QDateTime tomorrow = alarmMoment(now.date().addDays(1), hour, minute);
        if (tomorrow.isValid())
            best = tomorrow;
    }
    return best;
}

bool Alarm::dueAt(const QDateTime &now) const
{
    if (!enabled)
        return false;

    if (snoozeUntil.isValid()) {
        const qint64 seconds = snoozeUntil.secsTo(now);
        if (seconds >= 0 && seconds < 60
            && (!lastFired.isValid() || lastFired < snoozeUntil)) {
            return true;
        }
        if (snoozeUntil > now)
            return false;
    }

    const QDateTime occurrence = mostRecentOccurrence(now);
    if (!occurrence.isValid())
        return false;
    const qint64 seconds = occurrence.secsTo(now);
    if (seconds < 0 || seconds >= 60)
        return false;
    if (lastFired.isValid() && lastFired >= occurrence)
        return false;
    return true;
}

bool Alarm::snoozed(const QDateTime &now) const
{
    return snoozeUntil.isValid() && snoozeUntil > now;
}

QString Alarm::nextAlarmText(const QDateTime &now) const
{
    const QDateTime next = nextOccurrence(now);
    if (!next.isValid())
        return QStringLiteral("Not scheduled");
    if (snoozeUntil.isValid() && snoozeUntil > now) {
        const qint64 minutes = qMax<qint64>(1, now.secsTo(snoozeUntil) / 60 + 1);
        return QStringLiteral("Snoozed · %1 min").arg(minutes);
    }
    qint64 seconds = qMax<qint64>(0, now.secsTo(next));
    const qint64 hours = seconds / 3600;
    seconds %= 3600;
    const qint64 minutes = seconds / 60;
    if (hours > 0)
        return QStringLiteral("in %1 h %2 min").arg(hours).arg(minutes);
    if (minutes > 0)
        return QStringLiteral("in %1 min").arg(minutes);
    return QStringLiteral("in less than a minute");
}
