/*
 * AuraBoard — transient bottom-centre notification.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Item {
    id: root

    property string message: ""
    property bool isError: false
    property bool shown: false

    implicitWidth: pill.implicitWidth
    implicitHeight: 46
    opacity: shown ? 1 : 0
    y: shown ? 0 : 10

    Behavior on opacity { NumberAnimation { duration: theme.animNormal } }
    Behavior on y {
        NumberAnimation { duration: theme.animNormal; easing.type: Easing.OutCubic }
    }

    Rectangle {
        id: pill
        anchors.centerIn: parent
        width: row.implicitWidth + 36
        height: 40
        radius: 20
        color: root.isError ? theme.danger : theme.text
        border.width: 0

        Row {
            id: row
            anchors.centerIn: parent
            spacing: 8

            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: root.isError ? "warning" : "check"
                size: 16
                color: root.isError ? theme.textOnAccent : theme.surface
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: root.message
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeBody
                font.weight: Font.Medium
                color: root.isError ? theme.textOnAccent : theme.surface
            }
        }
    }

    Timer {
        id: timer
        interval: 3200
        onTriggered: root.shown = false
    }

    function show(text, error) {
        message = text
        isError = error === true
        shown = true
        timer.restart()
    }
}
