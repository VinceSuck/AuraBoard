/*
 * AuraBoard — selection chrome, resize/rotate handles and alignment guides.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Item {
    id: root

    property real viewPanX: 0
    property real viewPanY: 0
    property real viewZoom: 1
    property var guides: []

    readonly property var primary: canvasModel.selectedItemData
    readonly property bool single: canvasModel.selectionCount === 1
    readonly property bool multi: canvasModel.selectionCount > 1
    readonly property var handles: [
        { "sx": -1, "sy": -1 },
        { "sx": 1, "sy": -1 },
        { "sx": -1, "sy": 1 },
        { "sx": 1, "sy": 1 }
    ]

    visible: canvasModel.hasSelection && canvasModel.editingId === ""
    z: 50

    function worldToScreenX(wx) { return viewPanX + wx * viewZoom }
    function worldToScreenY(wy) { return viewPanY + wy * viewZoom }

    function itemLocalToScreen(px, py) {
        if (!primary || primary.width === undefined)
            return Qt.point(0, 0)
        const cx = primary.x + primary.width / 2
        const cy = primary.y + primary.height / 2
        const dx = px - primary.width / 2
        const dy = py - primary.height / 2
        const a = (primary.rotation || 0) * Math.PI / 180
        const wx = cx + dx * Math.cos(a) - dy * Math.sin(a)
        const wy = cy + dx * Math.sin(a) + dy * Math.cos(a)
        return Qt.point(worldToScreenX(wx), worldToScreenY(wy))
    }

    function rotatedCorner(sx, sy) {
        return itemLocalToScreen(sx < 0 ? 0 : primary.width, sy < 0 ? 0 : primary.height)
    }

    // ---- single-object chrome -------------------------------------------------
    Rectangle {
        id: singleFrame
        visible: root.single && root.primary && root.primary.width !== undefined
        x: root.worldToScreenX(root.primary ? root.primary.x : 0)
        y: root.worldToScreenY(root.primary ? root.primary.y : 0)
        width: root.primary ? root.primary.width * root.viewZoom : 0
        height: root.primary ? root.primary.height * root.viewZoom : 0
        color: "transparent"
        border.width: 1.5
        border.color: theme.selection
        radius: 2
        antialiasing: true
        transform: Rotation {
            origin.x: singleFrame.width / 2
            origin.y: singleFrame.height / 2
            angle: root.primary ? (root.primary.rotation || 0) : 0
        }

        Behavior on x { enabled: !canvasModel.editingId; NumberAnimation { duration: 40 } }
        Behavior on y { enabled: !canvasModel.editingId; NumberAnimation { duration: 40 } }
    }

    // Rotation stem and handle.
    Rectangle {
        id: rotateStem
        visible: root.single && root.primary && root.primary.width !== undefined
        readonly property point stemOrigin: root.itemLocalToScreen(root.primary.width / 2, 0)
        readonly property point tip: root.itemLocalToScreen(root.primary.width / 2,
                                                             -30 / root.viewZoom)
        x: stemOrigin.x
        y: stemOrigin.y - 1
        width: Math.hypot(tip.x - stemOrigin.x, tip.y - stemOrigin.y)
        height: 1.5
        color: theme.selection
        transformOrigin: Item.Left
        rotation: Math.atan2(tip.y - stemOrigin.y, tip.x - stemOrigin.x) * 180 / Math.PI
        antialiasing: true
    }

    Rectangle {
        id: rotateHandle
        visible: root.single && root.primary && root.primary.width !== undefined
        readonly property point pos: root.itemLocalToScreen(root.primary.width / 2,
                                                            -30 / root.viewZoom)
        x: pos.x - 8
        y: pos.y - 8
        width: 16
        height: 16
        radius: 8
        color: theme.surfaceElevated
        border.width: 2
        border.color: theme.selection
        antialiasing: true

        Icon {
            anchors.centerIn: parent
            name: "rotate_right"
            size: 11
            color: theme.selection
        }

        MouseArea {
            anchors.fill: parent
            anchors.margins: -7
            cursorShape: Qt.CrossCursor
            onPressed: {
                const p = mapToItem(root, mouse.x, mouse.y)
                root.rotateStarted(p.x, p.y)
            }
            onPositionChanged: {
                if (!pressed)
                    return
                const p = mapToItem(root, mouse.x, mouse.y)
                root.rotateMoved(p.x, p.y)
            }
            onReleased: root.rotateFinished()
            onCanceled: root.rotateFinished()
        }
    }

    // Corner resize handles.
    Repeater {
        model: root.single && root.primary && root.primary.width !== undefined
               ? root.handles : []

        Item {
            id: handle
            required property var modelData
            readonly property point pos: root.rotatedCorner(modelData.sx, modelData.sy)
            x: pos.x - 11
            y: pos.y - 11
            width: 22
            height: 22

            Rectangle {
                anchors.centerIn: parent
                width: 11
                height: 11
                radius: 2
                color: theme.surfaceElevated
                border.width: 2
                border.color: theme.selection
                antialiasing: true
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: {
                    const diagonal = (handle.modelData.sx === handle.modelData.sy)
                    return diagonal ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor
                }
                onPressed: {
                    const p = mapToItem(root, mouse.x, mouse.y)
                    root.resizeStarted(handle.modelData.sx, handle.modelData.sy, p.x, p.y)
                }
                onPositionChanged: {
                    if (!pressed)
                        return
                    const p = mapToItem(root, mouse.x, mouse.y)
                    root.resizeMoved(p.x, p.y)
                }
                onReleased: root.resizeFinished()
                onCanceled: root.resizeFinished()
            }
        }
    }

    // ---- multi-selection chrome ----------------------------------------------
    Rectangle {
        visible: root.multi && root.primary && root.primary.selectionWidth !== undefined
        x: root.worldToScreenX(root.primary ? root.primary.selectionX : 0)
        y: root.worldToScreenY(root.primary ? root.primary.selectionY : 0)
        width: root.primary ? root.primary.selectionWidth * root.viewZoom : 0
        height: root.primary ? root.primary.selectionHeight * root.viewZoom : 0
        color: Qt.rgba(theme.selection.r, theme.selection.g, theme.selection.b, 0.05)
        border.width: 1.5
        border.color: theme.selection
        radius: 2
        antialiasing: true
    }

    Rectangle {
        visible: root.multi
        x: root.worldToScreenX(root.primary ? root.primary.selectionX : 0)
        y: root.worldToScreenY(root.primary ? root.primary.selectionY : 0) - 26
        width: countLabel.implicitWidth + 16
        height: 22
        radius: 11
        color: theme.accent
        border.width: 0

        Text {
            id: countLabel
            anchors.centerIn: parent
            text: qsTr("%1 selected").arg(canvasModel.selectionCount)
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeSmall
            font.weight: Font.Medium
            color: theme.textOnAccent
        }
    }

    // ---- alignment guides -----------------------------------------------------
    Repeater {
        model: root.guides

        Rectangle {
            required property var modelData
            readonly property point a: Qt.point(root.worldToScreenX(modelData.x1),
                                                root.worldToScreenY(modelData.y1))
            readonly property point b: Qt.point(root.worldToScreenX(modelData.x2),
                                                root.worldToScreenY(modelData.y2))
            x: a.x
            y: a.y - 0.5
            width: Math.max(1, Math.hypot(b.x - a.x, b.y - a.y))
            height: 1
            color: theme.guide
            transformOrigin: Item.Left
            rotation: Math.atan2(b.y - a.y, b.x - a.x) * 180 / Math.PI
            antialiasing: true
        }
    }

    signal resizeStarted(int sx, int sy, real screenX, real screenY)
    signal resizeMoved(real screenX, real screenY)
    signal resizeFinished()
    signal rotateStarted(real screenX, real screenY)
    signal rotateMoved(real screenX, real screenY)
    signal rotateFinished()
}
