/*
 * AuraBoard — infinite board viewport and direct-manipulation surface.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls
import AuraBoard 1.0

Item {
    id: view

    property real zoom: 1.0
    property real panX: 0
    property real panY: 0
    property bool panMode: false
    property bool spaceHeld: false
    property bool dropActive: false
    property var guides: []

    signal contextMenuRequested(real screenX, real screenY, string itemId)

    readonly property real minZoom: 0.08
    readonly property real maxZoom: 8.0
    readonly property int zoomPercent: Math.round(zoom * 100)
    readonly property color boardColor: appController.boardBackground.length > 0
                                         ? appController.boardBackground : theme.canvas
    readonly property real boardLuminance: 0.2126 * boardColor.r + 0.7152 * boardColor.g
                                           + 0.0722 * boardColor.b
    readonly property color gridMinorColor: boardLuminance > 0.55
                                           ? Qt.rgba(0, 0, 0, 0.055) : Qt.rgba(1, 1, 1, 0.055)
    readonly property color gridMajorColor: boardLuminance > 0.55
                                           ? Qt.rgba(0, 0, 0, 0.105) : Qt.rgba(1, 1, 1, 0.10)

    property string mode: "idle"
    property real pressScreenX: 0
    property real pressScreenY: 0
    property real pressPanX: 0
    property real pressPanY: 0
    property point pressWorld: Qt.point(0, 0)
    property point marqueeStart: Qt.point(0, 0)
    property point marqueeEnd: Qt.point(0, 0)
    property var marqueeBase: []
    property var moveSnapshots: []
    property var beforeSnapshots: []
    property real resizeSX: 1
    property real resizeSY: 1
    property var resizeStart: ({})
    property point resizeCentre: Qt.point(0, 0)
    property real rotateStartAngle: 0
    property real rotateStartRotation: 0
    property string previousEditingId: ""
    property string editingOldText: ""
    property int noteCounter: 0

    focus: true
    clip: true

    function clampZoom(value) {
        return Math.max(minZoom, Math.min(maxZoom, value))
    }

    function screenToWorld(sx, sy) {
        return Qt.point((sx - panX) / zoom, (sy - panY) / zoom)
    }

    function worldToScreen(wx, wy) {
        return Qt.point(panX + wx * zoom, panY + wy * zoom)
    }

    function setZoom(nextZoom, anchorX, anchorY) {
        const target = clampZoom(nextZoom)
        if (Math.abs(target - zoom) < 0.0001)
            return
        const world = screenToWorld(anchorX, anchorY)
        zoom = target
        panX = anchorX - world.x * zoom
        panY = anchorY - world.y * zoom
    }

    function zoomIn() {
        setZoom(zoom * 1.2, width / 2, height / 2)
    }

    function zoomOut() {
        setZoom(zoom / 1.2, width / 2, height / 2)
    }

    function resetView() {
        zoom = 1.0
        const bounds = canvasModel.contentBounds
        const cx = bounds.width > 0 ? bounds.x + bounds.width / 2 : 0
        const cy = bounds.height > 0 ? bounds.y + bounds.height / 2 : 0
        panX = width / 2 - cx
        panY = height / 2 - cy
    }

    function fitView() {
        const bounds = canvasModel.contentBounds
        if (bounds.width <= 0 || bounds.height <= 0) {
            resetView()
            return
        }
        const padding = 88
        const scale = Math.min((width - padding * 2) / bounds.width,
                               (height - padding * 2) / bounds.height)
        zoom = clampZoom(scale)
        panX = width / 2 - (bounds.x + bounds.width / 2) * zoom
        panY = height / 2 - (bounds.y + bounds.height / 2) * zoom
    }

    function centreWorld() {
        return screenToWorld(width / 2, height / 2)
    }

    function addNote() {
        const centre = centreWorld()
        const colours = theme.noteColors
        const colour = colours[noteCounter % colours.length]
        noteCounter++
        const id = undoManager.addNoteAt(centre.x, centre.y, colour)
        if (id.length > 0) {
            canvasModel.selectOnly(id)
            canvasModel.beginNoteEdit(id)
        }
    }

    function importAtCentre(urls) {
        const centre = centreWorld()
        appController.importFiles(urls, centre.x, centre.y)
    }

    function beginNoteEditing(id) {
        if (!id)
            return
        canvasModel.beginNoteEdit(id)
        forceActiveFocus()
    }

    function finishNoteEditing() {
        if (canvasModel.editingId.length === 0)
            return
        canvasModel.endNoteEdit()
        forceActiveFocus()
    }

    function deleteSelection() {
        if (canvasModel.editingId.length > 0)
            return
        undoManager.removeSelection()
    }

    function duplicateSelection() {
        if (canvasModel.editingId.length > 0)
            return
        undoManager.duplicateSelection()
    }

    // ---- movement / snapping -------------------------------------------------
    function snapDelta(rawDx, rawDy) {
        const result = { dx: rawDx, dy: rawDy, guides: [] }
        if (moveSnapshots.length === 0)
            return result

        let left = Infinity, top = Infinity, right = -Infinity, bottom = -Infinity
        for (let i = 0; i < moveSnapshots.length; ++i) {
            const s = moveSnapshots[i]
            left = Math.min(left, s.x)
            top = Math.min(top, s.y)
            right = Math.max(right, s.x + s.width)
            bottom = Math.max(bottom, s.y + s.height)
        }

        const selected = canvasModel.selectedIds
        const others = canvasModel.allGeometrySnapshots().filter(o => selected.indexOf(o.id) < 0)
        const threshold = 7 / zoom
        const movingX = [left, (left + right) / 2, right]
        const movingY = [top, (top + bottom) / 2, bottom]

        let bestXDist = threshold
        let bestXDx = null
        let guideX = null
        let bestYDist = threshold
        let bestYDy = null
        let guideY = null

        for (let i = 0; i < others.length; ++i) {
            const o = others[i]
            const otherX = [o.x, o.x + o.width / 2, o.x + o.width]
            const otherY = [o.y, o.y + o.height / 2, o.y + o.height]
            for (let a = 0; a < movingX.length; ++a) {
                for (let b = 0; b < otherX.length; ++b) {
                    const delta = otherX[b] - (movingX[a] + rawDx)
                    if (Math.abs(delta) < bestXDist) {
                        bestXDist = Math.abs(delta)
                        bestXDx = delta
                        guideX = otherX[b]
                    }
                }
            }
            for (let a = 0; a < movingY.length; ++a) {
                for (let b = 0; b < otherY.length; ++b) {
                    const delta = otherY[b] - (movingY[a] + rawDy)
                    if (Math.abs(delta) < bestYDist) {
                        bestYDist = Math.abs(delta)
                        bestYDy = delta
                        guideY = otherY[b]
                    }
                }
            }
        }

        if (bestXDx !== null) {
            result.dx += bestXDx
        } else if (settings.snapEnabled) {
            const snapped = Math.round((left + rawDx) / settings.gridSize) * settings.gridSize
            result.dx = snapped - left
        }
        if (bestYDy !== null) {
            result.dy += bestYDy
        } else if (settings.snapEnabled) {
            const snapped = Math.round((top + rawDy) / settings.gridSize) * settings.gridSize
            result.dy = snapped - top
        }

        const topWorld = (0 - panY) / zoom
        const bottomWorld = (height - panY) / zoom
        const leftWorld = (0 - panX) / zoom
        const rightWorld = (width - panX) / zoom
        if (guideX !== null)
            result.guides.push({ x1: guideX, y1: topWorld, x2: guideX, y2: bottomWorld })
        if (guideY !== null)
            result.guides.push({ x1: leftWorld, y1: guideY, x2: rightWorld, y2: guideY })
        return result
    }

    function applyMove(screenX, screenY) {
        if (moveSnapshots.length === 0)
            return
        const world = screenToWorld(screenX, screenY)
        const rawDx = world.x - pressWorld.x
        const rawDy = world.y - pressWorld.y
        const snapped = snapDelta(rawDx, rawDy)
        guides = snapped.guides
        for (let i = 0; i < moveSnapshots.length; ++i) {
            const s = moveSnapshots[i]
            canvasModel.setGeometryLive(s.id, s.x + snapped.dx, s.y + snapped.dy,
                                        s.width, s.height, s.rotation)
        }
    }

    // ---- resize ---------------------------------------------------------------
    function beginResize(sx, sy, screenX, screenY) {
        if (canvasModel.selectionCount !== 1)
            return
        const snapshot = canvasModel.itemSnapshot(canvasModel.primaryId)
        if (snapshot.id === undefined)
            return
        resizeStart = snapshot
        beforeSnapshots = [snapshot]
        resizeSX = sx
        resizeSY = sy
        resizeCentre = Qt.point(snapshot.x + snapshot.width / 2,
                                snapshot.y + snapshot.height / 2)
        mode = "resizing"
        forceActiveFocus()
    }

    function updateResize(screenX, screenY) {
        if (mode !== "resizing" || resizeStart.id === undefined)
            return
        const world = screenToWorld(screenX, screenY)
        const rad = -(resizeStart.rotation || 0) * Math.PI / 180
        const dx = world.x - resizeCentre.x
        const dy = world.y - resizeCentre.y
        const localX = dx * Math.cos(rad) - dy * Math.sin(rad)
        const localY = dx * Math.sin(rad) + dy * Math.cos(rad)

        let newWidth = Math.max(24, resizeSX * localX + resizeStart.width / 2)
        let newHeight = Math.max(24, resizeSY * localY + resizeStart.height / 2)

        if (resizeStart.aspectLocked && resizeStart.width > 0 && resizeStart.height > 0) {
            const ratio = resizeStart.width / resizeStart.height
            if (Math.abs(newWidth / resizeStart.width - 1)
                    >= Math.abs(newHeight / resizeStart.height - 1)) {
                newHeight = newWidth / ratio
            } else {
                newWidth = newHeight * ratio
            }
            newWidth = Math.max(24, newWidth)
            newHeight = Math.max(24, newHeight)
        }

        const offsetX = resizeSX * (newWidth - resizeStart.width) / 4
        const offsetY = resizeSY * (newHeight - resizeStart.height) / 4
        const rotation = (resizeStart.rotation || 0) * Math.PI / 180
        const centreX = resizeCentre.x + offsetX * Math.cos(rotation) - offsetY * Math.sin(rotation)
        const centreY = resizeCentre.y + offsetX * Math.sin(rotation) + offsetY * Math.cos(rotation)

        canvasModel.setGeometryLive(resizeStart.id, centreX - newWidth / 2,
                                    centreY - newHeight / 2, newWidth, newHeight,
                                    resizeStart.rotation || 0)
    }

    function finishResize() {
        if (mode !== "resizing")
            return
        mode = "idle"
        undoManager.commitGeometryEdits(beforeSnapshots)
        beforeSnapshots = []
        guides = []
    }

    // ---- rotation -------------------------------------------------------------
    function centreOf(item) {
        return Qt.point(item.x + item.width / 2, item.y + item.height / 2)
    }

    function beginRotate(screenX, screenY) {
        if (canvasModel.selectionCount !== 1)
            return
        const snapshot = canvasModel.itemSnapshot(canvasModel.primaryId)
        if (snapshot.id === undefined)
            return
        resizeStart = snapshot
        beforeSnapshots = [snapshot]
        resizeCentre = centreOf(snapshot)
        const world = screenToWorld(screenX, screenY)
        rotateStartAngle = Math.atan2(world.y - resizeCentre.y, world.x - resizeCentre.x)
        rotateStartRotation = snapshot.rotation || 0
        mode = "rotating"
        forceActiveFocus()
    }

    function updateRotate(screenX, screenY) {
        if (mode !== "rotating" || resizeStart.id === undefined)
            return
        const world = screenToWorld(screenX, screenY)
        const angle = Math.atan2(world.y - resizeCentre.y, world.x - resizeCentre.x)
        let rotation = rotateStartRotation + (angle - rotateStartAngle) * 180 / Math.PI
        if (shiftHeld)
            rotation = Math.round(rotation / 15) * 15
        canvasModel.setGeometryLive(resizeStart.id, resizeStart.x, resizeStart.y,
                                    resizeStart.width, resizeStart.height, rotation)
    }

    function finishRotate() {
        if (mode !== "rotating")
            return
        mode = "idle"
        undoManager.commitGeometryEdits(beforeSnapshots)
        beforeSnapshots = []
        guides = []
    }

    property bool shiftHeld: false

    // ---- editing lifecycle ----------------------------------------------------
    Connections {
        target: canvasModel
        function onEditingIdChanged() {
            if (view.previousEditingId.length > 0
                    && view.previousEditingId !== canvasModel.editingId) {
                undoManager.commitNoteText(view.previousEditingId, view.editingOldText)
            }
            if (canvasModel.editingId.length > 0) {
                const snapshot = canvasModel.itemSnapshot(canvasModel.editingId)
                view.editingOldText = snapshot.noteText !== undefined ? snapshot.noteText : ""
            }
            view.previousEditingId = canvasModel.editingId
        }
    }

    // ---- painting -------------------------------------------------------------
    Rectangle {
        anchors.fill: parent
        color: view.boardColor
        Behavior on color { ColorAnimation { duration: theme.animNormal } }
    }

    CanvasGrid {
        anchors.fill: parent
        visible: settings.gridVisible
        zoom: view.zoom
        panX: view.panX
        panY: view.panY
        spacing: settings.gridSize
        minorColor: view.gridMinorColor
        majorColor: view.gridMajorColor
    }

    MouseArea {
        id: canvasMouse
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
        hoverEnabled: true
        cursorShape: view.mode === "panning" ? Qt.ClosedHandCursor
                   : (view.panMode || view.spaceHeld) ? Qt.OpenHandCursor
                                                      : Qt.ArrowCursor

        onPressed: (mouse) => {
            view.forceActiveFocus()
            if (canvasModel.editingId.length > 0)
                view.finishNoteEditing()

            if (mouse.button === Qt.RightButton) {
                const world = view.screenToWorld(mouse.x, mouse.y)
                const hit = canvasModel.itemAt(world.x, world.y)
                if (hit.length > 0) {
                    if (!canvasModel.isSelected(hit))
                        canvasModel.selectOnly(hit)
                    view.contextMenuRequested(mouse.x, mouse.y, hit)
                } else {
                    canvasModel.clearSelection()
                }
                return
            }

            if (mouse.button === Qt.MiddleButton
                    || (mouse.button === Qt.LeftButton && (view.panMode || view.spaceHeld))) {
                view.mode = "panning"
                view.pressScreenX = mouse.x
                view.pressScreenY = mouse.y
                view.pressPanX = view.panX
                view.pressPanY = view.panY
                return
            }
            if (mouse.button !== Qt.LeftButton)
                return

            view.shiftHeld = (mouse.modifiers & Qt.ShiftModifier) !== 0
            const world = view.screenToWorld(mouse.x, mouse.y)
            view.pressWorld = world
            const hit = canvasModel.itemAt(world.x, world.y)

            if (hit.length > 0) {
                if (view.shiftHeld) {
                    canvasModel.toggleSelection(hit)
                } else if (!canvasModel.isSelected(hit)) {
                    canvasModel.selectOnly(hit)
                }
                if (canvasModel.isSelected(hit) && canvasModel.selectionCount > 0) {
                    view.mode = "moving"
                    view.moveSnapshots = canvasModel.geometrySnapshots(canvasModel.selectedIds)
                }
                return
            }

            // Empty canvas: start a marquee selection.
            view.mode = "marquee"
            view.marqueeStart = world
            view.marqueeEnd = world
            view.marqueeBase = view.shiftHeld ? canvasModel.selectedIds : []
            if (!view.shiftHeld)
                canvasModel.clearSelection()
        }

        onPositionChanged: (mouse) => {
            if (view.mode === "panning") {
                view.panX = view.pressPanX + (mouse.x - view.pressScreenX)
                view.panY = view.pressPanY + (mouse.y - view.pressScreenY)
            } else if (view.mode === "moving") {
                view.applyMove(mouse.x, mouse.y)
            } else if (view.mode === "marquee") {
                view.marqueeEnd = view.screenToWorld(mouse.x, mouse.y)
                const x = Math.min(view.marqueeStart.x, view.marqueeEnd.x)
                const y = Math.min(view.marqueeStart.y, view.marqueeEnd.y)
                const w = Math.abs(view.marqueeEnd.x - view.marqueeStart.x)
                const h = Math.abs(view.marqueeEnd.y - view.marqueeStart.y)
                const inside = canvasModel.itemsInRect(x, y, w, h)
                let selection = view.marqueeBase.slice()
                for (let i = 0; i < inside.length; ++i) {
                    if (selection.indexOf(inside[i]) < 0)
                        selection.push(inside[i])
                }
                canvasModel.setSelection(selection)
            }
        }

        onReleased: (mouse) => {
            if (view.mode === "moving") {
                undoManager.commitGeometryEdits(view.moveSnapshots)
                view.moveSnapshots = []
            }
            view.mode = "idle"
            view.guides = []
        }

        onCanceled: {
            if (view.mode === "moving") {
                undoManager.commitGeometryEdits(view.moveSnapshots)
                view.moveSnapshots = []
            }
            view.mode = "idle"
            view.guides = []
        }

        onDoubleClicked: (mouse) => {
            const world = view.screenToWorld(mouse.x, mouse.y)
            const hit = canvasModel.itemAt(world.x, world.y)
            if (hit.length > 0) {
                const snapshot = canvasModel.itemSnapshot(hit)
                if (snapshot.type === "note") {
                    canvasModel.selectOnly(hit)
                    canvasModel.beginNoteEdit(hit)
                }
            }
        }

        onWheel: (wheel) => {
            if ((wheel.modifiers & Qt.ControlModifier) !== 0
                    || (wheel.modifiers & Qt.MetaModifier) !== 0) {
                const steps = wheel.angleDelta.y / 120
                view.setZoom(view.zoom * Math.pow(1.14, steps), wheel.x, wheel.y)
            } else if ((wheel.modifiers & Qt.ShiftModifier) !== 0) {
                view.panX += wheel.angleDelta.y + wheel.angleDelta.x
            } else {
                view.panX += wheel.angleDelta.x
                view.panY += wheel.angleDelta.y
            }
            wheel.accepted = true
        }
    }

    // ---- canvas objects -------------------------------------------------------
    Item {
        id: world
        x: view.panX
        y: view.panY
        scale: view.zoom
        transformOrigin: Item.TopLeft

        Repeater {
            model: canvasModel

            Item {
                x: model.x
                y: model.y
                width: Math.max(1, model.width)
                height: Math.max(1, model.height)

                CanvasObject {
                    anchors.fill: parent
                    itemId: model.itemId
                    itemType: model.itemType
                    itemX: model.x
                    itemY: model.y
                    itemWidth: model.width
                    itemHeight: model.height
                    itemRotation: model.rotation
                    itemOpacity: model.opacity
                    itemSelected: model.selected
                    aspectLocked: model.aspectLocked
                    editing: model.editing
                    imageSource: model.imageSource
                    imageName: model.imageName
                    assetMissing: model.assetMissing
                    naturalWidth: model.naturalWidth
                    naturalHeight: model.naturalHeight
                    noteText: model.noteText
                    noteFontFamily: model.noteFontFamily
                    noteFontSize: model.noteFontSize
                    noteTextColor: model.noteTextColor
                    noteBackgroundColor: model.noteBackgroundColor
                    noteAlignment: model.noteAlignment
                }
            }
        }
    }

    Rectangle {
        visible: view.mode === "marquee"
        x: view.worldToScreen(Math.min(view.marqueeStart.x, view.marqueeEnd.x), 0).x
        y: view.worldToScreen(0, Math.min(view.marqueeStart.y, view.marqueeEnd.y)).y
        width: Math.abs(view.marqueeEnd.x - view.marqueeStart.x) * view.zoom
        height: Math.abs(view.marqueeEnd.y - view.marqueeStart.y) * view.zoom
        color: Qt.rgba(theme.selection.r, theme.selection.g, theme.selection.b, 0.10)
        border.width: 1
        border.color: theme.selection
        radius: 2
    }

    SelectionOverlay {
        id: selectionOverlay
        anchors.fill: parent
        viewPanX: view.panX
        viewPanY: view.panY
        viewZoom: view.zoom
        guides: view.guides
        onResizeStarted: (sx, sy, x, y) => view.beginResize(sx, sy, x, y)
        onResizeMoved: (x, y) => view.updateResize(x, y)
        onResizeFinished: view.finishResize()
        onRotateStarted: (x, y) => view.beginRotate(x, y)
        onRotateMoved: (x, y) => view.updateRotate(x, y)
        onRotateFinished: view.finishRotate()
    }

    // Zoom badge while adjusting.
    Rectangle {
        visible: view.mode === "panning"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18
        width: zoomBadge.implicitWidth + 24
        height: 34
        radius: 17
        color: theme.surfaceElevated
        border.width: 1
        border.color: theme.border
        opacity: 0.96

        Text {
            id: zoomBadge
            anchors.centerIn: parent
            text: view.zoomPercent + "%"
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeBody
            font.weight: Font.Medium
            color: theme.text
        }
    }

    DropArea {
        id: dropArea
        anchors.fill: parent

        Rectangle {
            anchors.fill: parent
            anchors.margins: 10
            visible: view.dropActive
            color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.09)
            border.width: 2
            border.color: theme.accent
            radius: theme.radiusLg

            Column {
                anchors.centerIn: parent
                spacing: 10

                Icon {
                    anchors.horizontalCenter: parent.horizontalCenter
                    name: "file_upload"
                    size: 38
                    color: theme.accent
                }
                Text {
                    text: qsTr("Drop images to add them to the board")
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeSubtitle
                    font.weight: Font.Medium
                    color: theme.accentSoftText
                }
            }
        }

        onEntered: (drag) => {
            if (drag.hasUrls)
                view.dropActive = true
            drag.acceptProposedAction()
        }
        onExited: view.dropActive = false
        onDropped: (drop) => {
            view.dropActive = false
            if (!drop.hasUrls)
                return
            const world = view.screenToWorld(drop.x, drop.y)
            appController.importFiles(drop.urls, world.x, world.y)
            drop.acceptProposedAction()
        }
    }

    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Space) {
            view.spaceHeld = true
            event.accepted = true
        } else if (event.key === Qt.Key_Shift) {
            view.shiftHeld = true
        }
    }
    Keys.onReleased: (event) => {
        if (event.key === Qt.Key_Space) {
            view.spaceHeld = false
            view.panMode = false
            event.accepted = true
        } else if (event.key === Qt.Key_Shift) {
            view.shiftHeld = false
        }
    }

    Component.onCompleted: Qt.callLater(view.fitView)

    onWidthChanged: if (panX === 0 && panY === 0 && canvasModel.count === 0) resetView()
}
