/*
 * AuraBoard — bottom status strip.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls

Rectangle {
    id: root

    property var canvas: null

    implicitHeight: 30
    color: theme.surface
    border.width: 0

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: theme.border
    }

    Row {
        anchors.left: parent.left
        anchors.leftMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        spacing: 14

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("%1 object%2").arg(canvasModel.count)
                                     .arg(canvasModel.count === 1 ? "" : "s")
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeSmall
            color: theme.textMuted
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: canvasModel.hasSelection
            text: qsTr("%1 selected").arg(canvasModel.selectionCount)
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeSmall
            color: theme.accentSoftText
        }

        Item {
            width: 1
            height: 14
            anchors.verticalCenter: parent.verticalCenter
            Rectangle { anchors.fill: parent; color: theme.border }
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Ctrl+scroll to zoom · Space-drag to pan")
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeSmall
            color: theme.textMuted
            visible: root.width > 900
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        spacing: 14

        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 5
            visible: appController.exportBusy
            BusyIndicator {
                width: 14
                height: 14
                running: appController.exportBusy
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Exporting…")
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeSmall
                color: theme.textSecondary
            }
        }

        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 5
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: "grid_on"
                size: 13
                color: settings.gridVisible ? theme.accent : theme.textMuted
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: settings.gridVisible ? qsTr("Grid on") : qsTr("Grid off")
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeSmall
                color: theme.textMuted
            }
        }

        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 5
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: "drag_indicator"
                size: 13
                color: settings.snapEnabled ? theme.accent : theme.textMuted
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: settings.snapEnabled ? qsTr("Snap on") : qsTr("Snap off")
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeSmall
                color: theme.textMuted
            }
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.canvas ? root.canvas.zoomPercent + "%" : "100%"
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeSmall
            font.weight: Font.Medium
            color: theme.textSecondary
        }
    }
}
