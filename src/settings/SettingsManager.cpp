/*
 * AuraBoard — persistent application preferences (QSettings/XDG).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "SettingsManager.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace {
constexpr int kMaxRecentFiles = 10;
}

SettingsManager::SettingsManager(QObject *parent)
    : QObject(parent)
    , m_settings()
{
    m_themeMode = m_settings.value(QStringLiteral("appearance/theme"),
                                   QStringLiteral("system"))
                      .toString();
    if (m_themeMode != QLatin1String("system") && m_themeMode != QLatin1String("light")
        && m_themeMode != QLatin1String("dark")) {
        m_themeMode = QStringLiteral("system");
    }
    m_gridVisible = m_settings.value(QStringLiteral("canvas/gridVisible"), false).toBool();
    m_snapEnabled = m_settings.value(QStringLiteral("canvas/snapEnabled"), true).toBool();
    m_gridSize = qBound<qreal>(4.0,
                               m_settings.value(QStringLiteral("canvas/gridSize"), 24.0)
                                   .toDouble(),
                               400.0);
    m_showInspector =
        m_settings.value(QStringLiteral("ui/showInspector"), true).toBool();
    m_windowWidth =
        qBound(980, m_settings.value(QStringLiteral("window/width"), 1440).toInt(), 10000);
    m_windowHeight =
        qBound(640, m_settings.value(QStringLiteral("window/height"), 900).toInt(), 10000);
    m_exportScale =
        qBound(1, m_settings.value(QStringLiteral("export/scale"), 2).toInt(), 8);
    m_exportBackground =
        m_settings.value(QStringLiteral("export/background"), true).toBool();
    m_jpegQuality =
        qBound(40, m_settings.value(QStringLiteral("export/jpegQuality"), 92).toInt(), 100);
    m_lastProjectDir =
        m_settings.value(QStringLiteral("paths/projects")).toString();
    m_lastImageDir = m_settings.value(QStringLiteral("paths/images")).toString();
    m_lastExportDir = m_settings.value(QStringLiteral("paths/export")).toString();

    if (m_lastProjectDir.isEmpty())
        m_lastProjectDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (m_lastImageDir.isEmpty())
        m_lastImageDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (m_lastExportDir.isEmpty())
        m_lastExportDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);

    loadRecentFiles();
}

void SettingsManager::write(const QString &key, const QVariant &value)
{
    m_settings.setValue(key, value);
    m_settings.sync();
}

void SettingsManager::loadRecentFiles()
{
    m_recentFiles = m_settings.value(QStringLiteral("recent/files")).toStringList();
    // Drop entries that no longer exist so the menu stays trustworthy.
    QStringList filtered;
    for (const QString &path : std::as_const(m_recentFiles)) {
        if (QFileInfo::exists(path))
            filtered.append(path);
    }
    if (filtered != m_recentFiles) {
        m_recentFiles = filtered;
        write(QStringLiteral("recent/files"), m_recentFiles);
    }
}

void SettingsManager::setThemeMode(const QString &mode)
{
    const QString normalised =
        (mode == QLatin1String("light") || mode == QLatin1String("dark"))
            ? mode
            : QStringLiteral("system");
    if (normalised == m_themeMode)
        return;
    m_themeMode = normalised;
    write(QStringLiteral("appearance/theme"), m_themeMode);
    emit themeModeChanged();
}

void SettingsManager::setGridVisible(bool visible)
{
    if (visible == m_gridVisible)
        return;
    m_gridVisible = visible;
    write(QStringLiteral("canvas/gridVisible"), visible);
    emit gridVisibleChanged();
}

void SettingsManager::setSnapEnabled(bool enabled)
{
    if (enabled == m_snapEnabled)
        return;
    m_snapEnabled = enabled;
    write(QStringLiteral("canvas/snapEnabled"), enabled);
    emit snapEnabledChanged();
}

void SettingsManager::setGridSize(qreal size)
{
    size = qBound<qreal>(4.0, size, 400.0);
    if (qFuzzyCompare(size, m_gridSize))
        return;
    m_gridSize = size;
    write(QStringLiteral("canvas/gridSize"), size);
    emit gridSizeChanged();
}

void SettingsManager::setShowInspector(bool visible)
{
    if (visible == m_showInspector)
        return;
    m_showInspector = visible;
    write(QStringLiteral("ui/showInspector"), visible);
    emit showInspectorChanged();
}

void SettingsManager::setWindowWidth(int width)
{
    width = qBound(980, width, 10000);
    if (width == m_windowWidth)
        return;
    m_windowWidth = width;
    write(QStringLiteral("window/width"), width);
    emit windowWidthChanged();
}

void SettingsManager::setWindowHeight(int height)
{
    height = qBound(640, height, 10000);
    if (height == m_windowHeight)
        return;
    m_windowHeight = height;
    write(QStringLiteral("window/height"), height);
    emit windowHeightChanged();
}

void SettingsManager::setExportScale(int scale)
{
    scale = qBound(1, scale, 8);
    if (scale == m_exportScale)
        return;
    m_exportScale = scale;
    write(QStringLiteral("export/scale"), scale);
    emit exportScaleChanged();
}

void SettingsManager::setExportBackground(bool enabled)
{
    if (enabled == m_exportBackground)
        return;
    m_exportBackground = enabled;
    write(QStringLiteral("export/background"), enabled);
    emit exportBackgroundChanged();
}

void SettingsManager::setJpegQuality(int quality)
{
    quality = qBound(40, quality, 100);
    if (quality == m_jpegQuality)
        return;
    m_jpegQuality = quality;
    write(QStringLiteral("export/jpegQuality"), quality);
    emit jpegQualityChanged();
}

void SettingsManager::setLastProjectDir(const QString &dir)
{
    if (dir.isEmpty() || dir == m_lastProjectDir)
        return;
    m_lastProjectDir = dir;
    write(QStringLiteral("paths/projects"), dir);
    emit lastProjectDirChanged();
}

void SettingsManager::setLastImageDir(const QString &dir)
{
    if (dir.isEmpty() || dir == m_lastImageDir)
        return;
    m_lastImageDir = dir;
    write(QStringLiteral("paths/images"), dir);
    emit lastImageDirChanged();
}

void SettingsManager::setLastExportDir(const QString &dir)
{
    if (dir.isEmpty() || dir == m_lastExportDir)
        return;
    m_lastExportDir = dir;
    write(QStringLiteral("paths/export"), dir);
    emit lastExportDirChanged();
}

void SettingsManager::addRecentFile(const QString &path)
{
    if (path.isEmpty())
        return;
    const QString absolute = QFileInfo(path).absoluteFilePath();
    m_recentFiles.removeAll(absolute);
    m_recentFiles.prepend(absolute);
    while (m_recentFiles.size() > kMaxRecentFiles)
        m_recentFiles.removeLast();
    write(QStringLiteral("recent/files"), m_recentFiles);
    emit recentFilesChanged();
}

void SettingsManager::removeRecentFile(const QString &path)
{
    const int removed = m_recentFiles.removeAll(path);
    if (removed == 0)
        return;
    write(QStringLiteral("recent/files"), m_recentFiles);
    emit recentFilesChanged();
}

void SettingsManager::clearRecentFiles()
{
    if (m_recentFiles.isEmpty())
        return;
    m_recentFiles.clear();
    write(QStringLiteral("recent/files"), m_recentFiles);
    emit recentFilesChanged();
}

void SettingsManager::saveWindowGeometry(int width, int height)
{
    setWindowWidth(width);
    setWindowHeight(height);
}
