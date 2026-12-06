/*
 * AuraBoard — undo/redo stack and editing operations.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "canvas/CanvasItem.h"

#include <QObject>
#include <QStringList>
#include <QUndoStack>
#include <QVariant>
#include <QVariantList>
#include <QVector>

class CanvasModel;

/*!
 * Single entry point for every user-visible edit.  The QML layer only talks to
 * this class for mutations so undo behaviour stays consistent.
 */
class UndoManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY canUndoChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY canRedoChanged)
    Q_PROPERTY(QString undoText READ undoText NOTIFY undoTextChanged)
    Q_PROPERTY(QString redoText READ redoText NOTIFY redoTextChanged)
    Q_PROPERTY(bool clean READ isClean NOTIFY cleanChanged)

public:
    explicit UndoManager(CanvasModel *model, QObject *parent = nullptr);

    bool canUndo() const;
    bool canRedo() const;
    QString undoText() const;
    QString redoText() const;
    bool isClean() const;

    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    void clear();
    void setClean();

    // Image import / generic additions.
    void addItems(const QVector<CanvasItem> &items, const QString &text);

    Q_INVOKABLE QString addNoteAt(qreal centreX, qreal centreY, const QString &colour);
    Q_INVOKABLE void removeSelection();
    Q_INVOKABLE void duplicateSelection();

    Q_INVOKABLE void commitGeometryEdits(const QVariantList &beforeSnapshots);
    Q_INVOKABLE void setProperty(const QString &id, const QString &key,
                                 const QVariant &value);
    Q_INVOKABLE void commitProperty(const QString &id, const QString &key,
                                    const QVariant &oldValue);
    Q_INVOKABLE void commitNoteText(const QString &id, const QString &oldText);

    Q_INVOKABLE void layerForward();
    Q_INVOKABLE void layerBackward();
    Q_INVOKABLE void layerToFront();
    Q_INVOKABLE void layerToBack();

    Q_INVOKABLE void nudge(qreal dx, qreal dy);
    Q_INVOKABLE void alignSelection(const QString &mode);

    QUndoStack *stack() { return &m_stack; }

signals:
    void canUndoChanged();
    void canRedoChanged();
    void undoTextChanged();
    void redoTextChanged();
    void cleanChanged();

private:
    QVector<CanvasItem> selectedItemsInOrder() const;
    void pushGeometry(const QVector<CanvasItem> &before, const QVector<CanvasItem> &after,
                      const QString &text, bool alreadyApplied);

    CanvasModel *m_model = nullptr;
    QUndoStack m_stack;
};
