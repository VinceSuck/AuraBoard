/*
 * AuraBoard — a single object on the canvas.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "CanvasItem.h"

#include <QLineF>
#include <QTransform>
#include <QtMath>

QRectF CanvasItem::transformedBounds() const
{
    const QTransform t = QTransform()
                             .translate(centre().x(), centre().y())
                             .rotate(rotation)
                             .translate(-centre().x(), -centre().y());
    return t.mapRect(rect());
}

bool CanvasItem::containsWorldPoint(const QPointF &point) const
{
    const QTransform t = QTransform()
                             .translate(centre().x(), centre().y())
                             .rotate(-rotation)
                             .translate(-centre().x(), -centre().y());
    return rect().contains(t.map(point));
}

QVariant itemProperty(const CanvasItem &item, const QString &key)
{
    if (key == QLatin1String("id"))
        return item.id;
    if (key == QLatin1String("type"))
        return item.isImage() ? QStringLiteral("image") : QStringLiteral("note");
    if (key == QLatin1String("x"))
        return item.x;
    if (key == QLatin1String("y"))
        return item.y;
    if (key == QLatin1String("width"))
        return item.width;
    if (key == QLatin1String("height"))
        return item.height;
    if (key == QLatin1String("rotation"))
        return item.rotation;
    if (key == QLatin1String("opacity"))
        return item.opacity;
    if (key == QLatin1String("aspectLocked"))
        return item.aspectLocked;
    if (key == QLatin1String("noteText"))
        return item.noteText;
    if (key == QLatin1String("noteFontFamily"))
        return item.noteFontFamily;
    if (key == QLatin1String("noteFontSize"))
        return item.noteFontSize;
    if (key == QLatin1String("noteTextColor"))
        return item.noteTextColor;
    if (key == QLatin1String("noteBackgroundColor"))
        return item.noteBackgroundColor;
    if (key == QLatin1String("noteAlignment")) {
        if (item.noteAlignment & Qt::AlignHCenter)
            return QStringLiteral("center");
        if (item.noteAlignment & Qt::AlignRight)
            return QStringLiteral("right");
        return QStringLiteral("left");
    }
    if (key == QLatin1String("assetMissing"))
        return item.assetMissing;
    if (key == QLatin1String("naturalWidth"))
        return item.naturalSize.width();
    if (key == QLatin1String("naturalHeight"))
        return item.naturalSize.height();
    if (key == QLatin1String("originalName"))
        return item.originalName;
    return {};
}

bool setItemProperty(CanvasItem &item, const QString &key, const QVariant &value,
                     bool adjustAspect)
{
    bool ok = false;
    const qreal number = value.toDouble(&ok);

    if (key == QLatin1String("x") && ok) {
        item.x = number;
        return true;
    }
    if (key == QLatin1String("y") && ok) {
        item.y = number;
        return true;
    }
    if (key == QLatin1String("width") && ok) {
        const qreal ratio = item.height > 0.001 ? item.width / item.height : 1.0;
        item.width = qMax<qreal>(12.0, number);
        if (adjustAspect && item.aspectLocked)
            item.height = qMax<qreal>(12.0, item.width / qMax<qreal>(0.001, ratio));
        return true;
    }
    if (key == QLatin1String("height") && ok) {
        const qreal ratio = item.width > 0.001 ? item.height / item.width : 1.0;
        item.height = qMax<qreal>(12.0, number);
        if (adjustAspect && item.aspectLocked)
            item.width = qMax<qreal>(12.0, item.height / qMax<qreal>(0.001, ratio));
        return true;
    }
    if (key == QLatin1String("rotation") && ok) {
        qreal r = std::fmod(number, 360.0);
        if (r > 180.0)
            r -= 360.0;
        if (r <= -180.0)
            r += 360.0;
        item.rotation = r;
        return true;
    }
    if (key == QLatin1String("opacity") && ok) {
        item.opacity = qBound<qreal>(0.0, number, 1.0);
        return true;
    }
    if (key == QLatin1String("aspectLocked")) {
        item.aspectLocked = value.toBool();
        return true;
    }
    if (key == QLatin1String("noteText")) {
        item.noteText = value.toString();
        return true;
    }
    if (key == QLatin1String("noteFontFamily")) {
        const QString family = value.toString().trimmed();
        if (family.isEmpty())
            return false;
        item.noteFontFamily = family;
        return true;
    }
    if (key == QLatin1String("noteFontSize") && ok) {
        item.noteFontSize = qBound(8, qRound(number), 200);
        return true;
    }
    if (key == QLatin1String("noteTextColor") || key == QLatin1String("noteBackgroundColor")) {
        const QColor colour(value.toString());
        if (!colour.isValid())
            return false;
        if (key == QLatin1String("noteTextColor"))
            item.noteTextColor = colour;
        else
            item.noteBackgroundColor = colour;
        return true;
    }
    if (key == QLatin1String("noteAlignment")) {
        const QString alignment = value.toString().toLower();
        if (alignment == QLatin1String("left"))
            item.noteAlignment = Qt::AlignLeft;
        else if (alignment == QLatin1String("center"))
            item.noteAlignment = Qt::AlignHCenter;
        else if (alignment == QLatin1String("right"))
            item.noteAlignment = Qt::AlignRight;
        else
            return false;
        return true;
    }
    return false;
}

QString itemDisplayName(const CanvasItem &item)
{
    if (item.isImage()) {
        if (!item.originalName.isEmpty())
            return item.originalName;
        return QStringLiteral("image");
    }
    const QString text = item.noteText.simplified();
    if (text.isEmpty())
        return QStringLiteral("note");
    return text.left(28);
}

bool sameGeometry(const CanvasItem &a, const CanvasItem &b)
{
    const auto close = [](qreal x, qreal y) { return qAbs(x - y) < 0.001; };
    return close(a.x, b.x) && close(a.y, b.y) && close(a.width, b.width)
           && close(a.height, b.height) && close(a.rotation, b.rotation);
}

bool sameItem(const CanvasItem &a, const CanvasItem &b)
{
    return a.id == b.id && a.type == b.type && sameGeometry(a, b)
           && qAbs(a.opacity - b.opacity) < 0.0001 && a.aspectLocked == b.aspectLocked
           && a.sourcePath == b.sourcePath && a.assetPath == b.assetPath
           && a.originalName == b.originalName && a.naturalSize == b.naturalSize
           && a.assetMissing == b.assetMissing && a.noteText == b.noteText
           && a.noteFontFamily == b.noteFontFamily && a.noteFontSize == b.noteFontSize
           && a.noteTextColor == b.noteTextColor
           && a.noteBackgroundColor == b.noteBackgroundColor
           && a.noteAlignment == b.noteAlignment;
}
