/*
 * AuraBoard — persistent application preferences (QSettings/XDG).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QObject>
#include <QSettings>
#include <QStringList>

class SettingsManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString themeMode READ themeMode WRITE setThemeMode NOTIFY themeModeChanged)
    Q_PROPERTY(bool gridVisible READ gridVisible WRITE setGridVisible NOTIFY gridVisibleChanged)
    Q_PROPERTY(bool snapEnabled READ snapEnabled WRITE setSnapEnabled NOTIFY snapEnabledChanged)
    Q_PROPERTY(qreal gridSize READ gridSize WRITE setGridSize NOTIFY gridSizeChanged)
    Q_PROPERTY(bool showInspector READ showInspector WRITE setShowInspector NOTIFY showInspectorChanged)
    Q_PROPERTY(int windowWidth READ windowWidth WRITE setWindowWidth NOTIFY windowWidthChanged)
    Q_PROPERTY(int windowHeight READ windowHeight WRITE setWindowHeight NOTIFY windowHeightChanged)
    Q_PROPERTY(int exportScale READ exportScale WRITE setExportScale NOTIFY exportScaleChanged)
    Q_PROPERTY(bool exportBackground READ exportBackground WRITE setExportBackground NOTIFY exportBackgroundChanged)
    Q_PROPERTY(int jpegQuality READ jpegQuality WRITE setJpegQuality NOTIFY jpegQualityChanged)
    Q_PROPERTY(QString lastProjectDir READ lastProjectDir WRITE setLastProjectDir NOTIFY lastProjectDirChanged)
    Q_PROPERTY(QString lastImageDir READ lastImageDir WRITE setLastImageDir NOTIFY lastImageDirChanged)
    Q_PROPERTY(QString lastExportDir READ lastExportDir WRITE setLastExportDir NOTIFY lastExportDirChanged)
    Q_PROPERTY(QStringList recentFiles READ recentFiles NOTIFY recentFilesChanged)

public:
    explicit SettingsManager(QObject *parent = nullptr);

    QString themeMode() const { return m_themeMode; }
    bool gridVisible() const { return m_gridVisible; }
    bool snapEnabled() const { return m_snapEnabled; }
    qreal gridSize() const { return m_gridSize; }
    bool showInspector() const { return m_showInspector; }
    int windowWidth() const { return m_windowWidth; }
    int windowHeight() const { return m_windowHeight; }
    int exportScale() const { return m_exportScale; }
    bool exportBackground() const { return m_exportBackground; }
    int jpegQuality() const { return m_jpegQuality; }
    QString lastProjectDir() const { return m_lastProjectDir; }
    QString lastImageDir() const { return m_lastImageDir; }
    QString lastExportDir() const { return m_lastExportDir; }
    QStringList recentFiles() const { return m_recentFiles; }

    void setThemeMode(const QString &mode);
    void setGridVisible(bool visible);
    void setSnapEnabled(bool enabled);
    void setGridSize(qreal size);
    void setShowInspector(bool visible);
    void setWindowWidth(int width);
    void setWindowHeight(int height);
    void setExportScale(int scale);
    void setExportBackground(bool enabled);
    void setJpegQuality(int quality);
    void setLastProjectDir(const QString &dir);
    void setLastImageDir(const QString &dir);
    void setLastExportDir(const QString &dir);

    Q_INVOKABLE void addRecentFile(const QString &path);
    Q_INVOKABLE void removeRecentFile(const QString &path);
    Q_INVOKABLE void clearRecentFiles();

    void saveWindowGeometry(int width, int height);

signals:
    void themeModeChanged();
    void gridVisibleChanged();
    void snapEnabledChanged();
    void gridSizeChanged();
    void showInspectorChanged();
    void windowWidthChanged();
    void windowHeightChanged();
    void exportScaleChanged();
    void exportBackgroundChanged();
    void jpegQualityChanged();
    void lastProjectDirChanged();
    void lastImageDirChanged();
    void lastExportDirChanged();
    void recentFilesChanged();

private:
    void write(const QString &key, const QVariant &value);
    void loadRecentFiles();

    mutable QSettings m_settings;
    QString m_themeMode = QStringLiteral("system");
    bool m_gridVisible = false;
    bool m_snapEnabled = true;
    qreal m_gridSize = 24.0;
    bool m_showInspector = true;
    int m_windowWidth = 1440;
    int m_windowHeight = 900;
    int m_exportScale = 2;
    bool m_exportBackground = true;
    int m_jpegQuality = 92;
    QString m_lastProjectDir;
    QString m_lastImageDir;
    QString m_lastExportDir;
    QStringList m_recentFiles;
};
