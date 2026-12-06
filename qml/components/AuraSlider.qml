/*
 * AuraBoard — themed slider.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls

Slider {
    id: control

    implicitHeight: 28
    leftPadding: 10
    rightPadding: 10

    background: Rectangle {
        x: control.leftPadding
        y: (control.height - height) / 2
        width: control.availableWidth
        height: 4
        radius: 2
        color: theme.surfaceSunken

        Rectangle {
            width: control.visualPosition * parent.width
            height: parent.height
            radius: parent.radius
            color: theme.accent
        }
    }

    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: (control.height - height) / 2
        width: 16
        height: 16
        radius: 8
        color: theme.surfaceElevated
        border.width: 2
        border.color: control.pressed ? theme.accentHover : theme.accent
        scale: control.pressed ? 1.15 : 1.0
        Behavior on scale { NumberAnimation { duration: theme.animFast } }
    }
}
