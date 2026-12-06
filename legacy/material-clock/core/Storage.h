/*
 * Material Clock — local storage helpers.
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QString>

namespace Storage {

inline QString configDir()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (dir.isEmpty())
        dir = QDir::homePath() + QStringLiteral("/.config/material-clock");
    QDir().mkpath(dir);
    return dir;
}

inline QString filePath(const QString &name)
{
    return configDir() + QLatin1Char('/') + name;
}

inline QJsonDocument readJson(const QString &name)
{
    QFile file(filePath(name));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError)
        return {};
    return doc;
}

inline bool writeJson(const QString &name, const QJsonDocument &doc)
{
    QSaveFile file(filePath(name));
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(doc.toJson(QJsonDocument::Indented));
    return file.commit();
}

} // namespace Storage
