/*
 * AuraBoard — project metadata shared by persistence and the application.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QString>

struct BoardMeta
{
    QString name = QStringLiteral("Untitled Board");
    QString background; // empty means "follow the theme canvas colour"
    bool gridVisible = false;
    bool snapEnabled = true;
    qreal gridSize = 24.0;
};
