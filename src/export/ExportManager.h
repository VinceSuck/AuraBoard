/*
 * AuraBoard — PNG/JPEG board export.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "canvas/CanvasItem.h"

#include <QColor>
#include <QFutureWatcher>
#include <QImage>
#include <QObject>
#include <QRectF>
#include <QSize>
#include <QVector>

struct ExportOptions
{
    QByteArray format = QByteArrayLiteral("png");
    qreal scale = 2.0;
    bool includeBackground = true;
    QColor backgroundColor = QColor("#F3F0EA");
    QColor surfaceColor = QColor("#FCFAF6");
    QColor mutedTextColor = QColor("#989187");
    QColor borderColor = QColor("#E2DCD2");
    int quality = 92;
    int padding = 48; // world units around the content
    QString fontFamily = QStringLiteral("Roboto");
};

/*!
 * Renders the whole composition off-screen on a worker thread, independent of
 * the current viewport, and writes it atomically through QImageWriter.
 */
class ExportManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit ExportManager(QObject *parent = nullptr);

    bool busy() const { return m_busy; }

    static QSize pixelSize(const QRectF &contentBounds, const ExportOptions &options);
    static bool renderBoard(const QVector<CanvasItem> &items, const QRectF &contentBounds,
                            const ExportOptions &options, QImage *image,
                            QString *error);

    void start(const QVector<CanvasItem> &items, const QRectF &contentBounds,
               const ExportOptions &options, const QString &filePath);

signals:
    void busyChanged();
    void exportFinished(const QString &filePath, const QSize &size);
    void exportFailed(const QString &message);

private:
    struct Result
    {
        bool ok = false;
        QString error;
        QString path;
        QSize size;
    };
    void setBusy(bool busy);

    QFutureWatcher<Result> m_watcher;
    bool m_busy = false;
};
