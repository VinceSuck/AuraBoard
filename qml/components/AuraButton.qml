/*
 * AuraBoard — themed push button.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls

Button {
    id: root

    property bool filled: false
    property bool danger: false

    implicitHeight: 38
    leftPadding: 16
    rightPadding: 16
    font.family: theme.fontFamily
    font.pixelSize: theme.fontSizeBody
    font.weight: filled ? Font.Medium : Font.Normal

    background: Rectangle {
        radius: theme.radiusSm
        color: {
            if (root.filled)
                return root.pressed ? Qt.darker(theme.accent, 1.1)
                                    : (root.hovered ? theme.accentHover : theme.accent)
            if (root.danger)
                return root.hovered ? theme.dangerSoft : "transparent"
            return root.hovered ? theme.surfaceSunken : "transparent"
        }
        border.width: root.filled ? 0 : 1
        border.color: root.danger ? (root.hovered ? theme.danger : theme.border)
                                  : theme.border
        Behavior on color { ColorAnimation { duration: theme.animFast } }
    }

    contentItem: Text {
        text: root.text
        font: root.font
        color: root.filled ? theme.textOnAccent
                           : (root.danger ? theme.danger : theme.text)
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
