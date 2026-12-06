/*
 * Material Clock — alarm list model and persistence.
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "AlarmData.h"

#include <QAbstractListModel>
#include <QDateTime>
#include <QFileSystemWatcher>
#include <QVector>

class AlarmModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QVariantMap nextAlarm READ nextAlarm NOTIFY nextAlarmChanged)
    Q_PROPERTY(bool hasEnabled READ hasEnabled NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        HourRole,
        MinuteRole,
        LabelRole,
        DaysRole,
        DaysTextRole,
        EnabledRole,
        SoundRole,
        SnoozeRole,
        GradualRole,
        SnoozedRole,
        SnoozeTextRole,
        NextTextRole,
        TimeTextRole
    };
    Q_ENUM(Roles)

    explicit AlarmModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return m_alarms.size(); }
    bool hasEnabled() const;
    QVariantMap nextAlarm() const { return m_nextAlarm; }

    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE QVariantMap getById(const QString &id) const;
    Q_INVOKABLE QString addAlarm(const QVariantMap &data);
    Q_INVOKABLE bool updateAlarm(const QString &id, const QVariantMap &data);
    Q_INVOKABLE bool removeAlarm(const QString &id);
    Q_INVOKABLE bool setEnabled(const QString &id, bool enabled);
    Q_INVOKABLE int indexOf(const QString &id) const;
    Q_INVOKABLE void refresh(const QDateTime &now);
    Q_INVOKABLE void snooze(const QString &id, int minutes, const QDateTime &now);
    Q_INVOKABLE void dismiss(const QString &id, const QDateTime &now);
    Q_INVOKABLE void markFired(const QString &id, const QDateTime &occurrence);
    Q_INVOKABLE void reload();

    QVector<Alarm> alarms() const { return m_alarms; }
    Alarm alarmById(const QString &id) const;

signals:
    void countChanged();
    void nextAlarmChanged();
    void changedExternally();

private:
    void load();
    void save();
    void rebuildNext(const QDateTime &now);
    void sortAlarms();
    void notifyRowChanged(int row);
    static QVariantMap toMap(const Alarm &alarm, const QDateTime &now);
    static void applyMap(Alarm &alarm, const QVariantMap &data);

    QVector<Alarm> m_alarms;
    QDateTime m_now = QDateTime::currentDateTime();
    QVariantMap m_nextAlarm;
    QFileSystemWatcher m_watcher;
    bool m_ignoreWatch = false;
    QString m_nextSignature;
};
