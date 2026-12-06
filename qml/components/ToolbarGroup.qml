/*
 * AuraBoard — grouped toolbar surface.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Rectangle {
    id: root

    default property alias content: row.data
    property alias spacing: row.spacing

    implicitWidth: row.implicitWidth + 12
    implicitHeight: 40
    radius: theme.radiusMd
    color: theme.surface
    border.width: 1
    border.color: theme.border

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 2
    }
}
