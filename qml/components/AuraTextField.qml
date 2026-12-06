/*
 * AuraBoard — themed single-line text field.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls

TextField {
    id: control

    implicitHeight: 36
    leftPadding: 12
    rightPadding: 12
    topPadding: 0
    bottomPadding: 0
    color: theme.text
    placeholderTextColor: theme.textMuted
    selectionColor: theme.accent
    selectedTextColor: theme.textOnAccent
    font.family: theme.fontFamily
    font.pixelSize: theme.fontSizeBody
    selectByMouse: true
    verticalAlignment: TextInput.AlignVCenter

    background: Rectangle {
        radius: theme.radiusSm
        color: theme.surfaceSunken
        border.width: control.activeFocus ? 1.5 : 1
        border.color: control.activeFocus ? theme.accent : theme.border

        Behavior on border.color { ColorAnimation { duration: theme.animFast } }
    }
}
