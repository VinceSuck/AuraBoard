/*
 * AuraBoard — canvas object model.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "CanvasModel.h"

#include <QSet>
#include <QUrl>
#include <QUuid>
#include <QtMath>

namespace {
QVector<int> allRoles()
{
    QVector<int> roles;
    for (int r = CanvasModel::ItemIdRole; r <= CanvasModel::ZRole; ++r)
        roles.append(r);
    return roles;
}

QVector<int> geometryRoles()
{
    return {CanvasModel::XRole, CanvasModel::YRole, CanvasModel::WidthRole,
            CanvasModel::HeightRole, CanvasModel::RotationRole};
}

QString alignmentName(int alignment)
{
    if (alignment & Qt::AlignHCenter)
        return QStringLiteral("center");
    if (alignment & Qt::AlignRight)
        return QStringLiteral("right");
    return QStringLiteral("left");
}
} // namespace

CanvasModel::CanvasModel(QObject *parent)
    : QAbstractListModel(parent)
{
    connect(this, &QAbstractItemModel::rowsInserted, this, [this] {
        emit countChanged();
        emit imageCountChanged();
        emit noteCountChanged();
        emit contentBoundsChanged();
    });
    connect(this, &QAbstractItemModel::rowsRemoved, this, [this] {
        emit countChanged();
        emit imageCountChanged();
        emit noteCountChanged();
        emit contentBoundsChanged();
    });
    connect(this, &QAbstractItemModel::modelReset, this, [this] {
        emit countChanged();
        emit imageCountChanged();
        emit noteCountChanged();
        emit contentBoundsChanged();
    });
    connect(this, &QAbstractItemModel::dataChanged, this, [this] {
        emit selectedItemDataChanged();
        emit contentBoundsChanged();
    });
}

int CanvasModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant CanvasModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return {};
    const CanvasItem &item = m_items.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
        return itemDisplayName(item);
    case ItemIdRole:
        return item.id;
    case ItemTypeRole:
        return item.isImage() ? QStringLiteral("image") : QStringLiteral("note");
    case XRole:
        return item.x;
    case YRole:
        return item.y;
    case WidthRole:
        return item.width;
    case HeightRole:
        return item.height;
    case RotationRole:
        return item.rotation;
    case OpacityRole:
        return item.opacity;
    case SelectedRole:
        return m_selection.contains(item.id);
    case AspectLockedRole:
        return item.aspectLocked;
    case ImageSourceRole:
        if (item.isImage() && !item.assetMissing && !item.sourcePath.isEmpty())
            return QUrl::fromLocalFile(item.sourcePath).toString();
        return QString();
    case ImageNameRole:
        return item.originalName;
    case NaturalWidthRole:
        return item.naturalSize.width();
    case NaturalHeightRole:
        return item.naturalSize.height();
    case AssetMissingRole:
        return item.assetMissing;
    case NoteTextRole:
        return item.noteText;
    case NoteFontFamilyRole:
        return item.noteFontFamily;
    case NoteFontSizeRole:
        return item.noteFontSize;
    case NoteTextColorRole:
        return item.noteTextColor;
    case NoteBackgroundColorRole:
        return item.noteBackgroundColor;
    case NoteAlignmentRole:
        return alignmentName(item.noteAlignment);
    case EditingRole:
        return item.id == m_editingId;
    case ZRole:
        return index.row();
    default:
        return {};
    }
}

QHash<int, QByteArray> CanvasModel::roleNames() const
{
    return {
        {ItemIdRole, "itemId"},
        {ItemTypeRole, "itemType"},
        {XRole, "x"},
        {YRole, "y"},
        {WidthRole, "width"},
        {HeightRole, "height"},
        {RotationRole, "rotation"},
        {OpacityRole, "opacity"},
        {SelectedRole, "selected"},
        {AspectLockedRole, "aspectLocked"},
        {ImageSourceRole, "imageSource"},
        {ImageNameRole, "imageName"},
        {NaturalWidthRole, "naturalWidth"},
        {NaturalHeightRole, "naturalHeight"},
        {AssetMissingRole, "assetMissing"},
        {NoteTextRole, "noteText"},
        {NoteFontFamilyRole, "noteFontFamily"},
        {NoteFontSizeRole, "noteFontSize"},
        {NoteTextColorRole, "noteTextColor"},
        {NoteBackgroundColorRole, "noteBackgroundColor"},
        {NoteAlignmentRole, "noteAlignment"},
        {EditingRole, "editing"},
        {ZRole, "z"},
    };
}

int CanvasModel::imageCount() const
{
    int n = 0;
    for (const auto &item : m_items)
        n += item.isImage() ? 1 : 0;
    return n;
}

int CanvasModel::noteCount() const
{
    return int(m_items.size()) - imageCount();
}

QString CanvasModel::primaryId() const
{
    return m_selection.isEmpty() ? QString() : m_selection.last();
}

QRectF CanvasModel::selectionBounds() const
{
    QRectF bounds;
    for (const QString &id : m_selection) {
        if (const CanvasItem *item = itemById(id)) {
            const QRectF b = item->transformedBounds();
            bounds = bounds.isNull() ? b : bounds.united(b);
        }
    }
    return bounds;
}

QRectF CanvasModel::contentBounds() const
{
    QRectF bounds;
    for (const auto &item : m_items) {
        const QRectF b = item.transformedBounds();
        bounds = bounds.isNull() ? b : bounds.united(b);
    }
    return bounds;
}

const CanvasItem *CanvasModel::itemById(const QString &id) const
{
    for (const auto &item : m_items) {
        if (item.id == id)
            return &item;
    }
    return nullptr;
}

int CanvasModel::rowForId(const QString &id) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).id == id)
            return i;
    }
    return -1;
}

bool CanvasModel::insertItem(const CanvasItem &item, int index)
{
    if (item.id.isEmpty() || rowForId(item.id) >= 0)
        return false;
    if (index < 0 || index > m_items.size())
        index = int(m_items.size());
    beginInsertRows(QModelIndex(), index, index);
    m_items.insert(index, item);
    endInsertRows();
    return true;
}

bool CanvasModel::removeItemById(const QString &id)
{
    const int row = rowForId(id);
    if (row < 0)
        return false;

    const QStringList before = m_selection;
    if (m_editingId == id)
        setEditingId(QString());

    beginRemoveRows(QModelIndex(), row, row);
    m_items.removeAt(row);
    endRemoveRows();

    QStringList after;
    for (const QString &sid : before) {
        if (rowForId(sid) >= 0)
            after.append(sid);
    }
    if (before != after) {
        m_selection = after;
        emitSelectionRoleChanges(before, after);
        emit selectionChanged();
        emit selectedItemDataChanged();
    }
    return true;
}

bool CanvasModel::updateItem(const CanvasItem &item, const QVector<int> &roles)
{
    const int row = rowForId(item.id);
    if (row < 0)
        return false;
    if (sameItem(m_items.at(row), item))
        return false;
    m_items[row] = item;
    const QModelIndex idx = index(row, 0);
    emit dataChanged(idx, idx, roles.isEmpty() ? allRoles() : roles);
    return true;
}

void CanvasModel::setItems(const QVector<CanvasItem> &items)
{
    beginResetModel();
    m_items.clear();
    QSet<QString> seen;
    for (const auto &item : items) {
        if (item.id.isEmpty() || seen.contains(item.id))
            continue;
        seen.insert(item.id);
        m_items.append(item);
    }
    m_selection.clear();
    m_editingId.clear();
    endResetModel();
    emit selectionChanged();
    emit selectedItemDataChanged();
    emit editingIdChanged();
}

void CanvasModel::clearItems()
{
    if (m_items.isEmpty() && m_selection.isEmpty())
        return;
    beginResetModel();
    m_items.clear();
    m_selection.clear();
    m_editingId.clear();
    endResetModel();
    emit selectionChanged();
    emit selectedItemDataChanged();
    emit editingIdChanged();
}

bool CanvasModel::reorderToIds(const QStringList &ids)
{
    if (ids.size() != m_items.size())
        return false;
    QHash<QString, CanvasItem> byId;
    for (const auto &item : m_items)
        byId.insert(item.id, item);
    QSet<QString> seen;
    QVector<CanvasItem> reordered;
    reordered.reserve(ids.size());
    for (const QString &id : ids) {
        if (!byId.contains(id) || seen.contains(id))
            return false;
        seen.insert(id);
        reordered.append(byId.value(id));
    }
    if (seen.size() != byId.size())
        return false;
    beginResetModel();
    m_items = reordered;
    endResetModel();
    emit selectedItemDataChanged();
    return true;
}

void CanvasModel::touchSelection()
{
    emitSelectionRoleChanges(m_selection, m_selection);
    emit selectionChanged();
    emit selectedItemDataChanged();
}

void CanvasModel::emitSelectionRoleChanges(const QStringList &before, const QStringList &after)
{
    QSet<QString> ids(before.begin(), before.end());
    for (const QString &id : after)
        ids.insert(id);
    for (const QString &id : std::as_const(ids)) {
        const int row = rowForId(id);
        if (row < 0)
            continue;
        const QModelIndex idx = index(row, 0);
        emit dataChanged(idx, idx, {SelectedRole});
    }
}

void CanvasModel::setSelection(const QStringList &ids)
{
    QStringList normalised;
    for (const QString &id : ids) {
        if (!normalised.contains(id) && itemById(id))
            normalised.append(id);
    }
    if (normalised == m_selection)
        return;
    const QStringList before = m_selection;
    m_selection = normalised;
    emitSelectionRoleChanges(before, m_selection);
    emit selectionChanged();
    emit selectedItemDataChanged();
}

void CanvasModel::selectOnly(const QString &id)
{
    if (!itemById(id))
        return;
    setSelection({id});
}

void CanvasModel::toggleSelection(const QString &id)
{
    if (!itemById(id))
        return;
    QStringList selection = m_selection;
    if (selection.contains(id))
        selection.removeAll(id);
    else
        selection.append(id);
    setSelection(selection);
}

void CanvasModel::selectAll()
{
    QStringList ids;
    ids.reserve(m_items.size());
    for (const auto &item : m_items)
        ids.append(item.id);
    setSelection(ids);
}

void CanvasModel::clearSelection()
{
    setSelection({});
}

bool CanvasModel::isSelected(const QString &id) const
{
    return m_selection.contains(id);
}

QString CanvasModel::itemAt(qreal x, qreal y) const
{
    const QPointF point(x, y);
    for (int i = int(m_items.size()) - 1; i >= 0; --i) {
        const CanvasItem &item = m_items.at(i);
        if (item.opacity < 0.02)
            continue;
        if (item.containsWorldPoint(point))
            return item.id;
    }
    return {};
}

QStringList CanvasModel::itemsInRect(qreal x, qreal y, qreal width, qreal height) const
{
    QRectF rect(QPointF(x, y), QSizeF(width, height));
    rect = rect.normalized();
    QStringList ids;
    for (const auto &item : m_items) {
        if (item.transformedBounds().intersects(rect))
            ids.append(item.id);
    }
    return ids;
}

QVariantList CanvasModel::geometrySnapshots(const QStringList &ids) const
{
    QVariantList list;
    for (const QString &id : ids) {
        if (const CanvasItem *item = itemById(id)) {
            QVariantMap map;
            map.insert(QStringLiteral("id"), item->id);
            map.insert(QStringLiteral("x"), item->x);
            map.insert(QStringLiteral("y"), item->y);
            map.insert(QStringLiteral("width"), item->width);
            map.insert(QStringLiteral("height"), item->height);
            map.insert(QStringLiteral("rotation"), item->rotation);
            list.append(map);
        }
    }
    return list;
}

QVariantList CanvasModel::allGeometrySnapshots() const
{
    QVariantList list;
    list.reserve(m_items.size());
    for (const auto &item : m_items) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), item.id);
        map.insert(QStringLiteral("type"),
                   item.isImage() ? QStringLiteral("image") : QStringLiteral("note"));
        map.insert(QStringLiteral("x"), item.x);
        map.insert(QStringLiteral("y"), item.y);
        map.insert(QStringLiteral("width"), item.width);
        map.insert(QStringLiteral("height"), item.height);
        map.insert(QStringLiteral("rotation"), item.rotation);
        list.append(map);
    }
    return list;
}

QVariantMap CanvasModel::itemSnapshot(const QString &id) const
{
    QVariantMap map;
    const CanvasItem *found = itemById(id);
    if (!found)
        return map;
    const CanvasItem &item = *found;
    map.insert(QStringLiteral("id"), item.id);
    map.insert(QStringLiteral("type"), item.isImage() ? QStringLiteral("image")
                                                     : QStringLiteral("note"));
    map.insert(QStringLiteral("x"), item.x);
    map.insert(QStringLiteral("y"), item.y);
    map.insert(QStringLiteral("width"), item.width);
    map.insert(QStringLiteral("height"), item.height);
    map.insert(QStringLiteral("rotation"), item.rotation);
    map.insert(QStringLiteral("opacity"), item.opacity);
    map.insert(QStringLiteral("aspectLocked"), item.aspectLocked);
    map.insert(QStringLiteral("z"), rowForId(item.id));
    map.insert(QStringLiteral("selected"), m_selection.contains(item.id));
    map.insert(QStringLiteral("imageSource"), item.sourcePath);
    map.insert(QStringLiteral("assetPath"), item.assetPath);
    map.insert(QStringLiteral("imageName"), item.originalName);
    map.insert(QStringLiteral("naturalWidth"), item.naturalSize.width());
    map.insert(QStringLiteral("naturalHeight"), item.naturalSize.height());
    map.insert(QStringLiteral("assetMissing"), item.assetMissing);
    map.insert(QStringLiteral("noteText"), item.noteText);
    map.insert(QStringLiteral("noteFontFamily"), item.noteFontFamily);
    map.insert(QStringLiteral("noteFontSize"), item.noteFontSize);
    map.insert(QStringLiteral("noteTextColor"), item.noteTextColor);
    map.insert(QStringLiteral("noteBackgroundColor"), item.noteBackgroundColor);
    map.insert(QStringLiteral("noteAlignment"), alignmentName(item.noteAlignment));
    return map;
}

QVariantMap CanvasModel::selectedItemData() const
{
    QVariantMap map;
    if (m_selection.isEmpty())
        return map;
    const CanvasItem *found = itemById(primaryId());
    if (!found)
        return map;
    const CanvasItem &item = *found;
    map = itemSnapshot(item.id);
    map.insert(QStringLiteral("selectionCount"), m_selection.size());
    map.insert(QStringLiteral("selectionX"), selectionBounds().x());
    map.insert(QStringLiteral("selectionY"), selectionBounds().y());
    map.insert(QStringLiteral("selectionWidth"), selectionBounds().width());
    map.insert(QStringLiteral("selectionHeight"), selectionBounds().height());
    return map;
}

bool CanvasModel::setGeometryLive(const QString &id, qreal x, qreal y, qreal width,
                                  qreal height, qreal rotation)
{
    const int row = rowForId(id);
    if (row < 0)
        return false;
    CanvasItem &item = m_items[row];
    const qreal w = qMax<qreal>(12.0, width);
    const qreal h = qMax<qreal>(12.0, height);
    if (qAbs(item.x - x) < 0.0001 && qAbs(item.y - y) < 0.0001
        && qAbs(item.width - w) < 0.0001 && qAbs(item.height - h) < 0.0001
        && qAbs(item.rotation - rotation) < 0.0001) {
        return false;
    }
    item.x = x;
    item.y = y;
    item.width = w;
    item.height = h;
    item.rotation = rotation;
    const QModelIndex idx = index(row, 0);
    emit dataChanged(idx, idx, geometryRoles());
    return true;
}

bool CanvasModel::setNoteTextLive(const QString &id, const QString &text)
{
    const int row = rowForId(id);
    if (row < 0)
        return false;
    if (m_items[row].noteText == text)
        return false;
    m_items[row].noteText = text;
    const QModelIndex idx = index(row, 0);
    emit dataChanged(idx, idx, {NoteTextRole});
    return true;
}

bool CanvasModel::setPropertyLive(const QString &id, const QString &key,
                                  const QVariant &value)
{
    const int row = rowForId(id);
    if (row < 0)
        return false;
    CanvasItem changed = m_items.at(row);
    if (!setItemProperty(changed, key, value, false))
        return false;
    return updateItem(changed, {});
}

void CanvasModel::beginNoteEdit(const QString &id)
{
    const CanvasItem *item = itemById(id);
    if (!item || !item->isNote())
        return;
    if (!m_selection.contains(id))
        selectOnly(id);
    setEditingId(id);
}

void CanvasModel::endNoteEdit()
{
    setEditingId(QString());
}

QString CanvasModel::newId(const QString &prefix) const
{
    return prefix + QLatin1Char('-')
           + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

void CanvasModel::setEditingId(const QString &id)
{
    if (id == m_editingId)
        return;
    const int oldRow = rowForId(m_editingId);
    m_editingId = id;
    if (oldRow >= 0) {
        const QModelIndex idx = index(oldRow, 0);
        emit dataChanged(idx, idx, {EditingRole});
    }
    const int newRow = rowForId(id);
    if (newRow >= 0) {
        const QModelIndex idx = index(newRow, 0);
        emit dataChanged(idx, idx, {EditingRole});
    }
    emit editingIdChanged();
}
