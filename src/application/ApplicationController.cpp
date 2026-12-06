/*
 * AuraBoard — application orchestration and project lifecycle.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ApplicationController.h"

#include "canvas/CanvasModel.h"
#include "export/ExportManager.h"
#include "image/ImageManager.h"
#include "project/ProjectManager.h"
#include "settings/SettingsManager.h"
#include "theme/ThemeController.h"
#include "undo/UndoManager.h"

#include <QColor>
#include <QDir>
#include <QFileInfo>
#include <QFontDatabase>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>
#include <QtMath>

namespace {

struct ImportedImage
{
    QString path;
    QSize naturalSize;
    QSizeF displaySize;
};

QSizeF displaySizeFor(const QSize &natural)
{
    qreal w = natural.isValid() ? natural.width() : 300;
    qreal h = natural.isValid() ? natural.height() : 200;
    if (w < 1 || h < 1) {
        w = 300;
        h = 200;
    }
    const qreal maxW = 420.0;
    const qreal maxH = 320.0;
    qreal scale = qMin<qreal>(1.0, qMin(maxW / w, maxH / h));
    qreal resultW = w * scale;
    qreal resultH = h * scale;
    const qreal longest = qMax(resultW, resultH);
    if (longest < 150.0) {
        const qreal up = qMin<qreal>(2.0, 150.0 / qMax<qreal>(1.0, longest));
        resultW *= up;
        resultH *= up;
    }
    return QSizeF(resultW, resultH);
}

QString sanitiseFileStem(QString name)
{
    name = name.trimmed();
    name.replace(QRegularExpression(QStringLiteral("[^\\p{L}\\p{N} _-]+")),
                 QStringLiteral("-"));
    name.replace(QRegularExpression(QStringLiteral("\\s+")), QStringLiteral("-"));
    while (name.contains(QLatin1String("--")))
        name.replace(QLatin1String("--"), QLatin1String("-"));
    name.remove(QRegularExpression(QStringLiteral("^-+|-+$")));
    return name.isEmpty() ? QStringLiteral("board") : name;
}

} // namespace

ApplicationController::ApplicationController(SettingsManager *settings,
                                             ThemeController *theme,
                                             CanvasModel *model, UndoManager *undo,
                                             ExportManager *exporter, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_theme(theme)
    , m_model(model)
    , m_undo(undo)
    , m_exporter(exporter)
{
    m_fontFamilies = QFontDatabase::families();
    m_fontFamilies.removeAll(QStringLiteral("Material Icons Round"));
    m_fontFamilies.removeAll(QStringLiteral("Roboto"));
    m_fontFamilies.sort(Qt::CaseInsensitive);
    m_fontFamilies.prepend(QStringLiteral("Roboto"));

    connect(m_undo, &UndoManager::cleanChanged, this, &ApplicationController::updateDirty);
    connect(m_exporter, &ExportManager::busyChanged, this,
            &ApplicationController::exportBusyChanged);
    connect(m_exporter, &ExportManager::exportFinished, this,
            [this](const QString &path, const QSize &size) {
                m_settings->setLastExportDir(QFileInfo(path).absolutePath());
                emit exportFinished(path, size);
                emit toast(tr("Exported board (%1 × %2 px)")
                               .arg(size.width())
                               .arg(size.height()),
                           false);
            });
    connect(m_exporter, &ExportManager::exportFailed, this,
            [this](const QString &message) { emit exportFailed(message); });

    m_lastDirty = dirty();
}

QString ApplicationController::currentFileName() const
{
    return m_filePath.isEmpty() ? tr("Untitled") : QFileInfo(m_filePath).fileName();
}

bool ApplicationController::dirty() const
{
    return !m_undo->isClean() || m_metaDirty;
}

QString ApplicationController::windowTitle() const
{
    const QString name = m_meta.name.trimmed().isEmpty()
                             ? QStringLiteral("Untitled Board")
                             : m_meta.name;
    return QStringLiteral("%1%2 — AuraBoard").arg(name, dirty() ? QStringLiteral(" *")
                                                                : QString());
}

bool ApplicationController::exportBusy() const
{
    return m_exporter && m_exporter->busy();
}

QStringList ApplicationController::imageNameFilters() const
{
    return ImageManager::nameFilters();
}

void ApplicationController::updateDirty()
{
    const bool now = dirty();
    if (now == m_lastDirty) {
        emit windowTitleChanged();
        return;
    }
    m_lastDirty = now;
    emit dirtyChanged();
    emit windowTitleChanged();
}

void ApplicationController::openInitialProject()
{
    if (m_initialFile.isEmpty())
        return;
    const QString path = m_initialFile;
    m_initialFile.clear();
    openFile(path);
}

void ApplicationController::newBoard()
{
    m_model->clearItems();
    m_undo->clear();
    m_undo->setClean();
    m_meta = BoardMeta();
    m_filePath.clear();
    m_metaDirty = false;
    updateDirty();
    emit boardNameChanged();
    emit boardBackgroundChanged();
    emit currentFilePathChanged();
    emit windowTitleChanged();
}

bool ApplicationController::openFile(const QString &path)
{
    if (path.isEmpty())
        return false;
    const QString absolute = QFileInfo(path).absoluteFilePath();
    if (!QFileInfo::exists(absolute)) {
        m_settings->removeRecentFile(absolute);
        emit errorOccurred(tr("Could not open board"),
                           tr("The file “%1” does not exist.").arg(absolute));
        return false;
    }

    ProjectManager project;
    BoardMeta meta;
    QString error;
    if (!project.load(absolute, *m_model, &meta, &error)) {
        emit errorOccurred(tr("Could not open board"), error);
        return false;
    }

    m_meta = meta;
    m_filePath = absolute;
    m_metaDirty = false;
    m_undo->clear();
    m_undo->setClean();
    applyLoadedMeta();
    m_settings->setLastProjectDir(QFileInfo(absolute).absolutePath());
    m_settings->addRecentFile(absolute);
    updateDirty();
    emit boardNameChanged();
    emit boardBackgroundChanged();
    emit currentFilePathChanged();
    emit windowTitleChanged();

    int missing = 0;
    for (const auto &item : m_model->items()) {
        if (item.isImage() && item.assetMissing)
            ++missing;
    }
    if (missing > 0) {
        emit toast(tr("Opened “%1” — %2 image%3 missing")
                       .arg(QFileInfo(absolute).fileName())
                       .arg(missing)
                       .arg(missing == 1 ? QString() : QStringLiteral("s")),
                   true);
    } else {
        emit toast(tr("Opened “%1”").arg(QFileInfo(absolute).fileName()), false);
    }
    return true;
}

void ApplicationController::applyLoadedMeta()
{
    m_settings->setGridVisible(m_meta.gridVisible);
    m_settings->setSnapEnabled(m_meta.snapEnabled);
    m_settings->setGridSize(m_meta.gridSize);
}

bool ApplicationController::save()
{
    if (m_filePath.isEmpty())
        return false;
    return doSave(m_filePath);
}

bool ApplicationController::saveAs(const QString &path)
{
    const QString normalised = normaliseProjectPath(path);
    if (normalised.isEmpty())
        return false;
    return doSave(normalised);
}

QString ApplicationController::normaliseProjectPath(const QString &path) const
{
    QString result = path.trimmed();
    if (result.isEmpty())
        return {};
    if (QFileInfo(result).suffix().compare(QLatin1String("auraboard"), Qt::CaseInsensitive)
        != 0) {
        result += QStringLiteral(".auraboard");
    }
    return QFileInfo(result).absoluteFilePath();
}

bool ApplicationController::doSave(const QString &path)
{
    BoardMeta meta = m_meta;
    bool rename = false;
    QString newName;
    if ((meta.name.trimmed().isEmpty()
         || meta.name.compare(QLatin1String("Untitled Board"), Qt::CaseInsensitive) == 0)
        && m_filePath.isEmpty()) {
        newName = QFileInfo(path).completeBaseName();
        if (!newName.trimmed().isEmpty()) {
            meta.name = newName;
            rename = true;
        }
    }
    meta.gridVisible = m_settings->gridVisible();
    meta.snapEnabled = m_settings->snapEnabled();
    meta.gridSize = m_settings->gridSize();

    ProjectManager project;
    QString error;
    if (!project.save(path, *m_model, meta, &error)) {
        emit errorOccurred(tr("Could not save board"), error);
        return false;
    }

    if (rename) {
        m_meta.name = newName;
        emit boardNameChanged();
    }
    m_meta.gridVisible = meta.gridVisible;
    m_meta.snapEnabled = meta.snapEnabled;
    m_meta.gridSize = meta.gridSize;
    m_filePath = QFileInfo(path).absoluteFilePath();
    m_metaDirty = false;
    m_undo->setClean();
    m_settings->setLastProjectDir(QFileInfo(path).absolutePath());
    m_settings->addRecentFile(m_filePath);

    emit currentFilePathChanged();
    updateDirty();
    emit windowTitleChanged();
    emit toast(tr("Saved “%1”").arg(QFileInfo(m_filePath).fileName()), false);
    return true;
}

void ApplicationController::setBoardName(const QString &name)
{
    QString finalName = name.trimmed();
    if (finalName.isEmpty())
        finalName = QStringLiteral("Untitled Board");
    if (finalName == m_meta.name)
        return;
    m_meta.name = finalName;
    m_metaDirty = true;
    emit boardNameChanged();
    emit windowTitleChanged();
    updateDirty();
}

void ApplicationController::setBoardBackground(const QString &colour)
{
    QString finalColour;
    if (!colour.isEmpty()) {
        const QColor parsed(colour);
        if (!parsed.isValid())
            return;
        finalColour = parsed.name(QColor::HexRgb);
    }
    if (finalColour == m_meta.background)
        return;
    m_meta.background = finalColour;
    m_metaDirty = true;
    emit boardBackgroundChanged();
    updateDirty();
}

int ApplicationController::importFiles(const QVariantList &urls, qreal worldX,
                                       qreal worldY)
{
    if (urls.isEmpty())
        return 0;

    QVector<ImportedImage> imported;
    QStringList errors;
    for (const QVariant &entry : urls) {
        QString path;
        if (entry.canConvert<QUrl>()) {
            const QUrl url = entry.toUrl();
            if (url.isLocalFile())
                path = url.toLocalFile();
        }
        if (path.isEmpty() && entry.typeId() == QMetaType::QString)
            path = entry.toString();
        if (path.isEmpty()) {
            errors.append(tr("A dropped item was not a local file."));
            continue;
        }
        const QFileInfo info(path);
        const ImageManager::Probe probe = ImageManager::probe(path);
        if (!probe.valid) {
            errors.append(tr("%1 — %2").arg(info.fileName(), probe.error));
            continue;
        }
        imported.append({info.absoluteFilePath(), probe.size,
                         displaySizeFor(probe.size)});
    }

    if (imported.isEmpty()) {
        emit errorOccurred(tr("Could not import images"),
                           errors.isEmpty() ? tr("No supported images were selected.")
                                            : errors.join(QLatin1Char('\n')));
        return 0;
    }

    const int columns = qMax(1, int(std::ceil(std::sqrt(double(imported.size())))));
    const int rows = int(std::ceil(double(imported.size()) / double(columns)));
    qreal maxW = 0;
    qreal maxH = 0;
    for (const auto &entry : std::as_const(imported)) {
        maxW = qMax(maxW, entry.displaySize.width());
        maxH = qMax(maxH, entry.displaySize.height());
    }
    const qreal gap = 28.0;
    const qreal cellW = maxW + gap;
    const qreal cellH = maxH + gap;
    const qreal totalW = columns * cellW - gap;
    const qreal totalH = rows * cellH - gap;
    const qreal startX = worldX - totalW / 2.0;
    const qreal startY = worldY - totalH / 2.0;

    QVector<CanvasItem> items;
    items.reserve(imported.size());
    for (int i = 0; i < imported.size(); ++i) {
        const ImportedImage &entry = imported.at(i);
        const int column = i % columns;
        const int row = i / columns;
        CanvasItem item;
        item.id = m_model->newId(QStringLiteral("img"));
        item.type = CanvasItemType::Image;
        item.width = entry.displaySize.width();
        item.height = entry.displaySize.height();
        item.x = startX + column * cellW + (maxW - item.width) / 2.0;
        item.y = startY + row * cellH + (maxH - item.height) / 2.0;
        item.sourcePath = entry.path;
        item.originalName = QFileInfo(entry.path).fileName();
        item.naturalSize = entry.naturalSize;
        item.aspectLocked = true;
        items.append(item);
    }

    m_undo->addItems(items, imported.size() == 1 ? tr("Import image")
                                                 : tr("Import images"));
    m_settings->setLastImageDir(QFileInfo(imported.first().path).absolutePath());

    emit toast(tr("Imported %1 image%2")
                   .arg(imported.size())
                   .arg(imported.size() == 1 ? QString() : QStringLiteral("s")),
               false);
    if (!errors.isEmpty()) {
        emit errorOccurred(tr("Some images were skipped"), errors.join(QLatin1Char('\n')));
    }
    return imported.size();
}

QString ApplicationController::suggestedExportPath(const QString &format) const
{
    const QString suffix =
        (format.compare(QLatin1String("jpeg"), Qt::CaseInsensitive) == 0
         || format.compare(QLatin1String("jpg"), Qt::CaseInsensitive) == 0)
            ? QStringLiteral("jpg")
            : QStringLiteral("png");
    QString directory = m_filePath.isEmpty()
                            ? m_settings->lastExportDir()
                            : QFileInfo(m_filePath).absolutePath();
    if (directory.isEmpty() || !QFileInfo(directory).isDir())
        directory = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (directory.isEmpty() || !QFileInfo(directory).isDir())
        directory = QDir::homePath();
    return QDir(directory).filePath(sanitiseFileStem(m_meta.name) + QLatin1Char('.')
                                    + suffix);
}

QSize ApplicationController::exportPixelSize(qreal scale) const
{
    ExportOptions options;
    options.scale = qBound<qreal>(1.0, scale, 8.0);
    return ExportManager::pixelSize(m_model->contentBounds(), options);
}

void ApplicationController::exportBoard(const QString &path, const QString &format,
                                        qreal scale, bool includeBackground,
                                        int quality)
{
    if (m_exporter->busy())
        return;
    if (path.isEmpty()) {
        emit exportFailed(tr("Choose a destination for the exported image."));
        return;
    }
    ExportOptions options;
    const QString normalised = format.toLower();
    if (normalised == QLatin1String("jpeg") || normalised == QLatin1String("jpg"))
        options.format = QByteArrayLiteral("jpeg");
    else if (normalised == QLatin1String("png"))
        options.format = QByteArrayLiteral("png");
    else {
        emit exportFailed(tr("Unsupported export format “%1”.").arg(format));
        return;
    }
    options.scale = qBound<qreal>(1.0, scale, 8.0);
    options.includeBackground = includeBackground;
    const QColor custom(m_meta.background);
    options.backgroundColor = custom.isValid() ? custom : m_theme->canvas();
    options.surfaceColor = m_theme->surface();
    options.mutedTextColor = m_theme->textMuted();
    options.borderColor = m_theme->border();
    options.quality = qBound(1, quality, 100);
    options.fontFamily = m_theme->fontFamily();
    options.padding = 48;

    m_exporter->start(m_model->items(), m_model->contentBounds(), options, path);
}
