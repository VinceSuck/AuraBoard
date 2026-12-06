/*
 * AuraBoard — keyboard shortcut reference.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

AuraDialog {
    id: root

    property var rows: [
        { "group": qsTr("Project") },
        { "keys": "Ctrl N", "action": qsTr("New board") },
        { "keys": "Ctrl O", "action": qsTr("Open board") },
        { "keys": "Ctrl S", "action": qsTr("Save") },
        { "keys": "Ctrl Shift S", "action": qsTr("Save as") },
        { "keys": "Ctrl E", "action": qsTr("Export image") },
        { "keys": "Ctrl Q", "action": qsTr("Quit") },
        { "group": qsTr("Canvas") },
        { "keys": "Ctrl I", "action": qsTr("Import images") },
        { "keys": "N", "action": qsTr("Add a note") },
        { "keys": "Ctrl Z", "action": qsTr("Undo") },
        { "keys": "Ctrl Shift Z", "action": qsTr("Redo") },
        { "keys": "Ctrl D", "action": qsTr("Duplicate selection") },
        { "keys": "Ctrl A", "action": qsTr("Select all") },
        { "keys": "Delete", "action": qsTr("Remove selection") },
        { "keys": "Escape", "action": qsTr("Finish editing or clear selection") },
        { "group": qsTr("View") },
        { "keys": "+  /  −", "action": qsTr("Zoom in / out") },
        { "keys": "0", "action": qsTr("Actual size") },
        { "keys": "F", "action": qsTr("Fit the board") },
        { "keys": "G", "action": qsTr("Toggle the grid") },
        { "keys": "Ctrl scroll", "action": qsTr("Zoom around the pointer") },
        { "keys": "Space drag", "action": qsTr("Pan the canvas") }
    ]

    width: 540
    height: Math.min(650, Overlay.overlay ? Overlay.overlay.height - 60 : 620)
    title: qsTr("Keyboard shortcuts")

    Flickable {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.topMargin: 2
        contentWidth: width
        contentHeight: shortcuts.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
            width: 8
        }

        Column {
            id: shortcuts
            width: parent.width
            spacing: 0

            Repeater {
                model: root.rows

                Item {
                    required property var modelData
                    width: shortcuts.width
                    height: modelData.group !== undefined ? 38 : 30

                    Text {
                        visible: modelData.group !== undefined
                        anchors.left: parent.left
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 6
                        text: modelData.group || ""
                        font.family: theme.fontFamily
                        font.pixelSize: theme.fontSizeSmall
                        font.letterSpacing: 1.0
                        font.capitalization: Font.AllUppercase
                        font.weight: Font.Medium
                        color: theme.textMuted
                    }

                    Rectangle {
                        visible: modelData.group === undefined
                        anchors.verticalCenter: parent.verticalCenter
                        width: keysLabel.implicitWidth + 18
                        height: 22
                        radius: 6
                        color: theme.surfaceSunken
                        border.width: 1
                        border.color: theme.border

                        Text {
                            id: keysLabel
                            anchors.centerIn: parent
                            text: modelData.keys || ""
                            font.family: theme.fontFamily
                            font.pixelSize: 10
                            font.weight: Font.Medium
                            color: theme.textSecondary
                        }
                    }

                    Text {
                        visible: modelData.group === undefined
                        anchors.left: parent.left
                        anchors.leftMargin: 148
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.action || ""
                        font.family: theme.fontFamily
                        font.pixelSize: theme.fontSizeBody
                        color: theme.text
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    AuraButton {
        Layout.alignment: Qt.AlignRight
        Layout.topMargin: 4
        text: qsTr("Done")
        filled: true
        onClicked: root.close()
    }
}
