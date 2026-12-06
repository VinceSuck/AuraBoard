/*
 * AuraBoard — hardware-accelerated canvas grid (scene graph).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "CanvasGrid.h"

#include <QSGFlatColorMaterial>
#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QtMath>

namespace {

struct GridLines
{
    QVector<QPointF> minor;
    QVector<QPointF> major;
};

GridLines buildLines(qreal width, qreal height, qreal zoom, qreal panX, qreal panY,
                     qreal spacing)
{
    GridLines result;
    if (width <= 0 || height <= 0 || zoom <= 0 || spacing <= 0)
        return result;

    qreal step = spacing;
    // Keep the smallest visible grid at least 8 device pixels apart; fall back
    // to every fifth line when the user zooms far out.
    int majorEvery = 5;
    while (step * zoom < 8.0)
        step *= 5.0;

    const qreal worldLeft = (0.0 - panX) / zoom;
    const qreal worldRight = (width - panX) / zoom;
    const qreal worldTop = (0.0 - panY) / zoom;
    const qreal worldBottom = (height - panY) / zoom;

    const auto firstIndex = [](qreal value, qreal s) {
        return qint64(std::floor(value / s));
    };
    const qint64 startX = firstIndex(worldLeft, step);
    const qint64 endX = firstIndex(worldRight, step) + 1;
    const qint64 startY = firstIndex(worldTop, step);
    const qint64 endY = firstIndex(worldBottom, step) + 1;

    // Guard against pathological zoom values.
    if (endX - startX > 20000 || endY - startY > 20000)
        return result;

    for (qint64 i = startX; i <= endX; ++i) {
        const qreal x = std::round(panX + i * step * zoom) + 0.5;
        if (x < -1 || x > width + 1)
            continue;
        auto &list = (i % majorEvery == 0) ? result.major : result.minor;
        list.append(QPointF(x, 0));
        list.append(QPointF(x, height));
    }
    for (qint64 i = startY; i <= endY; ++i) {
        const qreal y = std::round(panY + i * step * zoom) + 0.5;
        if (y < -1 || y > height + 1)
            continue;
        auto &list = (i % majorEvery == 0) ? result.major : result.minor;
        list.append(QPointF(0, y));
        list.append(QPointF(width, y));
    }
    return result;
}

QSGGeometryNode *makeLineNode(QSGNode *parent, const QColor &color, const QVector<QPointF> &points)
{
    auto *node = new QSGGeometryNode;
    auto *geometry = new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(),
                                     int(points.size()));
    geometry->setDrawingMode(QSGGeometry::DrawLines);
    geometry->setLineWidth(1.0f);
    auto *material = new QSGFlatColorMaterial;
    material->setColor(color);
    if (color.alpha() < 255)
        material->setFlag(QSGMaterial::Blending);
    node->setGeometry(geometry);
    node->setMaterial(material);
    node->setFlag(QSGNode::OwnsGeometry);
    node->setFlag(QSGNode::OwnsMaterial);
    parent->appendChildNode(node);
    return node;
}

void fillPoints(QSGGeometryNode *node, const QVector<QPointF> &points)
{
    auto *geometry = node->geometry();
    if (geometry->vertexCount() != points.size()) {
        geometry->allocate(int(points.size()));
    }
    QSGGeometry::Point2D *vertices = geometry->vertexDataAsPoint2D();
    for (int i = 0; i < points.size(); ++i) {
        vertices[i].set(float(points.at(i).x()), float(points.at(i).y()));
    }
    node->markDirty(QSGNode::DirtyGeometry);
}

} // namespace

CanvasGrid::CanvasGrid(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
    setAntialiasing(false);
}

void CanvasGrid::setZoom(qreal value)
{
    if (qFuzzyCompare(value, m_zoom))
        return;
    m_zoom = value;
    update();
    emit zoomChanged();
}

void CanvasGrid::setPanX(qreal value)
{
    if (qFuzzyCompare(value, m_panX))
        return;
    m_panX = value;
    update();
    emit panChanged();
}

void CanvasGrid::setPanY(qreal value)
{
    if (qFuzzyCompare(value, m_panY))
        return;
    m_panY = value;
    update();
    emit panChanged();
}

void CanvasGrid::setSpacing(qreal value)
{
    if (qFuzzyCompare(value, m_spacing))
        return;
    m_spacing = value;
    update();
    emit spacingChanged();
}

void CanvasGrid::setMinorColor(const QColor &color)
{
    if (m_minorColor == color)
        return;
    m_minorColor = color;
    update();
    emit colorsChanged();
}

void CanvasGrid::setMajorColor(const QColor &color)
{
    if (m_majorColor == color)
        return;
    m_majorColor = color;
    update();
    emit colorsChanged();
}

QSGNode *CanvasGrid::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    if (width() <= 0 || height() <= 0 || !isVisible()) {
        delete oldNode;
        return nullptr;
    }

    QSGNode *root = oldNode;
    QSGGeometryNode *minorNode = nullptr;
    QSGGeometryNode *majorNode = nullptr;

    if (!root) {
        root = new QSGNode;
        minorNode = makeLineNode(root, m_minorColor, {});
        majorNode = makeLineNode(root, m_majorColor, {});
    } else {
        minorNode = static_cast<QSGGeometryNode *>(root->firstChild());
        majorNode = static_cast<QSGGeometryNode *>(root->lastChild());
    }

    if (auto *material = static_cast<QSGFlatColorMaterial *>(minorNode->material())) {
        material->setColor(m_minorColor);
        material->setFlag(QSGMaterial::Blending, m_minorColor.alpha() < 255);
    }
    if (auto *material = static_cast<QSGFlatColorMaterial *>(majorNode->material())) {
        material->setColor(m_majorColor);
        material->setFlag(QSGMaterial::Blending, m_majorColor.alpha() < 255);
    }

    const GridLines lines =
        buildLines(width(), height(), m_zoom, m_panX, m_panY, m_spacing);
    fillPoints(minorNode, lines.minor);
    fillPoints(majorNode, lines.major);
    return root;
}
