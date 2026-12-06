/*
 * Material Clock — world clock list.
 * SPDX-License-Identifier: MIT
 */
#include "WorldClockModel.h"
#include "Storage.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>
#include <algorithm>

namespace {

struct CityDefinition {
    const char *timezone;
    const char *city;
    const char *region;
};

const CityDefinition kCities[] = {
    {"Europe/Amsterdam", "Amsterdam", "Netherlands"},
    {"Europe/Athens", "Athens", "Greece"},
    {"Europe/Berlin", "Berlin", "Germany"},
    {"Europe/Brussels", "Brussels", "Belgium"},
    {"Europe/Bucharest", "Bucharest", "Romania"},
    {"Europe/Budapest", "Budapest", "Hungary"},
    {"Europe/Copenhagen", "Copenhagen", "Denmark"},
    {"Europe/Dublin", "Dublin", "Ireland"},
    {"Europe/Helsinki", "Helsinki", "Finland"},
    {"Europe/Istanbul", "Istanbul", "Türkiye"},
    {"Europe/Kyiv", "Kyiv", "Ukraine"},
    {"Europe/Lisbon", "Lisbon", "Portugal"},
    {"Europe/London", "London", "United Kingdom"},
    {"Europe/Madrid", "Madrid", "Spain"},
    {"Europe/Moscow", "Moscow", "Russia"},
    {"Europe/Oslo", "Oslo", "Norway"},
    {"Europe/Paris", "Paris", "France"},
    {"Europe/Prague", "Prague", "Czechia"},
    {"Atlantic/Reykjavik", "Reykjavík", "Iceland"},
    {"Europe/Rome", "Rome", "Italy"},
    {"Europe/Stockholm", "Stockholm", "Sweden"},
    {"Europe/Vienna", "Vienna", "Austria"},
    {"Europe/Warsaw", "Warsaw", "Poland"},
    {"Europe/Zurich", "Zurich", "Switzerland"},
    {"America/New_York", "New York", "United States"},
    {"America/Chicago", "Chicago", "United States"},
    {"America/Denver", "Denver", "United States"},
    {"America/Los_Angeles", "Los Angeles", "United States"},
    {"America/Anchorage", "Anchorage", "United States"},
    {"Pacific/Honolulu", "Honolulu", "United States"},
    {"America/Toronto", "Toronto", "Canada"},
    {"America/Vancouver", "Vancouver", "Canada"},
    {"America/Mexico_City", "Mexico City", "Mexico"},
    {"America/Sao_Paulo", "São Paulo", "Brazil"},
    {"America/Argentina/Buenos_Aires", "Buenos Aires", "Argentina"},
    {"America/Lima", "Lima", "Peru"},
    {"America/Bogota", "Bogotá", "Colombia"},
    {"America/Santiago", "Santiago", "Chile"},
    {"Africa/Cairo", "Cairo", "Egypt"},
    {"Africa/Johannesburg", "Johannesburg", "South Africa"},
    {"Africa/Lagos", "Lagos", "Nigeria"},
    {"Africa/Nairobi", "Nairobi", "Kenya"},
    {"Africa/Casablanca", "Casablanca", "Morocco"},
    {"Asia/Dubai", "Dubai", "United Arab Emirates"},
    {"Asia/Riyadh", "Riyadh", "Saudi Arabia"},
    {"Asia/Jerusalem", "Tel Aviv", "Israel"},
    {"Asia/Tehran", "Tehran", "Iran"},
    {"Asia/Karachi", "Karachi", "Pakistan"},
    {"Asia/Kolkata", "Mumbai", "India"},
    {"Asia/Kolkata", "New Delhi", "India"},
    {"Asia/Kolkata", "Bengaluru", "India"},
    {"Asia/Dhaka", "Dhaka", "Bangladesh"},
    {"Asia/Bangkok", "Bangkok", "Thailand"},
    {"Asia/Jakarta", "Jakarta", "Indonesia"},
    {"Asia/Singapore", "Singapore", "Singapore"},
    {"Asia/Hong_Kong", "Hong Kong", "Hong Kong"},
    {"Asia/Shanghai", "Shanghai", "China"},
    {"Asia/Shanghai", "Beijing", "China"},
    {"Asia/Taipei", "Taipei", "Taiwan"},
    {"Asia/Seoul", "Seoul", "South Korea"},
    {"Asia/Tokyo", "Tokyo", "Japan"},
    {"Asia/Tokyo", "Osaka", "Japan"},
    {"Asia/Manila", "Manila", "Philippines"},
    {"Asia/Kuala_Lumpur", "Kuala Lumpur", "Malaysia"},
    {"Australia/Sydney", "Sydney", "Australia"},
    {"Australia/Melbourne", "Melbourne", "Australia"},
    {"Australia/Brisbane", "Brisbane", "Australia"},
    {"Australia/Perth", "Perth", "Australia"},
    {"Australia/Adelaide", "Adelaide", "Australia"},
    {"Pacific/Auckland", "Auckland", "New Zealand"},
    {"Pacific/Fiji", "Suva", "Fiji"},
};

QString offsetText(const QTimeZone &zone, const QDateTime &now)
{
    const int totalSeconds = zone.offsetFromUtc(now);
    const int sign = totalSeconds < 0 ? -1 : 1;
    const int absolute = qAbs(totalSeconds);
    const int hours = absolute / 3600;
    const int minutes = (absolute % 3600) / 60;
    if (minutes == 0)
        return QStringLiteral("GMT%1%2")
            .arg(sign < 0 ? QStringLiteral("−") : QStringLiteral("+"))
            .arg(hours);
    return QStringLiteral("GMT%1%2:%3")
        .arg(sign < 0 ? QStringLiteral("−") : QStringLiteral("+"))
        .arg(hours)
        .arg(minutes, 2, 10, QLatin1Char('0'));
}

QString dateRelative(const QDate &local, const QDate &remote)
{
    const qint64 diff = local.daysTo(remote);
    if (diff == 0)
        return QStringLiteral("Today");
    if (diff == 1)
        return QStringLiteral("Tomorrow");
    if (diff == -1)
        return QStringLiteral("Yesterday");
    if (diff > 1)
        return QStringLiteral("+%1 days").arg(diff);
    return QStringLiteral("%1 days").arg(diff);
}

} // namespace

WorldClockModel::WorldClockModel(QObject *parent)
    : QAbstractListModel(parent)
{
    const bool firstRun = !QFileInfo::exists(Storage::filePath(QStringLiteral("worldclocks.json")));
    load();
    if (firstRun) {
        addWorldClock(QStringLiteral("Asia/Tokyo"), QStringLiteral("Tokyo"), QStringLiteral("Japan"));
        addWorldClock(QStringLiteral("Europe/London"), QStringLiteral("London"),
                      QStringLiteral("United Kingdom"));
        addWorldClock(QStringLiteral("America/New_York"), QStringLiteral("New York"),
                      QStringLiteral("United States"));
    }
}

int WorldClockModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QHash<int, QByteArray> WorldClockModel::roleNames() const
{
    return {
        {IdRole, "clockId"},          {CityRole, "city"},
        {RegionRole, "region"},       {TimezoneRole, "timezone"},
        {Time24Role, "time24"},       {Time12Role, "time12"},
        {PeriodRole, "period"},       {DateTextRole, "dateText"},
        {OffsetTextRole, "offsetText"}, {AbbreviationRole, "abbreviation"},
        {DayDiffRole, "dayDiff"},     {IsDayRole, "isDay"},
    };
}

QVariantMap WorldClockModel::toMap(const Entry &entry, const QDateTime &now) const
{
    const QDateTime localNow = now.toLocalTime();
    const QDateTime remote = now.toTimeZone(entry.zone);
    const int hour = remote.time().hour();
    const int hour12 = hour % 12 == 0 ? 12 : hour % 12;
    QVariantMap map;
    map.insert(QStringLiteral("id"), entry.id);
    map.insert(QStringLiteral("city"), entry.city);
    map.insert(QStringLiteral("region"), entry.region);
    map.insert(QStringLiteral("timezone"), entry.zone.id());
    map.insert(QStringLiteral("time24"),
               QStringLiteral("%1:%2")
                   .arg(hour, 2, 10, QLatin1Char('0'))
                   .arg(remote.time().minute(), 2, 10, QLatin1Char('0')));
    map.insert(QStringLiteral("time12"),
               QStringLiteral("%1:%2")
                   .arg(hour12)
                   .arg(remote.time().minute(), 2, 10, QLatin1Char('0')));
    map.insert(QStringLiteral("period"), hour < 12 ? QStringLiteral("AM") : QStringLiteral("PM"));
    map.insert(QStringLiteral("dateText"), dateRelative(localNow.date(), remote.date()));
    map.insert(QStringLiteral("offsetText"), offsetText(entry.zone, now));
    map.insert(QStringLiteral("abbreviation"), entry.zone.abbreviation(now));
    map.insert(QStringLiteral("dayDiff"), localNow.date().daysTo(remote.date()));
    map.insert(QStringLiteral("isDay"), hour >= 6 && hour < 19);
    return map;
}

QVariant WorldClockModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return {};
    const Entry &entry = m_entries.at(index.row());
    const QDateTime localNow = m_now.toLocalTime();
    const QDateTime remote = m_now.toTimeZone(entry.zone);
    switch (role) {
    case IdRole:
        return entry.id;
    case CityRole:
        return entry.city;
    case RegionRole:
        return entry.region;
    case TimezoneRole:
        return entry.zone.id();
    case Time24Role:
        return remote.time().toString(QStringLiteral("HH:mm"));
    case Time12Role: {
        const int hour = remote.time().hour();
        return QStringLiteral("%1:%2")
            .arg(hour % 12 == 0 ? 12 : hour % 12)
            .arg(remote.time().minute(), 2, 10, QLatin1Char('0'));
    }
    case PeriodRole:
        return remote.time().hour() < 12 ? QStringLiteral("AM") : QStringLiteral("PM");
    case DateTextRole:
        return dateRelative(localNow.date(), remote.date());
    case OffsetTextRole:
        return offsetText(entry.zone, m_now);
    case AbbreviationRole:
        return entry.zone.abbreviation(m_now);
    case DayDiffRole:
        return localNow.date().daysTo(remote.date());
    case IsDayRole:
        return remote.time().hour() >= 6 && remote.time().hour() < 19;
    default:
        return {};
    }
}

QVariantList WorldClockModel::cityCatalog() const
{
    QVariantList result;
    for (const CityDefinition &city : kCities) {
        QVariantMap map;
        map.insert(QStringLiteral("timezone"), QString::fromUtf8(city.timezone));
        map.insert(QStringLiteral("city"), QString::fromUtf8(city.city));
        map.insert(QStringLiteral("region"), QString::fromUtf8(city.region));
        result.append(map);
    }
    return result;
}

QVariantMap WorldClockModel::get(int row) const
{
    if (row < 0 || row >= m_entries.size())
        return {};
    return toMap(m_entries.at(row), m_now);
}

bool WorldClockModel::addWorldClock(const QString &timezoneId, const QString &city,
                                    const QString &region)
{
    QTimeZone zone(timezoneId.toUtf8());
    if (!zone.isValid())
        return false;
    Entry entry;
    entry.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    entry.zone = zone;
    entry.city = city.isEmpty() ? timezoneId.section(QLatin1Char('/'), -1).replace(QLatin1Char('_'), QLatin1Char(' ')) : city;
    entry.region = region;
    beginInsertRows({}, m_entries.size(), m_entries.size());
    m_entries.append(entry);
    endInsertRows();
    save();
    emit countChanged();
    return true;
}

bool WorldClockModel::removeWorldClock(const QString &id)
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).id == id) {
            beginRemoveRows({}, i, i);
            m_entries.removeAt(i);
            endRemoveRows();
            save();
            emit countChanged();
            return true;
        }
    }
    return false;
}

void WorldClockModel::refresh(const QDateTime &now)
{
    m_now = now;
    if (!m_entries.isEmpty())
        emit dataChanged(index(0), index(m_entries.size() - 1));
}

void WorldClockModel::load()
{
    beginResetModel();
    m_entries.clear();
    const QJsonDocument doc = Storage::readJson(QStringLiteral("worldclocks.json"));
    if (doc.isObject()) {
        const QJsonArray array = doc.object().value(QStringLiteral("clocks")).toArray();
        for (const QJsonValue &value : array) {
            if (!value.isObject())
                continue;
            const QJsonObject object = value.toObject();
            Entry entry;
            entry.id = object.value(QStringLiteral("id")).toString();
            if (entry.id.isEmpty())
                entry.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            entry.city = object.value(QStringLiteral("city")).toString();
            entry.region = object.value(QStringLiteral("region")).toString();
            entry.zone = QTimeZone(object.value(QStringLiteral("timezone")).toString().toUtf8());
            if (!entry.zone.isValid())
                continue;
            m_entries.append(entry);
        }
    }
    endResetModel();
    emit countChanged();
}

void WorldClockModel::save()
{
    QJsonArray array;
    for (const Entry &entry : std::as_const(m_entries)) {
        QJsonObject object;
        object.insert(QStringLiteral("id"), entry.id);
        object.insert(QStringLiteral("city"), entry.city);
        object.insert(QStringLiteral("region"), entry.region);
        object.insert(QStringLiteral("timezone"), entry.zone.id());
        array.append(object);
    }
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("clocks"), array);
    Storage::writeJson(QStringLiteral("worldclocks.json"), QJsonDocument(root));
}
