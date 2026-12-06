/*
 * AuraBoard — PNG/JPEG board export.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ExportManager.h"

#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QFontMetricsF>
#include <QImageReader>
#include <QImageWriter>
#include <QPainter>
#include <QPainterPath>
#include <QSvgRenderer>
#include <QtConcurrent/QtConcurrentRun>
#include <QtMath>

namespace {

QTransform itemTransform(const CanvasItem &item, const QRectF &bounds, qreal scale,
                         int padding)
{
    const qreal px = (item.x - bounds.x() + padding) * scale;
    const qreal py = (item.y - bounds.y() + padding) * scale;
    const qreal w = item.width * scale;
    const qreal h = item.height * scale;
    const qreal cx = px + w / 2.0;
    const qreal cy = py + h / 2.0;

    QTransform transform;
    transform.translate(cx, cy);
    transform.rotate(item.rotation);
    transform.translate(-w / 2.0, -h / 2.0);
    return transform;
}

void paintPlaceholder(QPainter &painter, const CanvasItem &item, const QSizeF &size,
                      const ExportOptions &options)
{
    painter.fillRect(QRectF(QPointF(0, 0), size), options.surfaceColor);
    QPen pen(options.borderColor, qMax<qreal>(1.0, options.scale));
    pen.setStyle(Qt::DashLine);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(QPointF(0, 0), size).adjusted(1, 1, -1, -1));

    QFont font(options.fontFamily);
    font.setPixelSize(qMax<int>(10, qRound(13 * options.scale)));
    painter.setFont(font);
    painter.setPen(options.mutedTextColor);
    const QString name = item.originalName.isEmpty()
                             ? QFileInfo(item.assetPath).fileName()
                             : item.originalName;
    const QString message =
        name.isEmpty() ? QObject::tr("Missing image") : QObject::tr("Missing image\n%1").arg(name);
    painter.drawText(QRectF(QPointF(0, 0), size).adjusted(12 * options.scale,
                                                          8 * options.scale,
                                                          -12 * options.scale,
                                                          -8 * options.scale),
                     Qt::AlignCenter | Qt::TextWordWrap, message);
}

QImage loadImageForItem(const CanvasItem &item, const QSize &target, bool *ok)
{
    *ok = false;
    if (item.assetMissing || item.sourcePath.isEmpty())
        return {};

    const QFileInfo info(item.sourcePath);
    const QString suffix = info.suffix().toLower();
    if (suffix == QLatin1String("svg") || suffix == QLatin1String("svgz")) {
        QSvgRenderer renderer(item.sourcePath);
        if (!renderer.isValid())
            return {};
        QImage image(target, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        renderer.render(&painter, QRectF(QPointF(0, 0), QSizeF(target)));
        painter.end();
        *ok = true;
        return image;
    }

    QImageReader reader(item.sourcePath);
    reader.setAutoTransform(true);
    if (!reader.canRead())
        return {};
    const QSize sourceSize = reader.size();
    if (sourceSize.isValid()
        && (sourceSize.width() > target.width() || sourceSize.height() > target.height()))
        reader.setScaledSize(target);
    QImage image = reader.read();
    if (image.isNull())
        return {};
    if (image.size() != target) {
        image = image.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    *ok = true;
    return image;
}

void paintNote(QPainter &painter, const CanvasItem &item, const QSizeF &size,
               const ExportOptions &options)
{
    const qreal scale = options.scale;
    const qreal radius = qMin<qreal>(16.0 * scale, qMin(size.width(), size.height()) / 2.0);
    const QRectF card(QPointF(0, 0), size);

    // Soft paper shadow: a few offset translucent rounded rects are cheaper than
    // a blur and match the on-canvas look.
    painter.setPen(Qt::NoPen);
    for (int i = 3; i >= 1; --i) {
        const qreal spread = i * 2.2 * scale;
        QColor shadow(0, 0, 0, int(9 * (4 - i)));
        painter.setBrush(shadow);
        painter.drawRoundedRect(card.adjusted(-spread, -spread + 3 * scale, spread,
                                              spread + 3 * scale),
                                radius + spread, radius + spread);
    }

    painter.setBrush(item.noteBackgroundColor);
    painter.setPen(QPen(options.borderColor, qMax<qreal>(1.0, scale)));
    painter.drawRoundedRect(card.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

    if (item.noteText.isEmpty())
        return;

    QFont font(item.noteFontFamily);
    if (font.family().isEmpty())
        font.setFamily(options.fontFamily);
    font.setPixelSize(qMax<int>(6, qRound(item.noteFontSize * scale)));
    painter.setFont(font);
    painter.setPen(item.noteTextColor);

    int alignment = Qt::AlignTop | Qt::TextWordWrap;
    if (item.noteAlignment & Qt::AlignHCenter)
        alignment |= Qt::AlignHCenter;
    else if (item.noteAlignment & Qt::AlignRight)
        alignment |= Qt::AlignRight;
    else
        alignment |= Qt::AlignLeft;

    const qreal pad = 18.0 * scale;
    const QRectF textRect = card.adjusted(pad, pad * 0.85, -pad, -pad * 0.85);
    painter.setClipRect(card);
    painter.drawText(textRect, alignment, item.noteText);
    painter.setClipping(false);
}

} // namespace

ExportManager::ExportManager(QObject *parent)
    : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<Result>::finished, this, [this] {
        const Result result = m_watcher.result();
        setBusy(false);
        if (result.ok)
            emit exportFinished(result.path, result.size);
        else
            emit exportFailed(result.error);
    });
}

void ExportManager::setBusy(bool busy)
{
    if (busy == m_busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

QSize ExportManager::pixelSize(const QRectF &contentBounds, const ExportOptions &options)
{
    if (contentBounds.isNull() || contentBounds.isEmpty() || options.scale <= 0)
        return {};
    const qreal worldWidth = contentBounds.width() + options.padding * 2.0;
    const qreal worldHeight = contentBounds.height() + options.padding * 2.0;
    return QSize(qCeil(worldWidth * options.scale), qCeil(worldHeight * options.scale));
}

bool ExportManager::renderBoard(const QVector<CanvasItem> &items,
                                const QRectF &contentBounds,
                                const ExportOptions &options, QImage *image,
                                QString *error)
{
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };
    if (items.isEmpty())
        return fail(tr("There is nothing on this board to export yet."));
    if (contentBounds.isNull() || contentBounds.isEmpty())
        return fail(tr("The board has no visible content."));

    const QSize size = pixelSize(contentBounds, options);
    if (!size.isValid() || size.isEmpty())
        return fail(tr("The export size is invalid."));
    if (size.width() > 16384 || size.height() > 16384) {
        return fail(tr("The requested export is too large (%1 × %2 px). "
                       "Maximum side length is 16384 px.")
                        .arg(size.width())
                        .arg(size.height()));
    }
    if (qint64(size.width()) * qint64(size.height()) > 120'000'000LL) {
        return fail(tr("The requested export is too large (%1 × %2 px). "
                       "Try a smaller scale.")
                        .arg(size.width())
                        .arg(size.height()));
    }

    const bool jpeg = options.format == QByteArrayLiteral("jpeg")
                      || options.format == QByteArrayLiteral("jpg");
    QImage canvas(size, QImage::Format_ARGB32_Premultiplied);
    if (options.includeBackground) {
        canvas.fill(options.backgroundColor);
    } else if (jpeg) {
        canvas.fill(Qt::white);
    } else {
        canvas.fill(Qt::transparent);
    }

    QPainter painter(&canvas);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing
                           | QPainter::SmoothPixmapTransform);

    for (const CanvasItem &item : items) {
        if (item.opacity <= 0.001)
            continue;
        const QTransform transform = itemTransform(item, contentBounds, options.scale,
                                                   options.padding);
        const QSizeF pixelSize(item.width * options.scale, item.height * options.scale);
        if (pixelSize.width() < 1 || pixelSize.height() < 1)
            continue;

        painter.save();
        painter.setOpacity(qBound<qreal>(0.0, item.opacity, 1.0));
        painter.setTransform(transform, true);

        if (item.isImage()) {
            bool ok = false;
            const QSize target(qMax(1, qRound(pixelSize.width())),
                               qMax(1, qRound(pixelSize.height())));
            const QImage image = loadImageForItem(item, target, &ok);
            if (ok && !image.isNull())
                painter.drawImage(QPointF(0, 0), image);
            else
                paintPlaceholder(painter, item, pixelSize, options);
        } else {
            paintNote(painter, item, pixelSize, options);
        }
        painter.restore();
    }
    painter.end();

    if (jpeg)
        canvas = canvas.convertToFormat(QImage::Format_RGB32);
    *image = canvas;
    return true;
}

void ExportManager::start(const QVector<CanvasItem> &items,
                          const QRectF &contentBounds, const ExportOptions &options,
                          const QString &filePath)
{
    if (m_busy) {
        emit exportFailed(tr("Another export is already running."));
        return;
    }
    if (filePath.isEmpty()) {
        emit exportFailed(tr("No export destination was selected."));
        return;
    }
    const QFileInfo info(filePath);
    if (!info.absoluteDir().exists()) {
        emit exportFailed(tr("The export folder does not exist."));
        return;
    }
    const QSize size = pixelSize(contentBounds, options);
    if (!size.isValid() || size.isEmpty()) {
        emit exportFailed(tr("There is nothing on this board to export yet."));
        return;
    }

    setBusy(true);
    const QVector<CanvasItem> snapshot = items;
    const QRectF bounds = contentBounds;
    const ExportOptions opts = options;
    const QString path = filePath;

    m_watcher.setFuture(QtConcurrent::run([snapshot, bounds, opts, path]() -> Result {
        Result result;
        result.path = path;
        QImage image;
        QString error;
        if (!ExportManager::renderBoard(snapshot, bounds, opts, &image, &error)) {
            result.error = error;
            return result;
        }
        if (opts.format == QByteArrayLiteral("jpeg")
            || opts.format == QByteArrayLiteral("jpg")) {
            image = image.convertToFormat(QImage::Format_RGB32);
        }
        QImageWriter writer(path, opts.format);
        if (opts.format == QByteArrayLiteral("jpeg")
            || opts.format == QByteArrayLiteral("jpg")) {
            writer.setQuality(qBound(1, opts.quality, 100));
        }
        if (!writer.write(image)) {
            result.error = QObject::tr("Could not write “%1”: %2")
                               .arg(path, writer.errorString());
            return result;
        }
        result.ok = true;
        result.size = image.size();
        return result;
    }));
}
