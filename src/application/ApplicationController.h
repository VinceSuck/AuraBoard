/*
 * AuraBoard — application orchestration and project lifecycle.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "project/ProjectData.h"

#include <QObject>
#include <QPointF>
#include <QSize>
#include <QStringList>
#include <QVariantList>

class CanvasModel;
class ExportManager;
class SettingsManager;
class ThemeController;
class UndoManager;

class ApplicationController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString boardName READ boardName WRITE setBoardName NOTIFY boardNameChanged)
    Q_PROPERTY(QString boardBackground READ boardBackground WRITE setBoardBackground
                   NOTIFY boardBackgroundChanged)
    Q_PROPERTY(QString currentFilePath READ currentFilePath NOTIFY currentFilePathChanged)
    Q_PROPERTY(QString currentFileName READ currentFileName NOTIFY currentFilePathChanged)
    Q_PROPERTY(bool hasFilePath READ hasFilePath NOTIFY currentFilePathChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY dirtyChanged)
    Q_PROPERTY(QString windowTitle READ windowTitle NOTIFY windowTitleChanged)
    Q_PROPERTY(bool exportBusy READ exportBusy NOTIFY exportBusyChanged)
    Q_PROPERTY(QStringList fontFamilies READ fontFamilies CONSTANT)
    Q_PROPERTY(QStringList imageNameFilters READ imageNameFilters CONSTANT)

public:
    ApplicationController(SettingsManager *settings, ThemeController *theme,
                          CanvasModel *model, UndoManager *undo,
                          ExportManager *exporter, QObject *parent = nullptr);

    QString boardName() const { return m_meta.name; }
    QString boardBackground() const { return m_meta.background; }
    QString currentFilePath() const { return m_filePath; }
    QString currentFileName() const;
    bool hasFilePath() const { return !m_filePath.isEmpty(); }
    bool dirty() const;
    QString windowTitle() const;
    bool exportBusy() const;
    QStringList fontFamilies() const { return m_fontFamilies; }
    QStringList imageNameFilters() const;

    void setInitialFile(const QString &path) { m_initialFile = path; }

    Q_INVOKABLE void openInitialProject();
    Q_INVOKABLE void newBoard();
    Q_INVOKABLE bool openFile(const QString &path);
    Q_INVOKABLE bool save();
    Q_INVOKABLE bool saveAs(const QString &path);

    Q_INVOKABLE void setBoardBackground(const QString &colour);
    void setBoardName(const QString &name);

    Q_INVOKABLE int importFiles(const QVariantList &urls, qreal worldX, qreal worldY);
    Q_INVOKABLE QString suggestedExportPath(const QString &format) const;
    Q_INVOKABLE QSize exportPixelSize(qreal scale) const;
    Q_INVOKABLE void exportBoard(const QString &path, const QString &format,
                                 qreal scale, bool includeBackground, int quality);

signals:
    void boardNameChanged();
    void boardBackgroundChanged();
    void currentFilePathChanged();
    void dirtyChanged();
    void windowTitleChanged();
    void exportBusyChanged();
    void toast(const QString &message, bool error);
    void errorOccurred(const QString &title, const QString &message);
    void exportFinished(const QString &path, const QSize &size);
    void exportFailed(const QString &message);

private:
    bool doSave(const QString &path);
    void updateDirty();
    void applyLoadedMeta();
    QPointF viewportCentreFallback() const;
    QString normaliseProjectPath(const QString &path) const;

    SettingsManager *m_settings = nullptr;
    ThemeController *m_theme = nullptr;
    CanvasModel *m_model = nullptr;
    UndoManager *m_undo = nullptr;
    ExportManager *m_exporter = nullptr;

    BoardMeta m_meta;
    QString m_filePath;
    QString m_initialFile;
    bool m_metaDirty = false;
    bool m_lastDirty = false;
    QStringList m_fontFamilies;
};
