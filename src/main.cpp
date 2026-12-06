/*
 * AuraBoard — application entry point.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "application/ApplicationController.h"
#include "canvas/CanvasGrid.h"
#include "canvas/CanvasModel.h"
#include "export/ExportManager.h"
#include "settings/SettingsManager.h"
#include "theme/ThemeController.h"
#include "undo/UndoManager.h"

#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>
#include <QtQml>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("AuraBoard"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("auraboard.org"));
    QCoreApplication::setApplicationName(QStringLiteral("AuraBoard"));
    QCoreApplication::setApplicationVersion(QStringLiteral(AURABOARD_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("org.auraboard.AuraBoard"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("AuraBoard"));

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    int fontId = QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/Roboto-Regular.ttf"));
    if (fontId < 0)
        qWarning("AuraBoard: could not load Roboto Regular");
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/Roboto-Medium.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/Roboto-Bold.ttf"));
    const int iconFontId =
        QFontDatabase::addApplicationFont(QStringLiteral(":/assets/fonts/MaterialIconsRound.ttf"));
    QString iconFamily = QStringLiteral("Material Icons Round");
    if (iconFontId >= 0) {
        const QStringList families = QFontDatabase::applicationFontFamilies(iconFontId);
        if (!families.isEmpty())
            iconFamily = families.first();
    }

    QGuiApplication::setFont(QFont(QStringLiteral("Roboto"), 10));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/assets/icons/auraboard.svg")));

    SettingsManager settings;
    ThemeController theme(&settings);
    theme.setIconFontFamily(iconFamily);
    CanvasModel canvasModel;
    UndoManager undo(&canvasModel);
    ExportManager exporter;
    ApplicationController controller(&settings, &theme, &canvasModel, &undo, &exporter);

    for (int i = 1; i < argc; ++i) {
        const QString argument = QString::fromLocal8Bit(argv[i]);
        if (!argument.startsWith(QLatin1Char('-'))
            && argument.endsWith(QLatin1String(".auraboard"), Qt::CaseInsensitive)) {
            controller.setInitialFile(argument);
            break;
        }
    }

    qmlRegisterType<CanvasGrid>("AuraBoard", 1, 0, "CanvasGrid");

    QQmlApplicationEngine engine;
    QQmlContext *context = engine.rootContext();
    context->setContextProperty(QStringLiteral("appController"), &controller);
    context->setContextProperty(QStringLiteral("canvasModel"), &canvasModel);
    context->setContextProperty(QStringLiteral("undoManager"), &undo);
    context->setContextProperty(QStringLiteral("settings"), &settings);
    context->setContextProperty(QStringLiteral("theme"), &theme);
    context->setContextProperty(QStringLiteral("exportManager"), &exporter);

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);

    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
