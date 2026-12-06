/*
 * AuraBoard — .auraboard project serialization.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "project/ProjectData.h"

#include <QCoreApplication>
#include <QString>

class CanvasModel;

/*!
 * Reads and writes versioned JSON board documents.  Imported images are copied
 * into a companion `<board>.assets/` directory and referenced by relative path
 * so that a board folder can be moved or archived as a unit.
 */
class ProjectManager
{
    Q_DECLARE_TR_FUNCTIONS(ProjectManager)
public:
    static constexpr int kSchemaVersion = 1;

    ProjectManager() = default;

    bool save(const QString &filePath, CanvasModel &model, const BoardMeta &meta,
              QString *error = nullptr) const;

    bool load(const QString &filePath, CanvasModel &model, BoardMeta *meta,
              QString *error = nullptr) const;

    static QString assetsDirectoryName(const QString &filePath);
    static QString assetPathForImage(const QString &sourceFile, const QString &itemId);
};
