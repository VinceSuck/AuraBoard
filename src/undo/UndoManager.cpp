/*
 * AuraBoard — undo/redo stack and editing operations.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "UndoManager.h"

#include "Commands.h"
#include "canvas/CanvasModel.h"

#include <QColor>
#include <QSet>
#include <QtMath>
#include <limits>

UndoManager::UndoManager(CanvasModel *model, QObject *parent)
    : QObject(parent)
    , m_model(model)
{
    connect(&m_stack, &QUndoStack::canUndoChanged, this, &UndoManager::canUndoChanged);
    connect(&m_stack, &QUndoStack::canRedoChanged, this, &UndoManager::canRedoChanged);
    connect(&m_stack, &QUndoStack::undoTextChanged, this, &UndoManager::undoTextChanged);
    connect(&m_stack, &QUndoStack::redoTextChanged, this, &UndoManager::redoTextChanged);
    connect(&m_stack, &QUndoStack::cleanChanged, this, &UndoManager::cleanChanged);
}

bool UndoManager::canUndo() const
{
    return m_stack.canUndo();
}

bool UndoManager::canRedo() const
{
    return m_stack.canRedo();
}

QString UndoManager::undoText() const
{
    return m_stack.undoText();
}

QString UndoManager::redoText() const
{
    return m_stack.redoText();
}

bool UndoManager::isClean() const
{
    return m_stack.isClean();
}

void UndoManager::undo()
{
    if (m_stack.canUndo())
        m_stack.undo();
}

void UndoManager::redo()
{
    if (m_stack.canRedo())
        m_stack.redo();
}

void UndoManager::clear()
{
    m_stack.clear();
}

void UndoManager::setClean()
{
    m_stack.setClean();
}

void UndoManager::addItems(const QVector<CanvasItem> &items, const QString &text)
{
    if (!m_model || items.isEmpty())
        return;
    m_stack.push(new AddItemsCommand(m_model, items, m_model->selectedIds(), text));
}

QString UndoManager::addNoteAt(qreal centreX, qreal centreY, const QString &colour)
{
    if (!m_model)
        return {};
    CanvasItem note;
    note.id = m_model->newId(QStringLiteral("note"));
    note.type = CanvasItemType::Note;
    note.width = 260;
    note.height = 180;
    note.x = centreX - note.width / 2.0;
    note.y = centreY - note.height / 2.0;
    note.aspectLocked = false;
    note.noteFontFamily = QStringLiteral("Roboto");
    note.noteFontSize = 18;
    note.noteTextColor = QColor(QStringLiteral("#292824"));
    const QColor background(colour);
    note.noteBackgroundColor =
        background.isValid() ? background : QColor(QStringLiteral("#F6E7B2"));
    const QString id = note.id;
    m_stack.push(new AddItemsCommand(m_model, {note}, m_model->selectedIds(),
                                     tr("Add note")));
    return id;
}

void UndoManager::removeSelection()
{
    if (!m_model || !m_model->hasSelection())
        return;
    const QStringList selectedIds = m_model->selectedIds();
    const QSet<QString> selected(selectedIds.begin(), selectedIds.end());
    QVector<RemoveItemsCommand::Entry> entries;
    const auto &items = m_model->items();
    for (int i = 0; i < items.size(); ++i) {
        if (selected.contains(items.at(i).id))
            entries.append({i, items.at(i)});
    }
    if (entries.isEmpty())
        return;
    const QString text =
        entries.size() == 1 ? tr("Delete object") : tr("Delete objects");
    m_stack.push(new RemoveItemsCommand(m_model, entries, m_model->selectedIds(), text));
}

void UndoManager::duplicateSelection()
{
    if (!m_model || !m_model->hasSelection())
        return;
    QVector<CanvasItem> copies;
    for (const CanvasItem &item : m_model->items()) {
        if (!m_model->isSelected(item.id))
            continue;
        CanvasItem copy = item;
        copy.id = m_model->newId(item.isImage() ? QStringLiteral("img")
                                                : QStringLiteral("note"));
        copy.x += 28;
        copy.y += 28;
        copies.append(copy);
    }
    if (copies.isEmpty())
        return;
    const QString text =
        copies.size() == 1 ? tr("Duplicate object") : tr("Duplicate objects");
    m_stack.push(new AddItemsCommand(m_model, copies, m_model->selectedIds(), text));
}

void UndoManager::commitGeometryEdits(const QVariantList &beforeSnapshots)
{
    if (!m_model || beforeSnapshots.isEmpty())
        return;
    QVector<CanvasItem> before;
    QVector<CanvasItem> after;
    for (const QVariant &entry : beforeSnapshots) {
        const QVariantMap map = entry.toMap();
        const QString id = map.value(QStringLiteral("id")).toString();
        const CanvasItem *current = m_model->itemById(id);
        if (!current)
            continue;
        CanvasItem old = *current;
        old.x = map.value(QStringLiteral("x"), old.x).toDouble();
        old.y = map.value(QStringLiteral("y"), old.y).toDouble();
        old.width = map.value(QStringLiteral("width"), old.width).toDouble();
        old.height = map.value(QStringLiteral("height"), old.height).toDouble();
        old.rotation = map.value(QStringLiteral("rotation"), old.rotation).toDouble();
        if (sameGeometry(old, *current))
            continue;
        before.append(old);
        after.append(*current);
    }
    if (before.isEmpty())
        return;
    const QString text =
        before.size() == 1 ? tr("Transform object") : tr("Transform objects");
    pushGeometry(before, after, text, true);
}

void UndoManager::pushGeometry(const QVector<CanvasItem> &before,
                               const QVector<CanvasItem> &after, const QString &text,
                               bool alreadyApplied)
{
    m_stack.push(new GeometryCommand(m_model, before, after, text, alreadyApplied));
}

void UndoManager::setProperty(const QString &id, const QString &key,
                              const QVariant &value)
{
    if (!m_model)
        return;
    const CanvasItem *current = m_model->itemById(id);
    if (!current)
        return;
    CanvasItem after = *current;
    if (!setItemProperty(after, key, value, true) || sameItem(after, *current))
        return;
    const QString text = key.startsWith(QLatin1String("note")) ? tr("Edit note")
                                                               : tr("Change property");
    m_stack.push(new PropertyCommand(m_model, {*current}, {after}, text, false));
}

void UndoManager::commitProperty(const QString &id, const QString &key,
                                 const QVariant &oldValue)
{
    if (!m_model)
        return;
    const CanvasItem *current = m_model->itemById(id);
    if (!current)
        return;
    CanvasItem before = *current;
    if (!setItemProperty(before, key, oldValue, false) || sameItem(before, *current))
        return;
    const QString text = key.startsWith(QLatin1String("note")) ? tr("Edit note")
                                                               : tr("Change property");
    m_stack.push(new PropertyCommand(m_model, {before}, {*current}, text, true));
}

void UndoManager::commitNoteText(const QString &id, const QString &oldText)
{
    if (!m_model)
        return;
    const CanvasItem *current = m_model->itemById(id);
    if (!current || current->noteText == oldText)
        return;
    CanvasItem before = *current;
    before.noteText = oldText;
    m_stack.push(new PropertyCommand(m_model, {before}, {*current}, tr("Edit note"), true));
}

QVector<CanvasItem> UndoManager::selectedItemsInOrder() const
{
    QVector<CanvasItem> result;
    if (!m_model)
        return result;
    for (const CanvasItem &item : m_model->items()) {
        if (m_model->isSelected(item.id))
            result.append(item);
    }
    return result;
}

void UndoManager::layerForward()
{
    if (!m_model || !m_model->hasSelection())
        return;
    const QStringList before = [&] {
        QStringList ids;
        for (const auto &item : m_model->items())
            ids.append(item.id);
        return ids;
    }();
    QStringList after = before;
    const QStringList selectedIds = m_model->selectedIds();
    const QSet<QString> selected(selectedIds.begin(), selectedIds.end());
    for (int i = after.size() - 2; i >= 0; --i) {
        if (selected.contains(after.at(i)) && !selected.contains(after.at(i + 1)))
            after.swapItemsAt(i, i + 1);
    }
    if (after == before)
        return;
    m_stack.push(new LayerOrderCommand(m_model, before, after, tr("Bring forward")));
}

void UndoManager::layerBackward()
{
    if (!m_model || !m_model->hasSelection())
        return;
    const QStringList before = [&] {
        QStringList ids;
        for (const auto &item : m_model->items())
            ids.append(item.id);
        return ids;
    }();
    QStringList after = before;
    const QStringList selectedIds = m_model->selectedIds();
    const QSet<QString> selected(selectedIds.begin(), selectedIds.end());
    for (int i = 1; i < after.size(); ++i) {
        if (selected.contains(after.at(i)) && !selected.contains(after.at(i - 1)))
            after.swapItemsAt(i, i - 1);
    }
    if (after == before)
        return;
    m_stack.push(new LayerOrderCommand(m_model, before, after, tr("Send backward")));
}

void UndoManager::layerToFront()
{
    if (!m_model || !m_model->hasSelection())
        return;
    QStringList before;
    QStringList selectedIds;
    QStringList unselected;
    for (const auto &item : m_model->items()) {
        before.append(item.id);
        if (m_model->isSelected(item.id))
            selectedIds.append(item.id);
        else
            unselected.append(item.id);
    }
    QStringList after = unselected + selectedIds;
    if (after == before)
        return;
    m_stack.push(new LayerOrderCommand(m_model, before, after, tr("Bring to front")));
}

void UndoManager::layerToBack()
{
    if (!m_model || !m_model->hasSelection())
        return;
    QStringList before;
    QStringList selectedIds;
    QStringList unselected;
    for (const auto &item : m_model->items()) {
        before.append(item.id);
        if (m_model->isSelected(item.id))
            selectedIds.append(item.id);
        else
            unselected.append(item.id);
    }
    QStringList after = selectedIds + unselected;
    if (after == before)
        return;
    m_stack.push(new LayerOrderCommand(m_model, before, after, tr("Send to back")));
}

void UndoManager::nudge(qreal dx, qreal dy)
{
    if (!m_model || !m_model->hasSelection())
        return;
    QVector<CanvasItem> before;
    QVector<CanvasItem> after;
    for (const CanvasItem &item : selectedItemsInOrder()) {
        CanvasItem moved = item;
        moved.x += dx;
        moved.y += dy;
        before.append(item);
        after.append(moved);
    }
    if (before.isEmpty())
        return;
    pushGeometry(before, after, tr("Nudge objects"), false);
}

void UndoManager::alignSelection(const QString &mode)
{
    if (!m_model || m_model->selectionCount() < 2)
        return;
    QVector<CanvasItem> items = selectedItemsInOrder();
    if (items.size() < 2)
        return;

    qreal left = std::numeric_limits<qreal>::max();
    qreal top = std::numeric_limits<qreal>::max();
    qreal right = std::numeric_limits<qreal>::lowest();
    qreal bottom = std::numeric_limits<qreal>::lowest();
    for (const CanvasItem &item : std::as_const(items)) {
        left = qMin(left, item.x);
        top = qMin(top, item.y);
        right = qMax(right, item.x + item.width);
        bottom = qMax(bottom, item.y + item.height);
    }
    const qreal centreX = (left + right) / 2.0;
    const qreal centreY = (top + bottom) / 2.0;

    QVector<CanvasItem> after;
    bool changed = false;
    for (const CanvasItem &item : std::as_const(items)) {
        CanvasItem aligned = item;
        if (mode == QLatin1String("left"))
            aligned.x = left;
        else if (mode == QLatin1String("hcenter"))
            aligned.x = centreX - item.width / 2.0;
        else if (mode == QLatin1String("right"))
            aligned.x = right - item.width;
        else if (mode == QLatin1String("top"))
            aligned.y = top;
        else if (mode == QLatin1String("vcenter"))
            aligned.y = centreY - item.height / 2.0;
        else if (mode == QLatin1String("bottom"))
            aligned.y = bottom - item.height;
        else
            return;
        if (!sameGeometry(aligned, item))
            changed = true;
        after.append(aligned);
    }
    if (!changed)
        return;
    pushGeometry(items, after, tr("Align objects"), false);
}
