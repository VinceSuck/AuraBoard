/*
 * AuraBoard — .auraboard project serialization.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ProjectManager.h"

#include "canvas/CanvasModel.h"
#include "canvas/CanvasItem.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>
#include <QtMath>

namespace {

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

bool isFiniteNumber(const QJsonValue &value)
{
    return value.isDouble() && qIsFinite(value.toDouble());
}

QString colourToString(const QColor &colour)
{
    return colour.isValid() ? colour.name(QColor::HexArgb) : QString();
}

bool copyBytesAtomically(const QString &source, const QString &target, QString *error)
{
    QFile input(source);
    if (!input.open(QIODevice::ReadOnly)) {
        setError(error, ProjectManager::tr("Could not read “%1”: %2")
                            .arg(source, input.errorString()));
        return false;
    }
    QSaveFile output(target);
    if (!output.open(QIODevice::WriteOnly)) {
        setError(error, ProjectManager::tr("Could not write “%1”: %2")
                            .arg(target, output.errorString()));
        return false;
    }
    while (!input.atEnd()) {
        const QByteArray chunk = input.read(1024 * 1024);
        if (chunk.isEmpty() && input.error() != QFileDevice::NoError) {
            setError(error, ProjectManager::tr("Could not read “%1”: %2")
                                .arg(source, input.errorString()));
            return false;
        }
        if (output.write(chunk) != chunk.size()) {
            setError(error, ProjectManager::tr("Could not write “%1”: %2")
                                .arg(target, output.errorString()));
            return false;
        }
    }
    if (!output.commit()) {
        setError(error, ProjectManager::tr("Could not save “%1”: %2")
                            .arg(target, output.errorString()));
        return false;
    }
    return true;
}

QString safeFileStem(QString id)
{
    for (QChar &c : id) {
        if (!c.isLetterOrNumber() && c != QLatin1Char('-') && c != QLatin1Char('_'))
            c = QLatin1Char('-');
    }
    return id.isEmpty() ? QStringLiteral("image") : id;
}

QJsonObject noteToJson(const CanvasItem &item)
{
    QJsonObject note;
    note.insert(QStringLiteral("text"), item.noteText);
    note.insert(QStringLiteral("fontFamily"), item.noteFontFamily);
    note.insert(QStringLiteral("fontSize"), item.noteFontSize);
    note.insert(QStringLiteral("textColor"), colourToString(item.noteTextColor));
    note.insert(QStringLiteral("backgroundColor"),
                colourToString(item.noteBackgroundColor));
    QString alignment = QStringLiteral("left");
    if (item.noteAlignment & Qt::AlignHCenter)
        alignment = QStringLiteral("center");
    else if (item.noteAlignment & Qt::AlignRight)
        alignment = QStringLiteral("right");
    note.insert(QStringLiteral("alignment"), alignment);
    return note;
}

QJsonObject imageToJson(const CanvasItem &item)
{
    QJsonObject image;
    image.insert(QStringLiteral("asset"),
                 QDir::fromNativeSeparators(item.assetPath));
    image.insert(QStringLiteral("originalName"), item.originalName);
    image.insert(QStringLiteral("naturalWidth"), item.naturalSize.width());
    image.insert(QStringLiteral("naturalHeight"), item.naturalSize.height());
    image.insert(QStringLiteral("missing"), item.assetMissing);
    return image;
}

QJsonObject itemToJson(const CanvasItem &item, int z)
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), item.id);
    object.insert(QStringLiteral("type"),
                  item.isImage() ? QStringLiteral("image") : QStringLiteral("note"));
    object.insert(QStringLiteral("x"), item.x);
    object.insert(QStringLiteral("y"), item.y);
    object.insert(QStringLiteral("width"), item.width);
    object.insert(QStringLiteral("height"), item.height);
    object.insert(QStringLiteral("rotation"), item.rotation);
    object.insert(QStringLiteral("opacity"), item.opacity);
    object.insert(QStringLiteral("aspectLocked"), item.aspectLocked);
    object.insert(QStringLiteral("z"), z);
    if (item.isImage())
        object.insert(QStringLiteral("image"), imageToJson(item));
    else
        object.insert(QStringLiteral("note"), noteToJson(item));
    return object;
}

bool readColour(const QJsonValue &value, const QColor &fallback, QColor *out,
                const QString &field, int index, QString *error)
{
    if (value.isUndefined() || value.isNull()) {
        *out = fallback;
        return true;
    }
    const QColor colour(value.toString());
    if (!colour.isValid()) {
        setError(error, ProjectManager::tr("Item %1 has an invalid %2 colour.")
                            .arg(index + 1)
                            .arg(field));
        return false;
    }
    *out = colour;
    return true;
}

bool itemFromJson(const QJsonObject &object, int index, const QString &baseDir,
                  CanvasItem *item, QString *error)
{
    const QString id = object.value(QStringLiteral("id")).toString();
    if (id.isEmpty()) {
        setError(error, ProjectManager::tr("Item %1 has no id.").arg(index + 1));
        return false;
    }
    item->id = id;

    const QString type = object.value(QStringLiteral("type")).toString();
    if (type == QLatin1String("image")) {
        item->type = CanvasItemType::Image;
    } else if (type == QLatin1String("note")) {
        item->type = CanvasItemType::Note;
    } else {
        setError(error, ProjectManager::tr("Item %1 has an unknown type “%2”.")
                            .arg(index + 1)
                            .arg(type));
        return false;
    }

    const auto requireNumber = [&](const char *key, qreal *out) -> bool {
        const QJsonValue value = object.value(QLatin1String(key));
        if (!isFiniteNumber(value)) {
            setError(error, ProjectManager::tr("Item %1 has an invalid “%2” value.")
                                .arg(index + 1)
                                .arg(QLatin1String(key)));
            return false;
        }
        *out = value.toDouble();
        return true;
    };
    if (!requireNumber("x", &item->x) || !requireNumber("y", &item->y)
        || !requireNumber("width", &item->width)
        || !requireNumber("height", &item->height)) {
        return false;
    }
    if (item->width <= 0.0 || item->height <= 0.0 || item->width > 100000.0
        || item->height > 100000.0) {
        setError(error, ProjectManager::tr("Item %1 has an invalid size.").arg(index + 1));
        return false;
    }

    item->rotation = object.value(QStringLiteral("rotation")).toDouble(0.0);
    if (!qIsFinite(item->rotation)) {
        setError(error, ProjectManager::tr("Item %1 has an invalid rotation.").arg(index + 1));
        return false;
    }
    item->opacity = object.value(QStringLiteral("opacity")).toDouble(1.0);
    if (!qIsFinite(item->opacity)) {
        setError(error, ProjectManager::tr("Item %1 has an invalid opacity.").arg(index + 1));
        return false;
    }
    item->opacity = qBound<qreal>(0.0, item->opacity, 1.0);
    item->aspectLocked = object.value(QStringLiteral("aspectLocked")).toBool(true);

    if (item->isImage()) {
        const QJsonObject image = object.value(QStringLiteral("image")).toObject();
        item->assetPath =
            QDir::fromNativeSeparators(image.value(QStringLiteral("asset")).toString());
        item->originalName = image.value(QStringLiteral("originalName")).toString();
        item->naturalSize =
            QSize(image.value(QStringLiteral("naturalWidth")).toInt(),
                  image.value(QStringLiteral("naturalHeight")).toInt());

        if (!item->assetPath.isEmpty()) {
            const QString absolute =
                QDir(baseDir).absoluteFilePath(item->assetPath);
            if (QFileInfo::exists(absolute)) {
                item->sourcePath = QFileInfo(absolute).absoluteFilePath();
                item->assetMissing = false;
                if (item->originalName.isEmpty())
                    item->originalName = QFileInfo(absolute).fileName();
                if (!item->naturalSize.isValid()) {
                    QImageReader reader(absolute);
                    item->naturalSize = reader.size();
                    if (!item->naturalSize.isValid())
                        item->naturalSize = QSize(1, 1);
                }
            } else {
                item->sourcePath.clear();
                item->assetMissing = true;
            }
        } else {
            item->sourcePath.clear();
            item->assetMissing = true;
        }
    } else {
        const QJsonObject note = object.value(QStringLiteral("note")).toObject();
        item->noteText = note.value(QStringLiteral("text")).toString();
        item->noteFontFamily =
            note.value(QStringLiteral("fontFamily")).toString(QStringLiteral("Roboto"));
        if (item->noteFontFamily.trimmed().isEmpty())
            item->noteFontFamily = QStringLiteral("Roboto");
        const QJsonValue fontSize = note.value(QStringLiteral("fontSize"));
        item->noteFontSize = fontSize.isDouble() ? fontSize.toInt(18) : 18;
        if (item->noteFontSize < 8 || item->noteFontSize > 200) {
            setError(error,
                     ProjectManager::tr("Item %1 has an invalid note font size.")
                         .arg(index + 1));
            return false;
        }
        if (!readColour(note.value(QStringLiteral("textColor")), QColor("#292824"),
                        &item->noteTextColor, QStringLiteral("text"), index, error)
            || !readColour(note.value(QStringLiteral("backgroundColor")),
                           QColor("#F6E7B2"), &item->noteBackgroundColor,
                           QStringLiteral("background"), index, error)) {
            return false;
        }
        const QString alignment =
            note.value(QStringLiteral("alignment")).toString(QStringLiteral("left"));
        if (alignment == QLatin1String("left"))
            item->noteAlignment = Qt::AlignLeft;
        else if (alignment == QLatin1String("center"))
            item->noteAlignment = Qt::AlignHCenter;
        else if (alignment == QLatin1String("right"))
            item->noteAlignment = Qt::AlignRight;
        else {
            setError(error, ProjectManager::tr("Item %1 has an invalid note alignment.")
                                .arg(index + 1));
            return false;
        }
    }
    return true;
}

} // namespace

QString ProjectManager::assetsDirectoryName(const QString &filePath)
{
    QString base = QFileInfo(filePath).completeBaseName();
    if (base.isEmpty())
        base = QStringLiteral("board");
    return base + QStringLiteral(".assets");
}

QString ProjectManager::assetPathForImage(const QString &sourceFile, const QString &itemId)
{
    QFileInfo info(sourceFile);
    QString suffix = info.suffix().toLower();
    if (suffix.isEmpty())
        suffix = QStringLiteral("png");
    return safeFileStem(itemId) + QLatin1Char('.') + suffix;
}

bool ProjectManager::save(const QString &filePath, CanvasModel &model,
                          const BoardMeta &meta, QString *error) const
{
    if (filePath.isEmpty()) {
        setError(error, tr("No file name was provided."));
        return false;
    }
    const QFileInfo fileInfo(filePath);
    QDir projectDir = QDir(fileInfo.absolutePath());
    if (!projectDir.exists() && !QDir().mkpath(projectDir.absolutePath())) {
        setError(error, tr("Could not create the folder “%1”.").arg(projectDir.absolutePath()));
        return false;
    }

    const QString assetsName = assetsDirectoryName(filePath);
    const QString assetsAbs = projectDir.absoluteFilePath(assetsName);
    const QString assetsCanonical = QFileInfo(assetsAbs).canonicalFilePath();

    QVector<CanvasItem> items = model.items();
    QHash<QString, QString> sourceToAsset;
    QStringList createdDirectories;

    for (CanvasItem &item : items) {
        if (!item.isImage())
            continue;

        QString source = item.sourcePath;
        if (source.isEmpty() && !item.assetPath.isEmpty())
            source = projectDir.absoluteFilePath(item.assetPath);

        if (source.isEmpty() || !QFileInfo::exists(source)) {
            item.sourcePath.clear();
            item.assetMissing = true;
            continue;
        }

        const QFileInfo sourceInfo(source);
        const QString canonical = sourceInfo.canonicalFilePath();
        if (sourceToAsset.contains(canonical)) {
            item.assetPath = sourceToAsset.value(canonical);
            item.sourcePath = projectDir.absoluteFilePath(item.assetPath);
            item.assetMissing = false;
            continue;
        }

        QString relative;
        if (!assetsCanonical.isEmpty()
            && canonical.startsWith(assetsCanonical + QLatin1Char('/'))) {
            relative = projectDir.relativeFilePath(source);
        } else {
            if (!QDir().mkpath(assetsAbs)) {
                setError(error, tr("Could not create the assets folder “%1”.").arg(assetsAbs));
                return false;
            }
            const QString fileName = assetPathForImage(source, item.id);
            const QString target = QDir(assetsAbs).absoluteFilePath(fileName);
            if (QFileInfo(target).canonicalFilePath() != canonical) {
                if (!copyBytesAtomically(source, target, error))
                    return false;
            }
            relative = assetsName + QLatin1Char('/') + fileName;
        }
        relative = QDir::fromNativeSeparators(relative);
        sourceToAsset.insert(canonical, relative);
        item.assetPath = relative;
        item.sourcePath = projectDir.absoluteFilePath(relative);
        item.assetMissing = false;
    }

    QJsonObject board;
    board.insert(QStringLiteral("name"),
                 meta.name.trimmed().isEmpty() ? QStringLiteral("Untitled Board")
                                               : meta.name);
    board.insert(QStringLiteral("background"), meta.background);
    QJsonObject grid;
    grid.insert(QStringLiteral("visible"), meta.gridVisible);
    grid.insert(QStringLiteral("snap"), meta.snapEnabled);
    grid.insert(QStringLiteral("size"), meta.gridSize);
    board.insert(QStringLiteral("grid"), grid);

    QJsonArray jsonItems;
    for (int i = 0; i < items.size(); ++i)
        jsonItems.append(itemToJson(items.at(i), i));

    QJsonObject root;
    root.insert(QStringLiteral("format"), QStringLiteral("auraboard"));
    root.insert(QStringLiteral("schemaVersion"), kSchemaVersion);
    root.insert(QStringLiteral("generator"),
                QStringLiteral("AuraBoard %1").arg(QStringLiteral(AURABOARD_VERSION)));
    root.insert(QStringLiteral("savedAt"),
                QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    root.insert(QStringLiteral("assetsDirectory"), assetsName);
    root.insert(QStringLiteral("board"), board);
    root.insert(QStringLiteral("items"), jsonItems);

    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, tr("Could not open “%1” for writing: %2")
                            .arg(filePath, file.errorString()));
        return false;
    }
    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(payload) != payload.size()) {
        setError(error, tr("Could not write “%1”: %2").arg(filePath, file.errorString()));
        return false;
    }
    if (!file.commit()) {
        setError(error, tr("Could not save “%1”: %2").arg(filePath, file.errorString()));
        return false;
    }

    // Persist the portable asset references in the live model as well.
    for (const CanvasItem &item : std::as_const(items))
        model.updateItem(item);

    return true;
}

bool ProjectManager::load(const QString &filePath, CanvasModel &model, BoardMeta *meta,
                          QString *error) const
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, tr("Could not open “%1”: %2").arg(filePath, file.errorString()));
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        setError(error, tr("“%1” is not valid JSON: %2")
                            .arg(filePath, parseError.errorString()));
        return false;
    }
    if (!document.isObject()) {
        setError(error, tr("“%1” is not an AuraBoard project.").arg(filePath));
        return false;
    }
    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("format")).toString() != QLatin1String("auraboard")) {
        setError(error, tr("“%1” is not an AuraBoard project.").arg(filePath));
        return false;
    }
    const QJsonValue versionValue = root.value(QStringLiteral("schemaVersion"));
    if (!versionValue.isDouble()) {
        setError(error, tr("“%1” has no valid schema version.").arg(filePath));
        return false;
    }
    const int version = versionValue.toInt();
    if (version > kSchemaVersion) {
        setError(error,
                 tr("This board uses schema version %1, but this build of AuraBoard "
                    "supports up to version %2. Please update AuraBoard.")
                     .arg(version)
                     .arg(kSchemaVersion));
        return false;
    }
    if (version < 1) {
        setError(error, tr("“%1” uses an unsupported schema version (%2).")
                            .arg(filePath)
                            .arg(version));
        return false;
    }

    const QJsonObject board = root.value(QStringLiteral("board")).toObject();
    BoardMeta loadedMeta;
    loadedMeta.name =
        board.value(QStringLiteral("name")).toString(QStringLiteral("Untitled Board"));
    if (loadedMeta.name.trimmed().isEmpty())
        loadedMeta.name = QStringLiteral("Untitled Board");
    const QString background = board.value(QStringLiteral("background")).toString();
    if (!background.isEmpty() && !QColor(background).isValid()) {
        setError(error, tr("“%1” contains an invalid board background colour.")
                            .arg(filePath));
        return false;
    }
    loadedMeta.background = background;

    const QJsonObject grid = board.value(QStringLiteral("grid")).toObject();
    loadedMeta.gridVisible = grid.value(QStringLiteral("visible")).toBool(false);
    loadedMeta.snapEnabled = grid.value(QStringLiteral("snap")).toBool(true);
    const QJsonValue gridSize = grid.value(QStringLiteral("size"));
    loadedMeta.gridSize = gridSize.isDouble() ? gridSize.toDouble() : 24.0;
    if (!qIsFinite(loadedMeta.gridSize)) {
        setError(error, tr("“%1” contains an invalid grid size.").arg(filePath));
        return false;
    }
    loadedMeta.gridSize = qBound<qreal>(4.0, loadedMeta.gridSize, 400.0);

    const QJsonValue itemsValue = root.value(QStringLiteral("items"));
    if (!itemsValue.isArray()) {
        setError(error, tr("“%1” has no items array.").arg(filePath));
        return false;
    }
    const QJsonArray array = itemsValue.toArray();
    const QString baseDir = QFileInfo(filePath).absolutePath();
    QVector<CanvasItem> items;
    items.reserve(array.size());
    QSet<QString> ids;
    for (int i = 0; i < array.size(); ++i) {
        if (!array.at(i).isObject()) {
            setError(error, tr("Item %1 is not an object.").arg(i + 1));
            return false;
        }
        CanvasItem item;
        if (!itemFromJson(array.at(i).toObject(), i, baseDir, &item, error))
            return false;
        if (ids.contains(item.id)) {
            setError(error, tr("“%1” contains duplicate object ids.").arg(filePath));
            return false;
        }
        ids.insert(item.id);
        items.append(item);
    }

    model.setItems(items);
    if (meta)
        *meta = loadedMeta;
    return true;
}
