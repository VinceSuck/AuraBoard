/*
 * AuraBoard — image validation and probing.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ImageManager.h"

#include <QFileInfo>
#include <QImageReader>
#include <QSvgRenderer>
#include <QSet>
#include <QtMath>

namespace {
const QSet<QString> &allowedFormats()
{
    static const QSet<QString> formats = {
        QStringLiteral("png"),
        QStringLiteral("jpeg"),
        QStringLiteral("jpg"),
        QStringLiteral("webp"),
        QStringLiteral("svg"),
        QStringLiteral("svgz"),
    };
    return formats;
}
} // namespace

ImageManager::Probe ImageManager::probe(const QString &filePath)
{
    Probe result;
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        result.error = tr("The file does not exist.");
        return result;
    }
    if (info.size() == 0) {
        result.error = tr("The file is empty.");
        return result;
    }

    const QString suffix = info.suffix().toLower();
    if (suffix == QLatin1String("svg") || suffix == QLatin1String("svgz")) {
        QSvgRenderer renderer(filePath);
        if (!renderer.isValid()) {
            result.error = tr("The SVG file is not valid.");
            return result;
        }
        QSize size = renderer.defaultSize();
        if (!size.isValid() || size.isEmpty())
            size = QSize(512, 512);
        if (size.width() > 100000 || size.height() > 100000) {
            result.error = tr("The image dimensions are not supported.");
            return result;
        }
        result.valid = true;
        result.size = size;
        result.format = QStringLiteral("svg");
        return result;
    }

    QImageReader reader(filePath);
    reader.setAutoTransform(true);
    if (!reader.canRead()) {
        result.error = reader.errorString().isEmpty()
                           ? tr("The image format is not supported.")
                           : reader.errorString();
        return result;
    }
    result.format = reader.format().toLower();
    if (!allowedFormats().contains(result.format)) {
        result.error = tr("The %1 format is not supported. Use PNG, JPEG, WebP or SVG.")
                           .arg(result.format.toUpper());
        return result;
    }
    QSize size = reader.size();
    if (!size.isValid() || size.isEmpty()) {
        result.error = tr("The image dimensions could not be read.");
        return result;
    }
    if (size.width() > 100000 || size.height() > 100000) {
        result.error = tr("The image dimensions are not supported.");
        return result;
    }

    // Decode a small preview to catch truncated or corrupt files now rather
    // than displaying a broken object later.
    reader.setScaledSize(size.scaled(QSize(96, 96), Qt::KeepAspectRatio));
    const QImage preview = reader.read();
    if (preview.isNull()) {
        result.error = reader.errorString().isEmpty()
                           ? tr("The image could not be decoded.")
                           : reader.errorString();
        return result;
    }

    result.valid = true;
    result.size = size;
    return result;
}

QStringList ImageManager::nameFilters()
{
    return {tr("Images (*.png *.jpg *.jpeg *.webp *.svg *.svgz)"),
            tr("PNG images (*.png)"),
            tr("JPEG images (*.jpg *.jpeg)"),
            tr("WebP images (*.webp)"),
            tr("SVG images (*.svg *.svgz)"),
            tr("All files (*)")};
}

QStringList ImageManager::supportedSuffixes()
{
    return {QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
            QStringLiteral("webp"), QStringLiteral("svg"), QStringLiteral("svgz")};
}

bool ImageManager::isSupportedFile(const QString &filePath)
{
    return supportedSuffixes().contains(QFileInfo(filePath).suffix().toLower());
}
