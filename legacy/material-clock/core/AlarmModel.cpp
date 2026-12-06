/*
 * Material Clock — alarm list model and persistence.
 * SPDX-License-Identifier: MIT
 */
#include "AlarmModel.h"
#include "Storage.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <algorithm>

AlarmModel::AlarmModel(QObject *parent)
    : QAbstractListModel(parent)
{
    load();
    sortAlarms();
    rebuildNext(m_now);

    const QString path = Storage::filePath(QStringLiteral("alarms.json"));
    m_watcher.addPath(path);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this, path]() {
        if (!m_ignoreWatch) {
            load();
            sortAlarms();
            rebuildNext(QDateTime::currentDateTime());
            emit changedExternally();
        }
        QTimer::singleShot(400, this, [this, path]() {
            if (!m_watcher.files().contains(path) && QFileInfo::exists(path))
                m_watcher.addPath(path);
        });
    });
    QTimer::singleShot(0, this, [this]() { emit countChanged(); });
}

int AlarmModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_alarms.size();
}

bool AlarmModel::hasEnabled() const
{
    for (const Alarm &alarm : m_alarms) {
        if (alarm.enabled)
            return true;
    }
    return false;
}

QHash<int, QByteArray> AlarmModel::roleNames() const
{
    return {
        {IdRole, "alarmId"},       {HourRole, "hour"},
        {MinuteRole, "minute"},    {LabelRole, "label"},
        {DaysRole, "days"},        {DaysTextRole, "daysText"},
        {EnabledRole, "enabled"},  {SoundRole, "sound"},
        {SnoozeRole, "snooze"},    {GradualRole, "gradual"},
        {SnoozedRole, "snoozed"},  {SnoozeTextRole, "snoozeText"},
        {NextTextRole, "nextText"}, {TimeTextRole, "timeText"},
    };
}

QVariantMap AlarmModel::toMap(const Alarm &alarm, const QDateTime &now)
{
    QVariantMap map;
    map.insert(QStringLiteral("id"), alarm.id);
    map.insert(QStringLiteral("hour"), alarm.hour);
    map.insert(QStringLiteral("minute"), alarm.minute);
    map.insert(QStringLiteral("label"), alarm.label);
    map.insert(QStringLiteral("days"), static_cast<int>(alarm.days));
    map.insert(QStringLiteral("daysText"), alarm.daysText());
    map.insert(QStringLiteral("enabled"), alarm.enabled);
    map.insert(QStringLiteral("sound"), alarm.sound);
    map.insert(QStringLiteral("snooze"), alarm.snoozeMinutes);
    map.insert(QStringLiteral("gradual"), alarm.gradual);
    map.insert(QStringLiteral("timeText"), alarm.timeText());
    map.insert(QStringLiteral("snoozed"), alarm.snoozed(now));
    if (alarm.snoozed(now)) {
        map.insert(QStringLiteral("snoozeText"),
                   QStringLiteral("Snoozed until %1")
                       .arg(alarm.snoozeUntil.toLocalTime().toString(QStringLiteral("HH:mm"))));
        map.insert(QStringLiteral("snoozeUntil"), alarm.snoozeUntil.toString(Qt::ISODate));
    } else {
        map.insert(QStringLiteral("snoozeText"), QString());
        map.insert(QStringLiteral("snoozeUntil"), QString());
    }
    const QDateTime next = alarm.nextOccurrence(now);
    map.insert(QStringLiteral("nextAt"), next.isValid() ? next.toString(Qt::ISODate) : QString());
    map.insert(QStringLiteral("nextText"), alarm.nextAlarmText(now));
    return map;
}

QVariant AlarmModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_alarms.size())
        return {};
    const Alarm &alarm = m_alarms.at(index.row());
    switch (role) {
    case IdRole:
        return alarm.id;
    case HourRole:
        return alarm.hour;
    case MinuteRole:
        return alarm.minute;
    case LabelRole:
        return alarm.label;
    case DaysRole:
        return static_cast<int>(alarm.days);
    case DaysTextRole:
        return alarm.daysText();
    case EnabledRole:
        return alarm.enabled;
    case SoundRole:
        return alarm.sound;
    case SnoozeRole:
        return alarm.snoozeMinutes;
    case GradualRole:
        return alarm.gradual;
    case SnoozedRole:
        return alarm.snoozed(m_now);
    case SnoozeTextRole:
        return alarm.snoozed(m_now)
                   ? QStringLiteral("Snoozed until %1")
                         .arg(alarm.snoozeUntil.toLocalTime().toString(QStringLiteral("HH:mm")))
                   : QString();
    case NextTextRole:
        return alarm.nextAlarmText(m_now);
    case TimeTextRole:
        return alarm.timeText();
    default:
        return {};
    }
}

QVariantMap AlarmModel::get(int row) const
{
    if (row < 0 || row >= m_alarms.size())
        return {};
    return toMap(m_alarms.at(row), m_now);
}

QVariantMap AlarmModel::getById(const QString &id) const
{
    const int row = indexOf(id);
    return row >= 0 ? toMap(m_alarms.at(row), m_now) : QVariantMap();
}

int AlarmModel::indexOf(const QString &id) const
{
    for (int i = 0; i < m_alarms.size(); ++i) {
        if (m_alarms.at(i).id == id)
            return i;
    }
    return -1;
}

Alarm AlarmModel::alarmById(const QString &id) const
{
    const int row = indexOf(id);
    return row >= 0 ? m_alarms.at(row) : Alarm();
}

void AlarmModel::applyMap(Alarm &alarm, const QVariantMap &data)
{
    alarm.hour = qBound(0, data.value(QStringLiteral("hour"), alarm.hour).toInt(), 23);
    alarm.minute = qBound(0, data.value(QStringLiteral("minute"), alarm.minute).toInt(), 59);
    alarm.label = data.value(QStringLiteral("label"), alarm.label).toString().trimmed();
    alarm.days = static_cast<quint8>(
        data.value(QStringLiteral("days"), static_cast<int>(alarm.days)).toInt() & 0x7f);
    alarm.enabled = data.value(QStringLiteral("enabled"), alarm.enabled).toBool();
    alarm.sound = data.value(QStringLiteral("sound"), alarm.sound).toString();
    if (alarm.sound.isEmpty())
        alarm.sound = QStringLiteral("radar");
    alarm.snoozeMinutes =
        qBound(1, data.value(QStringLiteral("snooze"), alarm.snoozeMinutes).toInt(), 60);
    alarm.gradual = data.value(QStringLiteral("gradual"), alarm.gradual).toBool();
}

QString AlarmModel::addAlarm(const QVariantMap &data)
{
    Alarm alarm;
    alarm.id = data.value(QStringLiteral("id")).toString();
    if (alarm.id.isEmpty() || indexOf(alarm.id) >= 0)
        alarm.id = Alarm::newId();
    applyMap(alarm, data);
    beginResetModel();
    m_alarms.append(alarm);
    std::sort(m_alarms.begin(), m_alarms.end(), [](const Alarm &a, const Alarm &b) {
        const int am = a.hour * 60 + a.minute;
        const int bm = b.hour * 60 + b.minute;
        if (am != bm)
            return am < bm;
        return a.id < b.id;
    });
    endResetModel();
    save();
    rebuildNext(m_now);
    emit countChanged();
    return alarm.id;
}

bool AlarmModel::updateAlarm(const QString &id, const QVariantMap &data)
{
    const int row = indexOf(id);
    if (row < 0)
        return false;
    Alarm alarm = m_alarms.at(row);
    applyMap(alarm, data);
    alarm.snoozeUntil = QDateTime();
    alarm.lastFired = QDateTime();
    beginResetModel();
    m_alarms[row] = alarm;
    std::sort(m_alarms.begin(), m_alarms.end(), [](const Alarm &a, const Alarm &b) {
        const int am = a.hour * 60 + a.minute;
        const int bm = b.hour * 60 + b.minute;
        if (am != bm)
            return am < bm;
        return a.id < b.id;
    });
    endResetModel();
    save();
    rebuildNext(m_now);
    return true;
}

bool AlarmModel::removeAlarm(const QString &id)
{
    const int row = indexOf(id);
    if (row < 0)
        return false;
    beginRemoveRows({}, row, row);
    m_alarms.removeAt(row);
    endRemoveRows();
    save();
    rebuildNext(m_now);
    emit countChanged();
    return true;
}

bool AlarmModel::setEnabled(const QString &id, bool enabled)
{
    const int row = indexOf(id);
    if (row < 0)
        return false;
    Alarm &alarm = m_alarms[row];
    if (alarm.enabled == enabled)
        return true;
    alarm.enabled = enabled;
    if (!enabled) {
        alarm.snoozeUntil = QDateTime();
        alarm.lastFired = QDateTime();
    }
    notifyRowChanged(row);
    save();
    rebuildNext(m_now);
    emit countChanged();
    return true;
}

void AlarmModel::notifyRowChanged(int row)
{
    if (row < 0 || row >= m_alarms.size())
        return;
    const QModelIndex idx = index(row);
    emit dataChanged(idx, idx);
}

void AlarmModel::refresh(const QDateTime &now)
{
    const bool minuteChanged = !m_now.isValid() || m_now.date() != now.date()
                               || m_now.time().hour() != now.time().hour()
                               || m_now.time().minute() != now.time().minute();
    m_now = now;
    if (minuteChanged && !m_alarms.isEmpty()) {
        emit dataChanged(index(0), index(m_alarms.size() - 1),
                         {SnoozedRole, SnoozeTextRole, NextTextRole});
    }
    rebuildNext(now);
}

void AlarmModel::rebuildNext(const QDateTime &now)
{
    m_now = now;
    QVariantMap best;
    QDateTime bestAt;
    for (const Alarm &alarm : m_alarms) {
        if (!alarm.enabled)
            continue;
        const QDateTime next = alarm.nextOccurrence(now);
        if (!next.isValid())
            continue;
        if (!bestAt.isValid() || next < bestAt) {
            bestAt = next;
            best = toMap(alarm, now);
            best.insert(QStringLiteral("at"), next.toString(Qt::ISODate));
            best.insert(QStringLiteral("atMs"), next.toMSecsSinceEpoch());
        }
    }
    const QString signature =
        best.isEmpty() ? QString()
                       : best.value(QStringLiteral("id")).toString() + best.value(QStringLiteral("at")).toString()
                             + best.value(QStringLiteral("nextText")).toString();
    if (signature != m_nextSignature) {
        m_nextSignature = signature;
        m_nextAlarm = best;
        emit nextAlarmChanged();
    }
}

void AlarmModel::markFired(const QString &id, const QDateTime &occurrence)
{
    const int row = indexOf(id);
    if (row < 0)
        return;
    m_alarms[row].lastFired = occurrence;
    notifyRowChanged(row);
    save();
    rebuildNext(m_now);
}

void AlarmModel::snooze(const QString &id, int minutes, const QDateTime &now)
{
    const int row = indexOf(id);
    if (row < 0)
        return;
    Alarm &alarm = m_alarms[row];
    alarm.snoozeUntil = now.addSecs(qBound(1, minutes, 60) * 60);
    alarm.lastFired = now;
    notifyRowChanged(row);
    save();
    rebuildNext(now);
}

void AlarmModel::dismiss(const QString &id, const QDateTime &now)
{
    const int row = indexOf(id);
    if (row < 0)
        return;
    Alarm &alarm = m_alarms[row];
    alarm.snoozeUntil = QDateTime();
    alarm.lastFired = now;
    if (alarm.days == 0)
        alarm.enabled = false;
    notifyRowChanged(row);
    save();
    rebuildNext(now);
    emit countChanged();
}

void AlarmModel::reload()
{
    load();
    sortAlarms();
    rebuildNext(QDateTime::currentDateTime());
    emit countChanged();
}

void AlarmModel::load()
{
    beginResetModel();
    m_alarms.clear();
    const QJsonDocument doc = Storage::readJson(QStringLiteral("alarms.json"));
    if (doc.isObject()) {
        const QJsonArray array = doc.object().value(QStringLiteral("alarms")).toArray();
        for (const QJsonValue &value : array) {
            if (value.isObject())
                m_alarms.append(Alarm::fromJson(value.toObject()));
        }
    }
    endResetModel();
    emit countChanged();
}

void AlarmModel::save()
{
    QJsonArray array;
    for (const Alarm &alarm : std::as_const(m_alarms))
        array.append(alarm.toJson());
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("alarms"), array);
    m_ignoreWatch = true;
    Storage::writeJson(QStringLiteral("alarms.json"), QJsonDocument(root));
    const QString path = Storage::filePath(QStringLiteral("alarms.json"));
    QTimer::singleShot(700, this, [this, path]() {
        m_ignoreWatch = false;
        if (!m_watcher.files().contains(path) && QFileInfo::exists(path))
            m_watcher.addPath(path);
    });
}

void AlarmModel::sortAlarms()
{
    std::sort(m_alarms.begin(), m_alarms.end(), [](const Alarm &a, const Alarm &b) {
        const int am = a.hour * 60 + a.minute;
        const int bm = b.hour * 60 + b.minute;
        if (am != bm)
            return am < bm;
        return a.id < b.id;
    });
}
