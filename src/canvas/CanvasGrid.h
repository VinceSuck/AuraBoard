/*
 * AuraBoard — hardware-accelerated canvas grid (scene graph).
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QColor>
#include <QQuickItem>

/*!
 * Draws the board grid directly with the Qt Quick scene graph.  Only the
 * visible lines are emitted, so the cost is independent of the board size.
 */
class CanvasGrid : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(qreal zoom READ zoom WRITE setZoom NOTIFY zoomChanged)
    Q_PROPERTY(qreal panX READ panX WRITE setPanX NOTIFY panChanged)
    Q_PROPERTY(qreal panY READ panY WRITE setPanY NOTIFY panChanged)
    Q_PROPERTY(qreal spacing READ spacing WRITE setSpacing NOTIFY spacingChanged)
    Q_PROPERTY(QColor minorColor READ minorColor WRITE setMinorColor NOTIFY colorsChanged)
    Q_PROPERTY(QColor majorColor READ majorColor WRITE setMajorColor NOTIFY colorsChanged)

public:
    explicit CanvasGrid(QQuickItem *parent = nullptr);

    qreal zoom() const { return m_zoom; }
    qreal panX() const { return m_panX; }
    qreal panY() const { return m_panY; }
    qreal spacing() const { return m_spacing; }
    QColor minorColor() const { return m_minorColor; }
    QColor majorColor() const { return m_majorColor; }

    void setZoom(qreal value);
    void setPanX(qreal value);
    void setPanY(qreal value);
    void setSpacing(qreal value);
    void setMinorColor(const QColor &color);
    void setMajorColor(const QColor &color);

signals:
    void zoomChanged();
    void panChanged();
    void spacingChanged();
    void colorsChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *data) override;

private:
    qreal m_zoom = 1.0;
    qreal m_panX = 0.0;
    qreal m_panY = 0.0;
    qreal m_spacing = 24.0;
    QColor m_minorColor = QColor(0, 0, 0, 18);
    QColor m_majorColor = QColor(0, 0, 0, 34);
};
