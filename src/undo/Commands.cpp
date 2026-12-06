/*
 * AuraBoard — undoable canvas commands.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "Commands.h"

#include "canvas/CanvasModel.h"

AddItemsCommand::AddItemsCommand(CanvasModel *model, QVector<CanvasItem> items,
                                 QStringList previousSelection, const QString &text)
    : QUndoCommand(text)
    , m_model(model)
    , m_items(std::move(items))
    , m_previousSelection(std::move(previousSelection))
{
}

void AddItemsCommand::redo()
{
    if (!m_model)
        return;
    for (const CanvasItem &item : std::as_const(m_items))
        m_model->insertItem(item);
    QStringList ids;
    ids.reserve(m_items.size());
    for (const CanvasItem &item : std::as_const(m_items))
        ids.append(item.id);
    m_model->setSelection(ids);
}

void AddItemsCommand::undo()
{
    if (!m_model)
        return;
    for (const CanvasItem &item : std::as_const(m_items))
        m_model->removeItemById(item.id);
    m_model->setSelection(m_previousSelection);
}

RemoveItemsCommand::RemoveItemsCommand(CanvasModel *model, QVector<Entry> entries,
                                       QStringList previousSelection, const QString &text)
    : QUndoCommand(text)
    , m_model(model)
    , m_entries(std::move(entries))
    , m_previousSelection(std::move(previousSelection))
{
}

void RemoveItemsCommand::redo()
{
    if (!m_model)
        return;
    for (const Entry &entry : std::as_const(m_entries))
        m_model->removeItemById(entry.item.id);
    m_model->clearSelection();
}

void RemoveItemsCommand::undo()
{
    if (!m_model)
        return;
    // Entries are stored in ascending index order.
    for (const Entry &entry : std::as_const(m_entries))
        m_model->insertItem(entry.item, entry.index);
    m_model->setSelection(m_previousSelection);
}

GeometryCommand::GeometryCommand(CanvasModel *model, QVector<CanvasItem> before,
                                 QVector<CanvasItem> after, const QString &text,
                                 bool alreadyApplied)
    : QUndoCommand(text)
    , m_model(model)
    , m_before(std::move(before))
    , m_after(std::move(after))
    , m_skipFirstRedo(alreadyApplied)
{
}

void GeometryCommand::apply(const QVector<CanvasItem> &items)
{
    if (!m_model)
        return;
    for (const CanvasItem &item : items) {
        m_model->updateItem(item, {CanvasModel::XRole, CanvasModel::YRole,
                                   CanvasModel::WidthRole, CanvasModel::HeightRole,
                                   CanvasModel::RotationRole});
    }
}

void GeometryCommand::redo()
{
    if (m_skipFirstRedo) {
        m_skipFirstRedo = false;
        return;
    }
    apply(m_after);
}

void GeometryCommand::undo()
{
    apply(m_before);
}

PropertyCommand::PropertyCommand(CanvasModel *model, QVector<CanvasItem> before,
                                 QVector<CanvasItem> after, const QString &text,
                                 bool alreadyApplied)
    : QUndoCommand(text)
    , m_model(model)
    , m_before(std::move(before))
    , m_after(std::move(after))
    , m_skipFirstRedo(alreadyApplied)
{
}

void PropertyCommand::apply(const QVector<CanvasItem> &items)
{
    if (!m_model)
        return;
    for (const CanvasItem &item : items)
        m_model->updateItem(item);
}

void PropertyCommand::redo()
{
    if (m_skipFirstRedo) {
        m_skipFirstRedo = false;
        return;
    }
    apply(m_after);
}

void PropertyCommand::undo()
{
    apply(m_before);
}

LayerOrderCommand::LayerOrderCommand(CanvasModel *model, QStringList before,
                                     QStringList after, const QString &text)
    : QUndoCommand(text)
    , m_model(model)
    , m_before(std::move(before))
    , m_after(std::move(after))
{
}

void LayerOrderCommand::redo()
{
    if (m_model)
        m_model->reorderToIds(m_after);
}

void LayerOrderCommand::undo()
{
    if (m_model)
        m_model->reorderToIds(m_before);
}
