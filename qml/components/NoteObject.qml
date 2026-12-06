/*
 * AuraBoard — editable sticky note.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Item {
    id: root

    property string itemId: ""
    property string text: ""
    property string fontFamily: theme.fontFamily
    property int fontSize: 18
    property color textColor: theme.text
    property color paperColor: "#F6E7B2"
    property string alignment: "left"
    property bool editing: false
    property bool selected: false

    readonly property int hAlign: alignment === "center" ? Text.AlignHCenter
                              : alignment === "right" ? Text.AlignRight
                                                      : Text.AlignLeft
    property bool syncing: false
    property bool hadFocus: false

    Rectangle {
        anchors.fill: card
        anchors.topMargin: 8
        anchors.leftMargin: 3
        anchors.rightMargin: 3
        radius: theme.radiusMd
        color: theme.shadow
        opacity: 0.5
    }

    Rectangle {
        id: card
        anchors.fill: parent
        radius: 10
        color: root.paperColor
        border.width: 1
        border.color: Qt.rgba(0, 0, 0, theme.dark ? 0.28 : 0.07)
        clip: true

        // A faint paper fold line at the top gives notes a tactile feel.
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 3
            radius: parent.radius
            color: Qt.rgba(0, 0, 0, 0.045)
        }

        Text {
            id: display
            visible: !root.editing
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            anchors.topMargin: 16
            anchors.bottomMargin: 16
            text: root.text
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            font.family: root.fontFamily
            font.pixelSize: root.fontSize
            color: root.textColor
            horizontalAlignment: root.hAlign
            verticalAlignment: Text.AlignTop
            clip: true
        }

        Text {
            visible: !root.editing && root.text.length === 0
            anchors.fill: parent
            anchors.margins: 18
            text: qsTr("Double-click to write…")
            font.family: root.fontFamily
            font.pixelSize: root.fontSize
            font.italic: true
            color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.42)
            horizontalAlignment: root.hAlign
            verticalAlignment: Text.AlignTop
            wrapMode: Text.WordWrap
        }

        TextEdit {
            id: editor
            visible: root.editing
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            anchors.topMargin: 16
            anchors.bottomMargin: 16
            textFormat: TextEdit.PlainText
            wrapMode: TextEdit.Wrap
            selectByMouse: true
            persistentSelection: false
            selectionColor: theme.accent
            selectedTextColor: theme.textOnAccent
            color: root.textColor
            font.family: root.fontFamily
            font.pixelSize: root.fontSize
            horizontalAlignment: root.hAlign
            clip: true
            activeFocusOnPress: true
            cursorVisible: root.editing && activeFocus

            onTextChanged: {
                if (!root.syncing && root.editing)
                    canvasModel.setNoteTextLive(root.itemId, text)
            }
            onActiveFocusChanged: {
                if (activeFocus) {
                    root.hadFocus = true
                } else if (root.hadFocus && root.editing) {
                    root.hadFocus = false
                    canvasModel.endNoteEdit()
                }
            }
        }
    }

    onEditingChanged: {
        if (editing) {
            syncing = true
            editor.text = root.text
            syncing = false
            hadFocus = false
            // The editor only becomes visible in this same binding pass; asking
            // for focus immediately would be undone when the item turns visible.
            Qt.callLater(function() {
                if (root.editing && editor.visible)
                    editor.forceActiveFocus()
            })
        } else {
            hadFocus = false
        }
    }
}
