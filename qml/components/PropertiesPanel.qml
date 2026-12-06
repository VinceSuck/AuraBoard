/*
 * AuraBoard — inspector for selection and board properties.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls

Rectangle {
    id: panel

    property var canvas: null
    readonly property var primary: canvasModel.selectedItemData
    readonly property bool hasSelection: canvasModel.hasSelection
    readonly property bool single: canvasModel.selectionCount === 1
    readonly property bool isNote: hasSelection && primary.type === "note"
    readonly property bool isImage: hasSelection && primary.type === "image"

    signal importRequested()
    signal addNoteRequested()

    color: theme.surface
    border.width: 1
    border.color: theme.border

    function noteColours() {
        return theme.noteColors
    }

    function textColours() {
        return ["#292824", "#FFF8F4", "#B45F42", "#5A7758", "#2B4A63"]
    }

    function sameColour(a, b) {
        if (a === undefined || a === null || b === undefined || b === null)
            return false
        const sa = String(a)
        const sb = String(b)
        if (sa.length === 0 || sb.length === 0)
            return false
        return Qt.colorEqual(a, b)
    }

    function applyNoteColour(key, colour) {
        if (!panel.hasSelection)
            return
        if (panel.single) {
            undoManager.setProperty(panel.primary.id, key, colour)
        } else {
            const ids = canvasModel.selectedIds
            for (let i = 0; i < ids.length; ++i) {
                const snapshot = canvasModel.itemSnapshot(ids[i])
                if (snapshot.type === "note")
                    undoManager.setProperty(ids[i], key, colour)
            }
        }
    }

    function refreshFontCombo() {
        if (!panel.hasSelection || !panel.isNote)
            return
        const index = appController.fontFamilies.indexOf(panel.primary.noteFontFamily)
        if (index >= 0)
            fontCombo.currentIndex = index
    }

    Column {
        anchors.fill: parent

        // Header ---------------------------------------------------------------
        Item {
            width: parent.width
            height: 56

            Text {
                anchors.left: parent.left
                anchors.leftMargin: 20
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Inspector")
                font.family: theme.displayFamily
                font.pixelSize: theme.fontSizeSubtitle
                font.weight: Font.Medium
                color: theme.text
            }

            Rectangle {
                visible: panel.hasSelection
                anchors.left: parent.left
                anchors.leftMargin: 20
                anchors.verticalCenter: parent.verticalCenter
                width: selectedLabel.implicitWidth + 14
                height: 20
                radius: 10
                color: theme.accentSoft
                x: 92

                Text {
                    id: selectedLabel
                    anchors.centerIn: parent
                    text: qsTr("%1 selected").arg(canvasModel.selectionCount)
                    font.family: theme.fontFamily
                    font.pixelSize: 10
                    font.weight: Font.Medium
                    color: theme.accentSoftText
                }
            }

            IconButton {
                anchors.right: parent.right
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                icon: "close"
                tooltip: qsTr("Hide inspector")
                subtle: true
                buttonSize: 32
                onClicked: settings.showInspector = false
            }

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: theme.border
            }
        }

        // Body -----------------------------------------------------------------
        Flickable {
            id: flick
            width: parent.width
            height: parent.height - 56
            contentWidth: width
            contentHeight: body.implicitHeight + 40
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AsNeeded
                width: 8
            }

            Column {
                id: body
                x: 20
                y: 18
                width: flick.width - 40
                spacing: 22

                // ----- empty selection: board settings ----------------------
                Column {
                    width: parent.width
                    spacing: 22
                    visible: !panel.hasSelection

                    InspectorSection {
                        title: qsTr("Board")

                        Text {
                            text: qsTr("Name")
                            font.family: theme.fontFamily
                            font.pixelSize: theme.fontSizeSmall
                            color: theme.textMuted
                        }
                        AuraTextField {
                            id: nameField
                            width: parent.width
                            text: appController.boardName
                            placeholderText: qsTr("Untitled Board")
                            onEditingFinished: appController.setBoardName(text)
                        }

                        Text {
                            text: qsTr("Background")
                            font.family: theme.fontFamily
                            font.pixelSize: theme.fontSizeSmall
                            color: theme.textMuted
                        }

                        Flow {
                            width: parent.width
                            spacing: 8

                            Rectangle {
                                width: 30
                                height: 30
                                radius: 8
                                color: theme.canvas
                                border.width: 1
                                border.color: appController.boardBackground === ""
                                            ? theme.accent : theme.border

                                Icon {
                                    anchors.centerIn: parent
                                    name: "palette"
                                    size: 16
                                    color: theme.textSecondary
                                }
                                HoverHandler { cursorShape: Qt.PointingHandCursor }
                                TapHandler {
                                    onTapped: appController.setBoardBackground("")
                                }
                            }

                            Repeater {
                                model: ["#F3F0EA", "#EFE6DA", "#DDE5D8", "#DEE7EF",
                                        "#F1E3DC", "#1E1E1C", "#2B2B28"]

                                Rectangle {
                                    required property string modelData
                                    width: 30
                                    height: 30
                                    radius: 8
                                    color: modelData
                                    border.width: 1
                                    border.color: sameColour(modelData, appController.boardBackground)
                                                ? theme.accent : theme.border

                                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                                    TapHandler {
                                        onTapped: appController.setBoardBackground(modelData)
                                    }
                                }
                            }
                        }
                    }

                    InspectorSection {
                        title: qsTr("Canvas")

                        Row {
                            width: parent.width
                            spacing: 12

                            AuraSwitch {
                                width: parent.width / 2 - 6
                                text: qsTr("Grid")
                                checked: settings.gridVisible
                                onToggled: (value) => settings.gridVisible = value
                            }
                            AuraSwitch {
                                width: parent.width / 2 - 6
                                text: qsTr("Snap")
                                checked: settings.snapEnabled
                                onToggled: (value) => settings.snapEnabled = value
                            }
                        }

                        Row {
                            width: parent.width
                            spacing: 10

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTr("Grid size")
                                font.family: theme.fontFamily
                                font.pixelSize: theme.fontSizeSmall
                                color: theme.textMuted
                            }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: Math.round(settings.gridSize) + " px"
                                font.family: theme.fontFamily
                                font.pixelSize: theme.fontSizeSmall
                                color: theme.textSecondary
                            }
                        }
                        AuraSlider {
                            width: parent.width
                            from: 8
                            to: 96
                            stepSize: 4
                            value: settings.gridSize
                            onMoved: settings.gridSize = value
                        }

                        Row {
                            width: parent.width
                            spacing: 8

                            Button {
                                width: parent.width / 2 - 4
                                height: 34
                                text: qsTr("Fit board")
                                font.family: theme.fontFamily
                                font.pixelSize: theme.fontSizeSmall
                                onClicked: if (panel.canvas) panel.canvas.fitView()
                                background: Rectangle {
                                    radius: theme.radiusSm
                                    color: parent.hovered ? theme.surfaceSunken : "transparent"
                                    border.width: 1
                                    border.color: theme.border
                                }
                                contentItem: Text {
                                    text: parent.text
                                    font: parent.font
                                    color: theme.textSecondary
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                            Button {
                                width: parent.width / 2 - 4
                                height: 34
                                text: qsTr("100%")
                                font.family: theme.fontFamily
                                font.pixelSize: theme.fontSizeSmall
                                onClicked: if (panel.canvas) panel.canvas.resetView()
                                background: Rectangle {
                                    radius: theme.radiusSm
                                    color: parent.hovered ? theme.surfaceSunken : "transparent"
                                    border.width: 1
                                    border.color: theme.border
                                }
                                contentItem: Text {
                                    text: parent.text
                                    font: parent.font
                                    color: theme.textSecondary
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }

                    InspectorSection {
                        title: qsTr("Board contents")

                        Row {
                            width: parent.width
                            spacing: 18

                            Stat {
                                value: canvasModel.count
                                label: qsTr("objects")
                            }
                            Stat {
                                value: canvasModel.imageCount
                                label: qsTr("images")
                            }
                            Stat {
                                value: canvasModel.noteCount
                                label: qsTr("notes")
                            }
                        }

                        Row {
                            width: parent.width
                            spacing: 8

                            Button {
                                width: parent.width / 2 - 4
                                height: 36
                                text: qsTr("Add note")
                                font.family: theme.fontFamily
                                font.pixelSize: theme.fontSizeBody
                                onClicked: panel.addNoteRequested()
                                background: Rectangle {
                                    radius: theme.radiusSm
                                    color: theme.accentSoft
                                    border.width: 1
                                    border.color: theme.accent
                                }
                                contentItem: Text {
                                    text: parent.text
                                    font: parent.font
                                    color: theme.accentSoftText
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                            Button {
                                width: parent.width / 2 - 4
                                height: 36
                                text: qsTr("Import")
                                font.family: theme.fontFamily
                                font.pixelSize: theme.fontSizeBody
                                onClicked: panel.importRequested()
                                background: Rectangle {
                                    radius: theme.radiusSm
                                    color: "transparent"
                                    border.width: 1
                                    border.color: theme.border
                                }
                                contentItem: Text {
                                    text: parent.text
                                    font: parent.font
                                    color: theme.textSecondary
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                }

                // ----- selection -------------------------------------------
                Column {
                    width: parent.width
                    spacing: 22
                    visible: panel.hasSelection

                    // Summary
                    Row {
                        width: parent.width
                        spacing: 12

                        Rectangle {
                            width: 40
                            height: 40
                            radius: theme.radiusSm
                            color: theme.surfaceSunken
                            border.width: 1
                            border.color: theme.border

                            Icon {
                                anchors.centerIn: parent
                                name: panel.isNote ? "sticky_note_2" : "image"
                                size: 20
                                color: theme.textSecondary
                            }
                        }
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width - 52
                            spacing: 2
                            Text {
                                width: parent.width
                                text: panel.single
                                      ? (panel.isNote ? qsTr("Note") : qsTr("Image"))
                                      : qsTr("%1 objects").arg(canvasModel.selectionCount)
                                font.family: theme.fontFamily
                                font.pixelSize: theme.fontSizeBody
                                font.weight: Font.Medium
                                color: theme.text
                            }
                            Text {
                                width: parent.width
                                text: {
                                    if (!panel.single)
                                        return qsTr("Multiple selection")
                                    if (panel.isNote)
                                        return (panel.primary.noteText || "").length > 0
                                                ? panel.primary.noteText.split("\n")[0]
                                                : qsTr("Empty note")
                                    return panel.primary.imageName || ""
                                }
                                font.family: theme.fontFamily
                                font.pixelSize: theme.fontSizeSmall
                                color: theme.textMuted
                                elide: Text.ElideRight
                            }
                        }
                    }

                    // Geometry
                    InspectorSection {
                        title: panel.single ? qsTr("Geometry") : qsTr("Arrangement")
                        visible: panel.single

                        InspectorNumber {
                            label: qsTr("X")
                            value: panel.primary.x || 0
                            decimals: 1
                            onCommitted: (v) => undoManager.setProperty(panel.primary.id, "x", v)
                        }
                        InspectorNumber {
                            label: qsTr("Y")
                            value: panel.primary.y || 0
                            decimals: 1
                            onCommitted: (v) => undoManager.setProperty(panel.primary.id, "y", v)
                        }
                        Row {
                            width: parent.width
                            spacing: 8
                            InspectorNumber {
                                width: parent.width / 2 - 4
                                label: qsTr("Width")
                                value: panel.primary.width || 0
                                from: 12
                                decimals: 1
                                onCommitted: (v) => undoManager.setProperty(panel.primary.id, "width", v)
                            }
                            InspectorNumber {
                                width: parent.width / 2 - 4
                                label: qsTr("Height")
                                value: panel.primary.height || 0
                                from: 12
                                decimals: 1
                                onCommitted: (v) => undoManager.setProperty(panel.primary.id, "height", v)
                            }
                        }
                        Row {
                            width: parent.width
                            spacing: 8
                            InspectorNumber {
                                width: parent.width / 2 - 4
                                label: qsTr("Rotation")
                                value: panel.primary.rotation || 0
                                from: -180
                                to: 180
                                suffix: "°"
                                decimals: 1
                                onCommitted: (v) => undoManager.setProperty(panel.primary.id, "rotation", v)
                            }
                            AuraSwitch {
                                width: parent.width / 2 - 4
                                anchors.verticalCenter: parent.verticalCenter
                                text: qsTr("Lock ratio")
                                checked: panel.primary.aspectLocked || false
                                onToggled: (value) => undoManager.setProperty(panel.primary.id,
                                                                              "aspectLocked", value)
                            }
                        }
                    }

                    // Multi alignment
                    InspectorSection {
                        title: qsTr("Align")
                        visible: !panel.single

                        Flow {
                            width: parent.width - 8
                            spacing: 4

                            IconButton {
                                icon: "align_horizontal_left"
                                tooltip: qsTr("Align left")
                                subtle: true
                                onClicked: undoManager.alignSelection("left")
                            }
                            IconButton {
                                icon: "align_horizontal_center"
                                tooltip: qsTr("Align centres")
                                subtle: true
                                onClicked: undoManager.alignSelection("hcenter")
                            }
                            IconButton {
                                icon: "align_horizontal_right"
                                tooltip: qsTr("Align right")
                                subtle: true
                                onClicked: undoManager.alignSelection("right")
                            }
                            IconButton {
                                icon: "align_vertical_top"
                                tooltip: qsTr("Align top")
                                subtle: true
                                onClicked: undoManager.alignSelection("top")
                            }
                            IconButton {
                                icon: "align_vertical_center"
                                tooltip: qsTr("Align middles")
                                subtle: true
                                onClicked: undoManager.alignSelection("vcenter")
                            }
                            IconButton {
                                icon: "align_vertical_bottom"
                                tooltip: qsTr("Align bottom")
                                subtle: true
                                onClicked: undoManager.alignSelection("bottom")
                            }
                        }
                    }

                    // Note properties
                    InspectorSection {
                        title: qsTr("Note")
                        visible: panel.isNote

                        TextArea {
                            id: noteArea
                            width: parent.width
                            implicitHeight: 104
                            text: ""
                            placeholderText: qsTr("Write something…")
                            wrapMode: TextArea.Wrap
                            selectByMouse: true
                            font.family: panel.primary.noteFontFamily || theme.fontFamily
                            font.pixelSize: theme.fontSizeBody
                            color: theme.text
                            placeholderTextColor: theme.textMuted
                            selectionColor: theme.accent
                            selectedTextColor: theme.textOnAccent
                            leftPadding: 10
                            rightPadding: 10
                            topPadding: 8
                            bottomPadding: 8

                            property string boundId: ""
                            property string beforeText: ""

                            background: Rectangle {
                                radius: theme.radiusSm
                                color: theme.surfaceSunken
                                border.width: noteArea.activeFocus ? 1.5 : 1
                                border.color: noteArea.activeFocus ? theme.accent : theme.border
                            }

                            onActiveFocusChanged: {
                                if (activeFocus) {
                                    boundId = panel.primary.id || ""
                                    beforeText = panel.primary.noteText || ""
                                } else if (boundId.length > 0) {
                                    undoManager.commitNoteText(boundId, beforeText)
                                    boundId = ""
                                }
                            }
                            onTextChanged: {
                                if (activeFocus && boundId.length > 0)
                                    canvasModel.setNoteTextLive(boundId, text)
                            }
                        }

                        Text {
                            text: qsTr("Font")
                            font.family: theme.fontFamily
                            font.pixelSize: theme.fontSizeSmall
                            color: theme.textMuted
                        }
                        AuraComboBox {
                            id: fontCombo
                            width: parent.width
                            model: appController.fontFamilies
                            onActivated: (index) => {
                                if (panel.isNote)
                                    undoManager.setProperty(panel.primary.id, "noteFontFamily",
                                                            currentText)
                            }
                        }

                        Row {
                            width: parent.width
                            spacing: 8

                            InspectorNumber {
                                width: parent.width / 2 - 4
                                label: qsTr("Size")
                                value: panel.primary.noteFontSize || 18
                                from: 8
                                to: 200
                                decimals: 0
                                onCommitted: (v) => undoManager.setProperty(panel.primary.id,
                                                                            "noteFontSize", v)
                            }

                            Column {
                                width: parent.width / 2 - 4
                                spacing: 4
                                Text {
                                    text: qsTr("Alignment")
                                    font.family: theme.fontFamily
                                    font.pixelSize: theme.fontSizeSmall
                                    color: theme.textMuted
                                }
                                Row {
                                    spacing: 2
                                    IconButton {
                                        buttonSize: 32
                                        iconSize: 18
                                        icon: "format_align_left"
                                        checked: (panel.primary.noteAlignment || "left") === "left"
                                        onClicked: undoManager.setProperty(panel.primary.id,
                                                                          "noteAlignment", "left")
                                    }
                                    IconButton {
                                        buttonSize: 32
                                        iconSize: 18
                                        icon: "format_align_center"
                                        checked: (panel.primary.noteAlignment || "left") === "center"
                                        onClicked: undoManager.setProperty(panel.primary.id,
                                                                          "noteAlignment", "center")
                                    }
                                    IconButton {
                                        buttonSize: 32
                                        iconSize: 18
                                        icon: "format_align_right"
                                        checked: (panel.primary.noteAlignment || "left") === "right"
                                        onClicked: undoManager.setProperty(panel.primary.id,
                                                                          "noteAlignment", "right")
                                    }
                                }
                            }
                        }

                        Text {
                            text: qsTr("Paper colour")
                            font.family: theme.fontFamily
                            font.pixelSize: theme.fontSizeSmall
                            color: theme.textMuted
                        }
                        Flow {
                            width: parent.width
                            spacing: 8

                            Repeater {
                                model: panel.noteColours()

                                Rectangle {
                                    required property color modelData
                                    width: 28
                                    height: 28
                                    radius: 7
                                    color: modelData
                                    border.width: sameColour(modelData, panel.primary.noteBackgroundColor)
                                                  ? 2.5 : 1
                                    border.color: sameColour(modelData, panel.primary.noteBackgroundColor)
                                                  ? theme.accent : theme.border

                                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                                    TapHandler {
                                        onTapped: panel.applyNoteColour("noteBackgroundColor",
                                                                        modelData)
                                    }
                                }
                            }
                        }

                        Text {
                            text: qsTr("Text colour")
                            font.family: theme.fontFamily
                            font.pixelSize: theme.fontSizeSmall
                            color: theme.textMuted
                        }
                        Flow {
                            width: parent.width
                            spacing: 8

                            Repeater {
                                model: panel.textColours()

                                Rectangle {
                                    required property color modelData
                                    width: 28
                                    height: 28
                                    radius: 7
                                    color: modelData
                                    border.width: sameColour(modelData, panel.primary.noteTextColor)
                                                  ? 2.5 : 1
                                    border.color: sameColour(modelData, panel.primary.noteTextColor)
                                                  ? theme.accent : theme.border

                                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                                    TapHandler {
                                        onTapped: panel.applyNoteColour("noteTextColor", modelData)
                                    }
                                }
                            }
                        }
                    }

                    // Image properties
                    InspectorSection {
                        title: qsTr("Image")
                        visible: panel.isImage

                        Rectangle {
                            width: parent.width
                            height: 54
                            radius: theme.radiusSm
                            color: panel.primary.assetMissing ? theme.dangerSoft
                                                              : theme.surfaceSunken

                            Row {
                                anchors.left: parent.left
                                anchors.leftMargin: 12
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 10

                                Icon {
                                    name: panel.primary.assetMissing ? "broken_image" : "image"
                                    size: 20
                                    color: panel.primary.assetMissing ? theme.danger
                                                                      : theme.textSecondary
                                }
                                Column {
                                    anchors.verticalCenter: parent.verticalCenter
                                    spacing: 2
                                    Text {
                                        width: 200
                                        text: panel.primary.assetMissing
                                              ? qsTr("Asset missing from the project folder")
                                              : (panel.primary.imageName || "")
                                        font.family: theme.fontFamily
                                        font.pixelSize: theme.fontSizeSmall
                                        color: panel.primary.assetMissing ? theme.danger
                                                                          : theme.text
                                        elide: Text.ElideMiddle
                                    }
                                    Text {
                                        text: qsTr("%1 × %2 px").arg(panel.primary.naturalWidth)
                                                                 .arg(panel.primary.naturalHeight)
                                        font.family: theme.fontFamily
                                        font.pixelSize: 10
                                        color: theme.textMuted
                                    }
                                }
                            }
                        }
                    }

                    // Opacity
                    InspectorSection {
                        title: qsTr("Opacity")

                        Row {
                            width: parent.width
                            spacing: 10

                            AuraSlider {
                                id: opacitySlider
                                width: parent.width - 54
                                from: 0
                                to: 1
                                stepSize: 0.01
                                value: panel.primary.opacity !== undefined
                                       ? panel.primary.opacity : 1

                                property real before: 1
                                property string boundId: ""

                                onPressedChanged: {
                                    if (pressed) {
                                        before = panel.primary.opacity || 0
                                        boundId = panel.primary.id || ""
                                    } else if (boundId.length > 0) {
                                        undoManager.commitProperty(boundId, "opacity", before)
                                        boundId = ""
                                    }
                                }
                                onMoved: {
                                    if (panel.primary.id !== undefined)
                                        canvasModel.setPropertyLive(panel.primary.id,
                                                                    "opacity", value)
                                }
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                width: 44
                                text: Math.round((panel.primary.opacity !== undefined
                                                  ? panel.primary.opacity : 1) * 100) + "%"
                                font.family: theme.fontFamily
                                font.pixelSize: theme.fontSizeSmall
                                color: theme.textSecondary
                                horizontalAlignment: Text.AlignRight
                            }
                        }
                    }

                    // Layer ordering
                    InspectorSection {
                        title: qsTr("Layer")

                        Row {
                            width: parent.width
                            spacing: 6

                            IconButton {
                                icon: "flip_to_back"
                                tooltip: qsTr("Send to back")
                                subtle: true
                                onClicked: undoManager.layerToBack()
                            }
                            IconButton {
                                icon: "vertical_align_bottom"
                                tooltip: qsTr("Send backward")
                                subtle: true
                                onClicked: undoManager.layerBackward()
                            }
                            IconButton {
                                icon: "vertical_align_top"
                                tooltip: qsTr("Bring forward")
                                subtle: true
                                onClicked: undoManager.layerForward()
                            }
                            IconButton {
                                icon: "flip_to_front"
                                tooltip: qsTr("Bring to front")
                                subtle: true
                                onClicked: undoManager.layerToFront()
                            }
                        }
                    }

                    // Actions
                    Row {
                        width: parent.width
                        spacing: 8

                        Button {
                            width: parent.width / 2 - 4
                            height: 38
                            text: qsTr("Duplicate")
                            font.family: theme.fontFamily
                            font.pixelSize: theme.fontSizeBody
                            onClicked: undoManager.duplicateSelection()
                            background: Rectangle {
                                radius: theme.radiusSm
                                color: parent.hovered ? theme.surfaceSunken : "transparent"
                                border.width: 1
                                border.color: theme.border
                            }
                            contentItem: Text {
                                text: parent.text
                                font: parent.font
                                color: theme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                        Button {
                            width: parent.width / 2 - 4
                            height: 38
                            text: qsTr("Delete")
                            font.family: theme.fontFamily
                            font.pixelSize: theme.fontSizeBody
                            onClicked: undoManager.removeSelection()
                            background: Rectangle {
                                radius: theme.radiusSm
                                color: parent.hovered ? theme.dangerSoft : "transparent"
                                border.width: 1
                                border.color: parent.hovered ? theme.danger : theme.border
                            }
                            contentItem: Text {
                                text: parent.text
                                font: parent.font
                                color: parent.hovered ? theme.danger : theme.textSecondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }
                }
            }
        }
    }

    Connections {
        target: canvasModel
        function onSelectionChanged() {
            if (!noteArea.activeFocus)
                noteArea.text = panel.hasSelection && panel.isNote
                                ? (panel.primary.noteText || "") : ""
            panel.refreshFontCombo()
            if (!opacitySlider.pressed)
                opacitySlider.value = panel.primary.opacity !== undefined
                                       ? panel.primary.opacity : 1
        }
        function onSelectedItemDataChanged() {
            if (!noteArea.activeFocus && panel.isNote)
                noteArea.text = panel.primary.noteText || ""
            if (!opacitySlider.pressed && panel.primary.opacity !== undefined)
                opacitySlider.value = panel.primary.opacity
        }
    }

    Connections {
        target: appController
        function onBoardNameChanged() {
            if (!nameField.activeFocus)
                nameField.text = appController.boardName
        }
    }
}
