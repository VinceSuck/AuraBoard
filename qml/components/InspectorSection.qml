/*
 * AuraBoard — inspector section with an uppercase caption.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Column {
    id: root

    property string title: ""
    default property alias content: inner.data
    width: parent ? parent.width : 0
    spacing: 10

    Text {
        width: parent.width
        text: root.title
        font.family: theme.fontFamily
        font.pixelSize: theme.fontSizeSmall
        font.letterSpacing: 1.0
        font.capitalization: Font.AllUppercase
        font.weight: Font.Medium
        color: theme.textMuted
    }

    Column {
        id: inner
        width: parent.width
        spacing: 8
    }
}
