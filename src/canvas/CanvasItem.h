/*
 * AuraBoard — a single object on the canvas.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QColor>
#include <QJsonObject>
#include <QRectF>
#include <QSize>
#include <QString>
#include <QVariant>

enum class CanvasItemType { Image, Note };

struct CanvasItem
{
    QString id;
    CanvasItemType type = CanvasItemType::Image;

    // Geometry is stored as an unrotated rectangle; rotation happens around
    // its centre.  Units are board ("world") pixels.
    qreal x = 0;
    qreal y = 0;
    qreal width = 240;
    qreal height = 180;
    qreal rotation = 0;
    qreal opacity = 1.0;
    bool aspectLocked = true;

    // Image fields
    QString sourcePath;   // absolute runtime path
    QString assetPath;    // portable path relative to the project file
    QString originalName; // original file name for missing-asset messages
    QSize naturalSize;
    bool assetMissing = false;

    // Note fields
    QString noteText;
    QString noteFontFamily = QStringLiteral("Roboto");
    int noteFontSize = 18;
    QColor noteTextColor = QColor("#292824");
    QColor noteBackgroundColor = QColor("#F6E7B2");
    int noteAlignment = Qt::AlignLeft; // horizontal only

    QRectF rect() const { return QRectF(x, y, width, height); }
    QPointF centre() const { return QPointF(x + width / 2.0, y + height / 2.0); }
    bool isImage() const { return type == CanvasItemType::Image; }
    bool isNote() const { return type == CanvasItemType::Note; }

    QRectF transformedBounds() const;
    bool containsWorldPoint(const QPointF &point) const;
};

// Property access used by the inspector and undo commands.  Returns/accepts
// values with QML-friendly types (QColor, strings, bools, doubles).
QVariant itemProperty(const CanvasItem &item, const QString &key);
bool setItemProperty(CanvasItem &item, const QString &key, const QVariant &value,
                     bool adjustAspect = true);

// A short stable description for undo tooltips.
QString itemDisplayName(const CanvasItem &item);

bool sameGeometry(const CanvasItem &a, const CanvasItem &b);
bool sameItem(const CanvasItem &a, const CanvasItem &b);
