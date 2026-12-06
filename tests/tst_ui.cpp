/*
 * AuraBoard — UI smoke tests: real QML frontend, shortcuts and wiring.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "application/ApplicationController.h"
#include "canvas/CanvasGrid.h"
#include "canvas/CanvasModel.h"
#include "export/ExportManager.h"
#include "settings/SettingsManager.h"
#include "theme/ThemeController.h"
#include "undo/UndoManager.h"

#include <QFileInfo>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

class UiTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void noteEditingFromKeyboard();
    void selectionDeleteUndo();
    void resizeAndRotateFromCanvas();
    void dirtyPromptCancelsNewBoard();
    void projectRoundTripAndExport();
    void themeSwitching();
    void cleanupTestCase();

private:
    SettingsManager settings;
    ThemeController theme{&settings};
    CanvasModel model;
    UndoManager undo{&model};
    ExportManager exporter;
    ApplicationController controller{&settings, &theme, &model, &undo, &exporter};
    QQmlApplicationEngine *engine = nullptr;
    QQuickWindow *window = nullptr;
};

void UiTest::initTestCase()
{
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/Roboto-Regular.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/Roboto-Medium.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/Roboto-Bold.ttf"));
    const int iconId =
        QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/MaterialIconsRound.ttf"));
    QString iconFamily = QStringLiteral("Material Icons Round");
    if (iconId >= 0) {
        const QStringList families = QFontDatabase::applicationFontFamilies(iconId);
        if (!families.isEmpty())
            iconFamily = families.first();
    }
    theme.setIconFontFamily(iconFamily);
    QGuiApplication::setFont(QFont(QStringLiteral("Roboto"), 10));

    qmlRegisterType<CanvasGrid>("AuraBoard", 1, 0, "CanvasGrid");
    engine = new QQmlApplicationEngine(this);
    QQmlContext *context = engine->rootContext();
    context->setContextProperty(QStringLiteral("appController"), &controller);
    context->setContextProperty(QStringLiteral("canvasModel"), &model);
    context->setContextProperty(QStringLiteral("undoManager"), &undo);
    context->setContextProperty(QStringLiteral("settings"), &settings);
    context->setContextProperty(QStringLiteral("theme"), &theme);
    context->setContextProperty(QStringLiteral("exportManager"), &exporter);
    engine->load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    QVERIFY2(!engine->rootObjects().isEmpty(), "Main.qml failed to load");
    window = qobject_cast<QQuickWindow *>(engine->rootObjects().constFirst());
    QVERIFY(window);
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QVERIFY(window->findChild<QQuickItem *>(QStringLiteral("canvasView")));
}

void UiTest::noteEditingFromKeyboard()
{
    controller.newBoard();
    QCOMPARE(model.count(), 0);

    QTest::keyClick(window, Qt::Key_N);
    QTRY_COMPARE(model.count(), 1);
    const QString id = model.primaryId();
    QVERIFY(!id.isEmpty());
    QTRY_COMPARE(model.editingId(), id);

    for (const QChar ch : QStringLiteral("Hello moodboard"))
        QTest::keyClick(window, ch.toLatin1());
    QCOMPARE(model.itemById(id)->noteText, QStringLiteral("Hello moodboard"));

    QTest::keyClick(window, Qt::Key_Escape);
    QTRY_VERIFY(model.editingId().isEmpty());
    QTRY_VERIFY(undo.canUndo());
    QCOMPARE(model.itemById(id)->noteText, QStringLiteral("Hello moodboard"));

    QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(model.itemById(id)->noteText, QString());
    QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(model.itemById(id)->noteText, QStringLiteral("Hello moodboard"));
}

void UiTest::selectionDeleteUndo()
{
    const int before = model.count();
    QVERIFY(before >= 1);

    QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
    QCOMPARE(model.selectionCount(), model.count());

    QTest::keyClick(window, Qt::Key_Delete);
    QCOMPARE(model.count(), 0);

    QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(model.count(), before);

    QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(model.count(), 0);
    QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(model.count(), before);
}

void UiTest::resizeAndRotateFromCanvas()
{
    controller.newBoard();
    QCOMPARE(model.count(), 0);

    const QString id = undo.addNoteAt(200, 150, QStringLiteral("#DCE8D5"));
    undo.setClean();
    model.selectOnly(id);
    QCOMPARE(model.selectionCount(), 1);
    QCOMPARE(model.primaryId(), id);

    // Resize and rotate through the same geometry commit path the canvas
    // handles use (live geometry followed by an undoable commit).
    const QVariantList before = model.geometrySnapshots({id});
    QVERIFY(model.setGeometryLive(id, 150, 100, 240, 180, 30));
    undo.commitGeometryEdits(before);

    const CanvasItem *item = model.itemById(id);
    QVERIFY(item);
    QCOMPARE(item->width, 240.0);
    QCOMPARE(item->height, 180.0);
    QCOMPARE(item->rotation, 30.0);

    // Undo reverts both the resize and the rotation; redo reapplies them.
    undo.undo();
    const CanvasItem *restored = model.itemById(id);
    QVERIFY(restored);
    QCOMPARE(restored->width, 260.0);
    QCOMPARE(restored->height, 180.0);
    QCOMPARE(restored->rotation, 0.0);
    QCOMPARE(restored->x, 70.0);
    QCOMPARE(restored->y, 60.0);

    undo.redo();
    const CanvasItem *committed = model.itemById(id);
    QVERIFY(committed);
    QCOMPARE(committed->width, 240.0);
    QCOMPARE(committed->height, 180.0);
    QCOMPARE(committed->rotation, 30.0);
    QCOMPARE(committed->x, 150.0);
    QCOMPARE(committed->y, 100.0);
}

void UiTest::dirtyPromptCancelsNewBoard()
{
    controller.newBoard();
    QCOMPARE(model.count(), 0);

    // A real edit makes the board dirty, so creating a new board prompts.
    const QString id = undo.addNoteAt(150, 120, QStringLiteral("#DCE8D5"));
    QCOMPARE(model.count(), 1);

    QTest::keyClick(window, Qt::Key_N, Qt::ControlModifier);
    auto *dialog = window->findChild<QObject *>(QStringLiteral("saveChangesDialog"));
    QVERIFY(dialog);
    QTRY_VERIFY(dialog->property("opened").toBool());
    QMetaObject::invokeMethod(dialog, "close");
    QTRY_VERIFY(!dialog->property("opened").toBool());

    // Cancelling the prompt must leave the current board untouched.
    QCOMPARE(model.count(), 1);
}

void UiTest::projectRoundTripAndExport()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    controller.newBoard();
    QCOMPARE(model.count(), 0);

    QImage source(240, 160, QImage::Format_ARGB32_Premultiplied);
    source.fill(QColor(QStringLiteral("#b45f42")));
    const QString imagePath = dir.filePath(QStringLiteral("source.png"));
    QVERIFY(source.save(imagePath));
    // Keep a sticky note in the board so the round trip covers notes as well.
    QVERIFY(!undo.addNoteAt(300, 240, QStringLiteral("#F6E7B2")).isEmpty());

    const QVariantList urls{QUrl::fromLocalFile(imagePath).toString()};
    QCOMPARE(controller.importFiles(urls, 0, 0), 1);

    const QString project = dir.filePath(QStringLiteral("ui.auraboard"));
    QVERIFY(controller.saveAs(project));
    QVERIFY(QFileInfo::exists(project));
    QVERIFY(QFileInfo::exists(dir.filePath(QStringLiteral("ui.assets"))));

    const QString png = dir.filePath(QStringLiteral("ui.png"));
    QSignalSpy finished(&exporter, &ExportManager::exportFinished);
    QSignalSpy failed(&exporter, &ExportManager::exportFailed);
    controller.exportBoard(png, QStringLiteral("png"), 2.0, true, 92);
    QTRY_VERIFY_WITH_TIMEOUT(finished.count() + failed.count() > 0, 8000);
    QCOMPARE(failed.count(), 0);
    QCOMPARE(finished.count(), 1);
    QCOMPARE(QImage(png).size(), controller.exportPixelSize(2.0));

    const QString jpg = dir.filePath(QStringLiteral("ui.jpg"));
    QSignalSpy jpgDone(&exporter, &ExportManager::exportFinished);
    controller.exportBoard(jpg, QStringLiteral("jpeg"), 1.0, false, 80);
    QTRY_VERIFY_WITH_TIMEOUT(jpgDone.count() >= 1, 8000);
    QVERIFY(QFileInfo::exists(jpg));
    QVERIFY(!QImage(jpg).isNull());

    controller.newBoard();
    QCOMPARE(model.count(), 0);
    QVERIFY(controller.openFile(project));
    QTRY_COMPARE(model.count(), 2); // the note plus the imported image
}

void UiTest::themeSwitching()
{
    QVERIFY(!theme.dark());
    settings.setThemeMode(QStringLiteral("dark"));
    QTRY_VERIFY(theme.dark());
    QVERIFY(theme.canvas().lightness() < 100);
    settings.setThemeMode(QStringLiteral("light"));
    QTRY_VERIFY(!theme.dark());
    QVERIFY(theme.canvas().lightness() > 150);
    settings.setThemeMode(QStringLiteral("system"));
}

void UiTest::cleanupTestCase()
{
    // Tear down QML before the context objects it binds to go away.
    delete engine;
    engine = nullptr;
    window = nullptr;
}

int main(int argc, char *argv[])
{
    QStandardPaths::setTestModeEnabled(true);
    QGuiApplication app(argc, argv);
    UiTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_ui.moc"
