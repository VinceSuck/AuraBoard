/*
 * AuraBoard — themed switch with an optional label.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Item {
    id: root

    property bool checked: false
    property string text: ""
    property string description: ""
    signal toggled(bool checked)

    implicitWidth: labelColumn.implicitWidth + (text.length > 0 ? 12 : 0) + 40
    implicitHeight: Math.max(24, labelColumn.implicitHeight)
    opacity: enabled ? 1.0 : 0.4

    Column {
        id: labelColumn
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        Text {
            text: root.text
            visible: root.text.length > 0
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeBody
            color: theme.text
        }
        Text {
            text: root.description
            visible: root.description.length > 0
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeSmall
            color: theme.textMuted
        }
    }

    Rectangle {
        id: track
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: 40
        height: 24
        radius: 12
        color: root.checked ? theme.accent : theme.surfaceSunken
        border.width: root.checked ? 0 : 1
        border.color: theme.border

        Behavior on color { ColorAnimation { duration: theme.animFast } }

        Rectangle {
            id: knob
            width: 18
            height: 18
            radius: 9
            y: 3
            x: root.checked ? track.width - width - 3 : 3
            color: root.checked ? theme.textOnAccent : theme.textMuted

            Behavior on x {
                NumberAnimation { duration: theme.animFast; easing.type: Easing.OutCubic }
            }
        }
    }

    HoverHandler {
        id: hover
        cursorShape: Qt.PointingHandCursor
        enabled: root.enabled
    }

    TapHandler {
        enabled: root.enabled
        acceptedButtons: Qt.LeftButton
        onTapped: root.toggled(!root.checked)
    }
}
