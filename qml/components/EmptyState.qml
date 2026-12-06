/*
 * AuraBoard — first-run and empty-board invitation.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Item {
    id: root

    signal addNoteRequested()
    signal importRequested()

    Rectangle {
        id: card
        anchors.centerIn: parent
        width: Math.min(420, parent.width - 56)
        height: content.implicitHeight + 56
        radius: theme.radiusXl
        color: theme.surfaceElevated
        border.width: 1
        border.color: theme.border
        opacity: 0
        scale: 0.97

        Component.onCompleted: {
            opacity = 1
            scale = 1
        }

        Behavior on opacity { NumberAnimation { duration: theme.animSlow } }
        Behavior on scale {
            NumberAnimation { duration: theme.animSlow; easing.type: Easing.OutCubic }
        }

        Column {
            id: content
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 36
            anchors.rightMargin: 36
            spacing: 16

            Rectangle {
                width: 54
                height: 54
                radius: 16
                color: theme.accentSoft
                anchors.horizontalCenter: parent.horizontalCenter

                Icon {
                    anchors.centerIn: parent
                    name: "dashboard_customize"
                    size: 26
                    color: theme.accent
                }
            }

            Text {
                width: parent.width
                text: qsTr("A quiet place for your ideas")
                font.family: theme.displayFamily
                font.pixelSize: 22
                font.weight: Font.Medium
                color: theme.text
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            Text {
                width: parent.width
                text: qsTr("Drop images here, or start with a note. "
                           + "Everything lives on one calm canvas.")
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeBody
                color: theme.textSecondary
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                lineHeight: 1.25
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 10

                AuraButton {
                    text: qsTr("Add a note")
                    filled: true
                    onClicked: root.addNoteRequested()
                }
                AuraButton {
                    text: qsTr("Import images")
                    onClicked: root.importRequested()
                }
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 6

                Text {
                    text: qsTr("or drop files anywhere")
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeSmall
                    color: theme.textMuted
                }
            }
        }
    }
}
