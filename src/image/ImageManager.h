/*
 * AuraBoard — image validation and probing.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QCoreApplication>
#include <QSize>
#include <QString>
#include <QStringList>

/*!
 * Small, dependency-free validation layer in front of Qt's image plugins.
 * Probing only decodes a small preview, so importing a 100 MP photograph does
 * not stall the UI or allocate the full image twice.
 */
class ImageManager
{
    Q_DECLARE_TR_FUNCTIONS(ImageManager)
public:
    struct Probe
    {
        bool valid = false;
        QSize size;
        QString format;
        QString error;
    };

    static Probe probe(const QString &filePath);
    static QStringList nameFilters();
    static QStringList supportedSuffixes();
    static bool isSupportedFile(const QString &filePath);
};
