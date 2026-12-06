/*
 * AuraBoard — small board statistic.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Column {
    id: root

    property int value: 0
    property string label: ""

    spacing: 0

    Text {
        text: root.value
        font.family: theme.displayFamily
        font.pixelSize: 22
        font.weight: Font.Medium
        color: theme.text
    }
    Text {
        text: root.label
        font.family: theme.fontFamily
        font.pixelSize: theme.fontSizeSmall
        color: theme.textMuted
    }
}
