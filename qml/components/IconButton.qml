/*
 * AuraBoard — compact icon button used across the toolbar and inspector.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls

Item {
    id: root

    property string icon: ""
    property string tooltip: ""
    property bool checked: false
    property bool accent: false
    property bool destructive: false
    property bool subtle: false
    property int buttonSize: 36
    property int iconSize: 20

    signal clicked()

    implicitWidth: buttonSize
    implicitHeight: buttonSize
    opacity: enabled ? 1.0 : 0.38

    Rectangle {
        id: background
        anchors.fill: parent
        radius: theme.radiusSm
        color: {
            if (root.accent)
                return tap.pressed ? Qt.darker(theme.accent, 1.1)
                                   : (hover.hovered ? theme.accentHover : theme.accent)
            if (root.checked)
                return tap.pressed ? Qt.darker(theme.accentSoft, 1.06)
                                   : theme.accentSoft
            if (root.destructive && hover.hovered)
                return tap.pressed ? Qt.darker(theme.dangerSoft, 1.06) : theme.dangerSoft
            if (tap.pressed)
                return theme.surfaceSunken
            if (hover.hovered)
                return root.subtle ? theme.surfaceSunken : theme.surfaceElevated
            return "transparent"
        }
        border.width: root.checked && !root.accent ? 1 : 0
        border.color: theme.accent

        Behavior on color { ColorAnimation { duration: theme.animFast } }
    }

    Icon {
        anchors.centerIn: parent
        name: root.icon
        size: root.iconSize
        color: {
            if (root.accent)
                return theme.textOnAccent
            if (root.checked)
                return theme.accentSoftText
            if (root.destructive)
                return theme.danger
            if (root.subtle)
                return theme.textSecondary
            return theme.text
        }
    }

    HoverHandler {
        id: hover
        enabled: root.enabled
        cursorShape: Qt.PointingHandCursor
    }

    TapHandler {
        id: tap
        enabled: root.enabled
        acceptedButtons: Qt.LeftButton
        onTapped: root.clicked()
    }

    ToolTip.visible: hover.hovered && root.tooltip.length > 0
    ToolTip.text: root.tooltip
    ToolTip.delay: 450
}
