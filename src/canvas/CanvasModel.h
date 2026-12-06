/*
 * AuraBoard — canvas object model.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "CanvasItem.h"

#include <QAbstractListModel>
#include <QRectF>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

/*!
 * Owns the ordered list of canvas objects (array order == paint order) and the
 * current selection.  All mutations are low level and undo-agnostic; the
 * UndoManager drives them through commands.
 */
class CanvasModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int imageCount READ imageCount NOTIFY imageCountChanged)
    Q_PROPERTY(int noteCount READ noteCount NOTIFY noteCountChanged)
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY selectionChanged)
    Q_PROPERTY(int selectionCount READ selectionCount NOTIFY selectionChanged)
    Q_PROPERTY(QString primaryId READ primaryId NOTIFY selectionChanged)
    Q_PROPERTY(QStringList selectedIds READ selectedIds NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap selectedItemData READ selectedItemData NOTIFY selectedItemDataChanged)
    Q_PROPERTY(QRectF selectionBounds READ selectionBounds NOTIFY selectionChanged)
    Q_PROPERTY(QRectF contentBounds READ contentBounds NOTIFY contentBoundsChanged)
    Q_PROPERTY(QString editingId READ editingId NOTIFY editingIdChanged)

public:
    enum Roles {
        ItemIdRole = Qt::UserRole + 1,
        ItemTypeRole,
        XRole,
        YRole,
        WidthRole,
        HeightRole,
        RotationRole,
        OpacityRole,
        SelectedRole,
        AspectLockedRole,
        ImageSourceRole,
        ImageNameRole,
        NaturalWidthRole,
        NaturalHeightRole,
        AssetMissingRole,
        NoteTextRole,
        NoteFontFamilyRole,
        NoteFontSizeRole,
        NoteTextColorRole,
        NoteBackgroundColorRole,
        NoteAlignmentRole,
        EditingRole,
        ZRole,
    };
    Q_ENUM(Roles)

    explicit CanvasModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_items.size()); }
    int imageCount() const;
    int noteCount() const;
    bool hasSelection() const { return !m_selection.isEmpty(); }
    int selectionCount() const { return int(m_selection.size()); }
    QString primaryId() const;
    QStringList selectedIds() const { return m_selection; }
    QVariantMap selectedItemData() const;
    QRectF selectionBounds() const;
    QRectF contentBounds() const;
    QString editingId() const { return m_editingId; }

    const QVector<CanvasItem> &items() const { return m_items; }
    const CanvasItem *itemById(const QString &id) const;

    // ----- low-level mutation (used by undo commands / project loading) ----
    bool insertItem(const CanvasItem &item, int index = -1);
    bool removeItemById(const QString &id);
    bool updateItem(const CanvasItem &item, const QVector<int> &roles = {});
    void setItems(const QVector<CanvasItem> &items);
    void clearItems();
    bool reorderToIds(const QStringList &ids);
    void touchSelection();

    // ----- QML API ---------------------------------------------------------
    Q_INVOKABLE QString itemAt(qreal x, qreal y) const;
    Q_INVOKABLE QStringList itemsInRect(qreal x, qreal y, qreal width, qreal height) const;
    Q_INVOKABLE void setSelection(const QStringList &ids);
    Q_INVOKABLE void selectOnly(const QString &id);
    Q_INVOKABLE void toggleSelection(const QString &id);
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE bool isSelected(const QString &id) const;

    Q_INVOKABLE QVariantList geometrySnapshots(const QStringList &ids) const;
    Q_INVOKABLE QVariantList allGeometrySnapshots() const;
    Q_INVOKABLE QVariantMap itemSnapshot(const QString &id) const;

    Q_INVOKABLE bool setGeometryLive(const QString &id, qreal x, qreal y, qreal width,
                                     qreal height, qreal rotation);
    Q_INVOKABLE bool setNoteTextLive(const QString &id, const QString &text);
    Q_INVOKABLE bool setPropertyLive(const QString &id, const QString &key,
                                     const QVariant &value);

    Q_INVOKABLE void beginNoteEdit(const QString &id);
    Q_INVOKABLE void endNoteEdit();

    Q_INVOKABLE QString newId(const QString &prefix = QStringLiteral("obj")) const;

signals:
    void countChanged();
    void imageCountChanged();
    void noteCountChanged();
    void selectionChanged();
    void selectedItemDataChanged();
    void contentBoundsChanged();
    void editingIdChanged();

private:
    void emitSelectionRoleChanges(const QStringList &before, const QStringList &after);
    void pruneSelection();
    void setEditingId(const QString &id);
    int rowForId(const QString &id) const;

    QVector<CanvasItem> m_items;
    QStringList m_selection;
    QString m_editingId;
};
