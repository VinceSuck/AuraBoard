/*
 * AuraBoard — undoable canvas commands.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "canvas/CanvasItem.h"

#include <QStringList>
#include <QUndoCommand>
#include <QVector>

class CanvasModel;

class AddItemsCommand : public QUndoCommand
{
public:
    AddItemsCommand(CanvasModel *model, QVector<CanvasItem> items,
                    QStringList previousSelection, const QString &text);
    void redo() override;
    void undo() override;

private:
    CanvasModel *m_model = nullptr;
    QVector<CanvasItem> m_items;
    QStringList m_previousSelection;
};

class RemoveItemsCommand : public QUndoCommand
{
public:
    struct Entry
    {
        int index = -1;
        CanvasItem item;
    };
    RemoveItemsCommand(CanvasModel *model, QVector<Entry> entries,
                       QStringList previousSelection, const QString &text);
    void redo() override;
    void undo() override;

private:
    CanvasModel *m_model = nullptr;
    QVector<Entry> m_entries;
    QStringList m_previousSelection;
};

class GeometryCommand : public QUndoCommand
{
public:
    GeometryCommand(CanvasModel *model, QVector<CanvasItem> before,
                    QVector<CanvasItem> after, const QString &text,
                    bool alreadyApplied = false);
    void redo() override;
    void undo() override;

private:
    void apply(const QVector<CanvasItem> &items);
    CanvasModel *m_model = nullptr;
    QVector<CanvasItem> m_before;
    QVector<CanvasItem> m_after;
    bool m_skipFirstRedo = false;
};

class PropertyCommand : public QUndoCommand
{
public:
    PropertyCommand(CanvasModel *model, QVector<CanvasItem> before,
                    QVector<CanvasItem> after, const QString &text,
                    bool alreadyApplied = false);
    void redo() override;
    void undo() override;

private:
    void apply(const QVector<CanvasItem> &items);
    CanvasModel *m_model = nullptr;
    QVector<CanvasItem> m_before;
    QVector<CanvasItem> m_after;
    bool m_skipFirstRedo = false;
};

class LayerOrderCommand : public QUndoCommand
{
public:
    LayerOrderCommand(CanvasModel *model, QStringList before, QStringList after,
                      const QString &text);
    void redo() override;
    void undo() override;

private:
    CanvasModel *m_model = nullptr;
    QStringList m_before;
    QStringList m_after;
};
