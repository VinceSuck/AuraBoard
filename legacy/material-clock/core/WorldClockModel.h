/*
 * Material Clock — world clock list.
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QTimeZone>
#include <QVariantList>
#include <QVector>

class WorldClockModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QVariantList cityCatalog READ cityCatalog CONSTANT)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        CityRole,
        RegionRole,
        TimezoneRole,
        Time24Role,
        Time12Role,
        PeriodRole,
        DateTextRole,
        OffsetTextRole,
        AbbreviationRole,
        DayDiffRole,
        IsDayRole
    };

    struct Entry {
        QString id;
        QString city;
        QString region;
        QTimeZone zone;
    };

    explicit WorldClockModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return m_entries.size(); }
    QVariantList cityCatalog() const;

    Q_INVOKABLE bool addWorldClock(const QString &timezoneId, const QString &city,
                                   const QString &region = {});
    Q_INVOKABLE bool removeWorldClock(const QString &id);
    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE void refresh(const QDateTime &now);

signals:
    void countChanged();

private:
    void load();
    void save();
    QVariantMap toMap(const Entry &entry, const QDateTime &now) const;

    QVector<Entry> m_entries;
    QDateTime m_now = QDateTime::currentDateTime();
};
