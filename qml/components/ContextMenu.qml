/*
 * AuraBoard — object context menu.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls

Menu {
    id: root

    property bool noteTarget: false
    property bool canLayer: false

    width: 224
    padding: 6
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        radius: theme.radiusMd
        color: theme.surfaceElevated
        border.width: 1
        border.color: theme.borderStrong
    }

    component Entry: MenuItem {
        id: entry
        implicitHeight: 34
        leftPadding: 10
        rightPadding: 10

        contentItem: Text {
            text: entry.text
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeBody
            color: entry.enabled ? (entry.highlighted ? theme.accentSoftText : theme.text)
                                 : theme.textMuted
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        background: Rectangle {
            radius: theme.radiusSm
            color: entry.highlighted ? theme.accentSoft : "transparent"
        }
    }

    Entry {
        text: qsTr("Edit note")
        visible: root.noteTarget
        height: visible ? implicitHeight : 0
        onTriggered: canvasModel.beginNoteEdit(canvasModel.primaryId)
    }
    Entry {
        text: qsTr("Duplicate")
        onTriggered: undoManager.duplicateSelection()
    }
    Entry {
        text: qsTr("Delete")
        onTriggered: undoManager.removeSelection()
    }
    MenuSeparator {
        contentItem: Rectangle {
            implicitHeight: 1
            color: theme.border
        }
    }
    Entry {
        text: qsTr("Bring to front")
        onTriggered: undoManager.layerToFront()
    }
    Entry {
        text: qsTr("Bring forward")
        onTriggered: undoManager.layerForward()
    }
    Entry {
        text: qsTr("Send backward")
        onTriggered: undoManager.layerBackward()
    }
    Entry {
        text: qsTr("Send to back")
        onTriggered: undoManager.layerToBack()
    }
}
