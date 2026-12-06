/*
 * AuraBoard — automated tests.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "canvas/CanvasItem.h"
#include "canvas/CanvasModel.h"
#include "export/ExportManager.h"
#include "image/ImageManager.h"
#include "project/ProjectManager.h"
#include "undo/UndoManager.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageWriter>
#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>
#include <QTemporaryDir>
#include <QtTest>

namespace {

CanvasItem makeNote(const QString &id = QStringLiteral("note-1"))
{
    CanvasItem item;
    item.id = id;
    item.type = CanvasItemType::Note;
    item.x = 40;
    item.y = 60;
    item.width = 200;
    item.height = 120;
    item.noteText = QStringLiteral("Hello board");
    item.noteFontSize = 18;
    item.noteTextColor = QColor(QStringLiteral("#292824"));
    item.noteBackgroundColor = QColor(QStringLiteral("#F6E7B2"));
    return item;
}

CanvasItem makeImage(const QString &id = QStringLiteral("img-1"),
                     const QString &path = QString())
{
    CanvasItem item;
    item.id = id;
    item.type = CanvasItemType::Image;
    item.x = 0;
    item.y = 0;
    item.width = 160;
    item.height = 120;
    item.sourcePath = path;
    item.naturalSize = QSize(160, 120);
    item.originalName = QStringLiteral("source.png");
    return item;
}

QString writePng(const QString &path, const QSize &size, const QColor &colour)
{
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(colour);
    if (!image.save(path, "PNG"))
        return {};
    return path;
}

} // namespace

class TestAuraBoard : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void canvasItemHitTestingRespectsRotation();
    void canvasItemPropertyRoundTrip();

    void modelInsertSelectAndHitTest();
    void modelMarqueeAndSelectionPruning();
    void modelLayerReorder();

    void undoAddRemoveAndDuplicate();
    void undoGeometryCommitSkipsFirstRedo();
    void undoPropertyAndNoteText();
    void undoLayerOrderingAndNudge();
    void undoAlignSelection();

    void projectRoundTripCopiesAssets();
    void projectReportsMissingAsset();
    void projectRejectsInvalidSchema();
    void projectRejectsMalformedJson();

    void imageProbeAcceptsPngAndRejectsGarbage();
    void imageProbeHandlesWebpAndSvg();

    void exportRendersFullBoardWithTransparency();
    void exportRejectsEmptyBoard();
    void exportValidatesHugeDimensions();
    void exportJpegIsOpaque();

private:
    QImage sampleImage(const QSize &size = QSize(80, 60),
                       const QColor &colour = QColor("#C97554"));
};

void TestAuraBoard::initTestCase()
{
    QVERIFY2(QImageWriter::supportedImageFormats().contains("png"),
             "The PNG image plugin must be available");
}

QImage TestAuraBoard::sampleImage(const QSize &size, const QColor &colour)
{
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(colour);
    QPainter painter(&image);
    painter.setPen(Qt::white);
    painter.drawLine(0, 0, size.width(), size.height());
    painter.end();
    return image;
}

void TestAuraBoard::canvasItemHitTestingRespectsRotation()
{
    CanvasItem item = makeNote();
    item.x = 0;
    item.y = 0;
    item.width = 100;
    item.height = 20;
    item.rotation = 90;

    // Rotated 90 degrees around its centre, so the tall axis is now vertical.
    QVERIFY(item.containsWorldPoint(QPointF(50, 50)));
    QVERIFY(!item.containsWorldPoint(QPointF(5, 50)));
    QVERIFY(item.containsWorldPoint(QPointF(50, 5)));

    const QRectF bounds = item.transformedBounds();
    QVERIFY(bounds.width() < bounds.height());
    QCOMPARE(bounds.center(), item.centre());
}

void TestAuraBoard::canvasItemPropertyRoundTrip()
{
    CanvasItem item = makeNote();
    QVERIFY(setItemProperty(item, QStringLiteral("x"), 12.5));
    QCOMPARE(item.x, 12.5);

    QVERIFY(setItemProperty(item, QStringLiteral("rotation"), 270.0));
    QCOMPARE(item.rotation, -90.0);

    QVERIFY(setItemProperty(item, QStringLiteral("opacity"), 4.0));
    QCOMPARE(item.opacity, 1.0);
    QVERIFY(setItemProperty(item, QStringLiteral("opacity"), -2.0));
    QCOMPARE(item.opacity, 0.0);

    QVERIFY(setItemProperty(item, QStringLiteral("noteAlignment"),
                            QStringLiteral("center")));
    QCOMPARE(itemProperty(item, QStringLiteral("noteAlignment")).toString(),
             QStringLiteral("center"));

    QVERIFY(!setItemProperty(item, QStringLiteral("noteTextColor"),
                             QStringLiteral("not-a-colour")));
    QVERIFY(setItemProperty(item, QStringLiteral("noteTextColor"),
                            QStringLiteral("#112233")));
    QCOMPARE(item.noteTextColor, QColor("#112233"));

    // Locked aspect resizes the other axis proportionally.
    item.aspectLocked = true;
    item.width = 200;
    item.height = 100;
    QVERIFY(setItemProperty(item, QStringLiteral("width"), 400.0));
    QCOMPARE(item.height, 200.0);
}

void TestAuraBoard::modelInsertSelectAndHitTest()
{
    CanvasModel model;
    QCOMPARE(model.count(), 0);

    CanvasItem back = makeNote(QStringLiteral("back"));
    back.x = 0;
    back.y = 0;
    back.width = 100;
    back.height = 100;
    CanvasItem front = makeNote(QStringLiteral("front"));
    front.x = 20;
    front.y = 20;
    front.width = 100;
    front.height = 100;

    QVERIFY(model.insertItem(back));
    QVERIFY(model.insertItem(front));
    QCOMPARE(model.count(), 2);
    QVERIFY(!model.insertItem(front)); // duplicate id rejected

    // Topmost object wins the hit test at the overlap.
    QCOMPARE(model.itemAt(50, 50), QStringLiteral("front"));
    QCOMPARE(model.itemAt(5, 5), QStringLiteral("back"));
    QVERIFY(model.itemAt(500, 500).isEmpty());

    model.selectOnly(QStringLiteral("front"));
    QVERIFY(model.isSelected(QStringLiteral("front")));
    QCOMPARE(model.selectionCount(), 1);
    QCOMPARE(model.primaryId(), QStringLiteral("front"));

    model.toggleSelection(QStringLiteral("back"));
    QCOMPARE(model.selectionCount(), 2);
    QVERIFY(!model.selectedItemData().isEmpty());

    model.removeItemById(QStringLiteral("front"));
    QCOMPARE(model.selectionCount(), 1);
    QCOMPARE(model.primaryId(), QStringLiteral("back"));
    QCOMPARE(model.count(), 1);
}

void TestAuraBoard::modelMarqueeAndSelectionPruning()
{
    CanvasModel model;
    for (int i = 0; i < 3; ++i) {
        CanvasItem item = makeNote(QStringLiteral("n%1").arg(i));
        item.x = i * 50.0;
        item.y = 0;
        item.width = 40;
        item.height = 40;
        QVERIFY(model.insertItem(item));
    }

    const QStringList inside = model.itemsInRect(-5, -5, 110, 50);
    QCOMPARE(inside.size(), 3);

    const QStringList limited = model.itemsInRect(45, -5, 50, 50);
    QCOMPARE(limited.size(), 1);
    QCOMPARE(limited.first(), QStringLiteral("n1"));

    model.selectAll();
    QCOMPARE(model.selectionCount(), 3);
    model.removeItemById(QStringLiteral("n1"));
    QCOMPARE(model.selectionCount(), 2);
    QVERIFY(!model.isSelected(QStringLiteral("n1")));

    const QRectF bounds = model.contentBounds();
    QVERIFY(bounds.isValid());
    QVERIFY(bounds.width() >= 90.0);
}

void TestAuraBoard::modelLayerReorder()
{
    CanvasModel model;
    QStringList ids{QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")};
    for (const QString &id : std::as_const(ids)) {
        CanvasItem item = makeNote(id);
        QVERIFY(model.insertItem(item));
    }

    QStringList reversed{QStringLiteral("c"), QStringLiteral("b"), QStringLiteral("a")};
    QVERIFY(model.reorderToIds(reversed));
    QCOMPARE(model.items().first().id, QStringLiteral("c"));
    QCOMPARE(model.items().last().id, QStringLiteral("a"));

    QVERIFY(!model.reorderToIds({QStringLiteral("a")}));
    QVERIFY(!model.reorderToIds({QStringLiteral("a"), QStringLiteral("a")}));
}

void TestAuraBoard::undoAddRemoveAndDuplicate()
{
    CanvasModel model;
    UndoManager undo(&model);

    const QString added = undo.addNoteAt(100, 100, QStringLiteral("#F6E7B2"));
    QCOMPARE(model.primaryId(), added);
    QCOMPARE(model.count(), 1);
    QVERIFY(undo.canUndo());
    QVERIFY(!undo.isClean());

    undo.undo();
    QCOMPARE(model.count(), 0);
    QVERIFY(undo.canRedo());

    undo.redo();
    QCOMPARE(model.count(), 1);

    undo.duplicateSelection();
    QCOMPARE(model.count(), 2);
    QVERIFY(model.primaryId() != model.selectedIds().first()
            || model.selectionCount() == 1);

    undo.removeSelection();
    QCOMPARE(model.count(), 1);
    undo.undo();
    QCOMPARE(model.count(), 2);

    undo.clear();
    QVERIFY(!undo.canUndo());
    QVERIFY(undo.isClean());
}

void TestAuraBoard::undoGeometryCommitSkipsFirstRedo()
{
    CanvasModel model;
    UndoManager undo(&model);
    const QString id = undo.addNoteAt(100, 100, QStringLiteral("#DCE8D5"));
    undo.setClean();

    const QVariantList before = model.geometrySnapshots({id});
    QVERIFY(model.setGeometryLive(id, 300, 200, 280, 190, 12));
    undo.commitGeometryEdits(before);

    QVERIFY(!undo.isClean());
    QCOMPARE(model.itemById(id)->x, 300.0);

    undo.undo();
    QCOMPARE(model.itemById(id)->x, qreal(100 - 260 / 2.0));
    undo.redo();
    QCOMPARE(model.itemById(id)->x, 300.0);

    // A no-op commit must not create a new undo entry.
    const QVariantList same = model.geometrySnapshots({id});
    undo.commitGeometryEdits(same);
    QCOMPARE(undo.undoText(), QStringLiteral("Transform object"));
}

void TestAuraBoard::undoPropertyAndNoteText()
{
    CanvasModel model;
    UndoManager undo(&model);
    const QString id = undo.addNoteAt(100, 100, QStringLiteral("#F3D6CE"));
    undo.setClean();

    undo.setProperty(id, QStringLiteral("noteBackgroundColor"), QStringLiteral("#D6E3EE"));
    QCOMPARE(model.itemById(id)->noteBackgroundColor, QColor("#D6E3EE"));
    undo.undo();
    QCOMPARE(model.itemById(id)->noteBackgroundColor, QColor("#F3D6CE"));
    undo.redo();
    QCOMPARE(model.itemById(id)->noteBackgroundColor, QColor("#D6E3EE"));

    const QString oldText = model.itemById(id)->noteText;
    QVERIFY(model.setNoteTextLive(id, QStringLiteral("Edited text")));
    undo.commitNoteText(id, oldText);
    undo.undo();
    QCOMPARE(model.itemById(id)->noteText, oldText);
    undo.redo();
    QCOMPARE(model.itemById(id)->noteText, QStringLiteral("Edited text"));
}

void TestAuraBoard::undoLayerOrderingAndNudge()
{
    CanvasModel model;
    UndoManager undo(&model);
    const QString a = undo.addNoteAt(50, 50, QStringLiteral("#F6E7B2"));
    const QString b = undo.addNoteAt(120, 120, QStringLiteral("#DCE8D5"));
    const QString c = undo.addNoteAt(200, 200, QStringLiteral("#D6E3EE"));
    undo.setClean();

    model.selectOnly(a);
    undo.layerToFront();
    QCOMPARE(model.items().last().id, a);
    undo.undo();
    QCOMPARE(model.items().last().id, c);

    model.selectOnly(b);
    const qreal oldX = model.itemById(b)->x;
    undo.nudge(10, -5);
    QCOMPARE(model.itemById(b)->x, oldX + 10);
    QCOMPARE(model.itemById(b)->y, qreal(120 - 180 / 2.0 - 5));
    undo.undo();
    QCOMPARE(model.itemById(b)->x, oldX);
}

void TestAuraBoard::undoAlignSelection()
{
    CanvasModel model;
    UndoManager undo(&model);

    CanvasItem left = makeNote(QStringLiteral("left"));
    left.x = 0;
    CanvasItem right = makeNote(QStringLiteral("right"));
    right.x = 300;
    undo.addItems({left, right}, QStringLiteral("Add test notes"));
    undo.setClean();

    model.setSelection({QStringLiteral("left"), QStringLiteral("right")});
    undo.alignSelection(QStringLiteral("left"));
    QCOMPARE(model.itemById(QStringLiteral("left"))->x, 0.0);
    QCOMPARE(model.itemById(QStringLiteral("right"))->x, 0.0);
    undo.undo();
    QCOMPARE(model.itemById(QStringLiteral("right"))->x, 300.0);
}

void TestAuraBoard::projectRoundTripCopiesAssets()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath(QStringLiteral("source.png"));
    QVERIFY(!writePng(source, QSize(64, 48), QColor("#B45F42")).isEmpty());

    const QString projectPath = dir.filePath(QStringLiteral("Mood Board.auraboard"));

    CanvasModel model;
    CanvasItem image = makeImage(QStringLiteral("img-1"), source);
    image.originalName = QStringLiteral("source.png");
    image.x = 10;
    image.y = 20;
    image.rotation = 15;
    QVERIFY(model.insertItem(image));
    QVERIFY(model.insertItem(makeNote(QStringLiteral("note-1"))));

    BoardMeta meta;
    meta.name = QStringLiteral("Mood Board");
    meta.background = QStringLiteral("#F3F0EA");
    meta.gridVisible = true;
    meta.snapEnabled = false;
    meta.gridSize = 32;

    ProjectManager project;
    QString error;
    QVERIFY2(project.save(projectPath, model, meta, &error), qPrintable(error));

    // The image is copied into the companion assets folder and referenced
    // relatively.
    const QString assetsDir = dir.filePath(QStringLiteral("Mood Board.assets"));
    QVERIFY(QFileInfo(assetsDir).isDir());
    QVERIFY(QFileInfo(assetsDir + QStringLiteral("/img-1.png")).isFile());
    QCOMPARE(model.itemById(QStringLiteral("img-1"))->assetPath,
             QStringLiteral("Mood Board.assets/img-1.png"));

    // Inspect the document metadata.
    QFile file(projectPath);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    QCOMPARE(root.value(QStringLiteral("format")).toString(), QStringLiteral("auraboard"));
    QCOMPARE(root.value(QStringLiteral("schemaVersion")).toInt(), 1);
    QCOMPARE(root.value(QStringLiteral("items")).toArray().size(), 2);

    CanvasModel loaded;
    BoardMeta loadedMeta;
    QVERIFY2(project.load(projectPath, loaded, &loadedMeta, &error), qPrintable(error));
    QCOMPARE(loaded.count(), 2);
    QCOMPARE(loadedMeta.name, QStringLiteral("Mood Board"));
    QCOMPARE(loadedMeta.gridVisible, true);
    QCOMPARE(loadedMeta.snapEnabled, false);
    QCOMPARE(loadedMeta.gridSize, 32.0);
    QCOMPARE(loaded.itemById(QStringLiteral("img-1"))->x, 10.0);
    QCOMPARE(loaded.itemById(QStringLiteral("img-1"))->rotation, 15.0);
    QVERIFY(!loaded.itemById(QStringLiteral("img-1"))->assetMissing);
    QVERIFY(QFileInfo::exists(loaded.itemById(QStringLiteral("img-1"))->sourcePath));
    QCOMPARE(loaded.itemById(QStringLiteral("note-1"))->noteText,
             QStringLiteral("Hello board"));

    // Relative asset paths survive moving the whole board folder.
    const QString moved = dir.filePath(QStringLiteral("moved"));
    QVERIFY(QDir().mkpath(moved));
    const QString movedProject = moved + QStringLiteral("/Mood Board.auraboard");
    const QString movedAssets = moved + QStringLiteral("/Mood Board.assets");
    QVERIFY(QFile::copy(projectPath, movedProject));
    QVERIFY(QDir().rename(assetsDir, movedAssets));

    CanvasModel movedModel;
    QVERIFY2(project.load(movedProject, movedModel, nullptr, &error), qPrintable(error));
    QVERIFY(!movedModel.itemById(QStringLiteral("img-1"))->assetMissing);
    QVERIFY(movedModel.itemById(QStringLiteral("img-1"))
                ->sourcePath.startsWith(moved));
}

void TestAuraBoard::projectReportsMissingAsset()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath(QStringLiteral("image.png"));
    QVERIFY(!writePng(source, QSize(32, 32), QColor("#7E8C72")).isEmpty());
    const QString projectPath = dir.filePath(QStringLiteral("board.auraboard"));

    CanvasModel model;
    QVERIFY(model.insertItem(makeImage(QStringLiteral("img"), source)));
    ProjectManager project;
    BoardMeta meta;
    QString error;
    QVERIFY2(project.save(projectPath, model, meta, &error), qPrintable(error));

    QVERIFY(QFile::remove(dir.filePath(QStringLiteral("board.assets/img.png"))));

    CanvasModel loaded;
    QVERIFY2(project.load(projectPath, loaded, nullptr, &error), qPrintable(error));
    const CanvasItem *item = loaded.itemById(QStringLiteral("img"));
    QVERIFY(item);
    QVERIFY(item->assetMissing);
    QVERIFY(item->sourcePath.isEmpty());
}

void TestAuraBoard::projectRejectsInvalidSchema()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("future.auraboard"));

    QJsonObject root;
    root.insert(QStringLiteral("format"), QStringLiteral("auraboard"));
    root.insert(QStringLiteral("schemaVersion"), ProjectManager::kSchemaVersion + 1);
    root.insert(QStringLiteral("items"), QJsonArray());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QJsonDocument(root).toJson());
    file.close();

    CanvasModel model;
    QVERIFY(model.insertItem(makeNote(QStringLiteral("keep"))));
    ProjectManager project;
    QString error;
    QVERIFY(!project.load(path, model, nullptr, &error));
    QVERIFY(error.contains(QStringLiteral("schema version")));
    // A failed load must not clear the current board.
    QCOMPARE(model.count(), 1);
    QVERIFY(model.itemById(QStringLiteral("keep")));
}

void TestAuraBoard::projectRejectsMalformedJson()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("bad.auraboard"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("{ this is not json");
    file.close();

    CanvasModel model;
    ProjectManager project;
    QString error;
    QVERIFY(!project.load(path, model, nullptr, &error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(model.count(), 0);
}

void TestAuraBoard::imageProbeAcceptsPngAndRejectsGarbage()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString png = dir.filePath(QStringLiteral("ok.png"));
    QVERIFY(!writePng(png, QSize(120, 90), QColor("#DCE8D5")).isEmpty());

    const ImageManager::Probe good = ImageManager::probe(png);
    QVERIFY2(good.valid, qPrintable(good.error));
    QCOMPARE(good.size, QSize(120, 90));

    const QString garbage = dir.filePath(QStringLiteral("bad.png"));
    QFile file(garbage);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("not an image at all");
    file.close();
    const ImageManager::Probe bad = ImageManager::probe(garbage);
    QVERIFY(!bad.valid);
    QVERIFY(!bad.error.isEmpty());

    const QString missing = dir.filePath(QStringLiteral("missing.png"));
    QVERIFY(!ImageManager::probe(missing).valid);
    QVERIFY(ImageManager::isSupportedFile(QStringLiteral("a.webp")));
    QVERIFY(!ImageManager::isSupportedFile(QStringLiteral("a.txt")));
}

void TestAuraBoard::imageProbeHandlesWebpAndSvg()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    QImage source(96, 64, QImage::Format_ARGB32_Premultiplied);
    source.fill(QColor("#7E8C72"));
    const QString webp = dir.filePath(QStringLiteral("texture.webp"));
    QVERIFY(source.save(webp, "WEBP"));
    const ImageManager::Probe webpProbe = ImageManager::probe(webp);
    QVERIFY2(webpProbe.valid, qPrintable(webpProbe.error));
    QCOMPARE(webpProbe.size, QSize(96, 64));
    QCOMPARE(webpProbe.format, QStringLiteral("webp"));

    const QString svg = dir.filePath(QStringLiteral("shape.svg"));
    QFile file(svg);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"320\" height=\"200\">"
               "<rect width=\"320\" height=\"200\" fill=\"#B45F42\"/></svg>");
    file.close();
    const ImageManager::Probe svgProbe = ImageManager::probe(svg);
    QVERIFY2(svgProbe.valid, qPrintable(svgProbe.error));
    QCOMPARE(svgProbe.size, QSize(320, 200));
    QCOMPARE(svgProbe.format, QStringLiteral("svg"));
}

void TestAuraBoard::exportRendersFullBoardWithTransparency()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath(QStringLiteral("photo.png"));
    QVERIFY(!writePng(source, QSize(120, 80), QColor("#C97554")).isEmpty());

    QVector<CanvasItem> items;
    CanvasItem image = makeImage(QStringLiteral("img"), source);
    image.x = 40;
    image.y = 30;
    image.width = 240;
    image.height = 160;
    image.rotation = 20;
    items.append(image);

    CanvasItem note = makeNote();
    note.x = 300;
    note.y = 120;
    note.noteText = QStringLiteral("Line one\nLine two");
    items.append(note);

    QRectF bounds;
    for (const CanvasItem &item : std::as_const(items)) {
        const QRectF b = item.transformedBounds();
        bounds = bounds.isNull() ? b : bounds.united(b);
    }

    ExportOptions options;
    options.scale = 2.0;
    options.includeBackground = false;
    options.padding = 40;

    QImage image_out;
    QString error;
    QVERIFY2(ExportManager::renderBoard(items, bounds, options, &image_out, &error),
             qPrintable(error));
    QCOMPARE(image_out.size(),
             ExportManager::pixelSize(bounds, options));
    QVERIFY(!image_out.isNull());
    QVERIFY(image_out.hasAlphaChannel());
    // Sample the top-left padding area: it must be fully transparent.
    QCOMPARE(qAlpha(image_out.pixel(2, 2)), 0);
    // And the note area must contain ink.
    QVERIFY(image_out.pixelColor(image_out.width() / 2, image_out.height() / 2)
                .alpha()
            > 0);
}

void TestAuraBoard::exportRejectsEmptyBoard()
{
    QImage image;
    QString error;
    ExportOptions options;
    QVERIFY(!ExportManager::renderBoard({}, QRectF(), options, &image, &error));
    QVERIFY(!error.isEmpty());

    QVector<CanvasItem> items{makeNote()};
    QVERIFY(!ExportManager::renderBoard(items, QRectF(), options, &image, &error));
    QVERIFY(!error.isEmpty());
}

void TestAuraBoard::exportValidatesHugeDimensions()
{
    QVector<CanvasItem> items{makeNote()};
    ExportOptions options;
    options.scale = 8.0;
    options.padding = 100000;
    QImage image;
    QString error;
    QVERIFY(!ExportManager::renderBoard(items, QRectF(0, 0, 20000, 20000), options,
                                        &image, &error));
    QVERIFY(error.contains(QStringLiteral("too large")));
}

void TestAuraBoard::exportJpegIsOpaque()
{
    QVector<CanvasItem> items{makeNote()};
    ExportOptions options;
    options.format = QByteArrayLiteral("jpeg");
    options.includeBackground = false;
    options.scale = 1.0;
    QImage image;
    QString error;
    QVERIFY2(ExportManager::renderBoard(items, QRectF(20, 30, 260, 180), options,
                                        &image, &error),
             qPrintable(error));
    QCOMPARE(image.format(), QImage::Format_RGB32);
    QVERIFY(!image.hasAlphaChannel());
}

QTEST_MAIN(TestAuraBoard)
#include "tst_auraboard.moc"
