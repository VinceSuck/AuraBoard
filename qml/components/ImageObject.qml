/*
 * AuraBoard — image object rendering with graceful missing-asset state.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls

Item {
    id: root

    property url source
    property bool missing: false
    property string name: ""
    property bool selected: false

    readonly property bool failed: missing || image.status === Image.Error

    Rectangle {
        anchors.fill: frame
        anchors.topMargin: 7
        anchors.leftMargin: 3
        anchors.rightMargin: 3
        radius: theme.radiusSm
        color: theme.shadow
        opacity: 0.55
    }

    Rectangle {
        id: frame
        anchors.fill: parent
        radius: 6
        color: theme.surfaceSunken
        border.width: 1
        border.color: root.selected ? theme.selection : theme.border
        clip: true

        Image {
            id: image
            anchors.fill: parent
            source: root.missing ? "" : root.source
            asynchronous: true
            cache: true
            smooth: true
            mipmap: true
            fillMode: Image.PreserveAspectFit
            visible: status === Image.Ready && !root.missing
        }

        Rectangle {
            anchors.fill: parent
            visible: !image.visible && !root.failed
            color: theme.surfaceSunken

            BusyIndicator {
                anchors.centerIn: parent
                running: !image.visible && !root.failed
                width: 28
                height: 28
                palette.accent: theme.accent
            }
        }

        Rectangle {
            anchors.fill: parent
            visible: root.failed
            color: theme.surfaceSunken

            Column {
                anchors.centerIn: parent
                width: parent.width - 24
                spacing: 8

                Icon {
                    anchors.horizontalCenter: parent.horizontalCenter
                    name: "broken_image"
                    size: Math.min(38, Math.max(20, root.height * 0.18))
                    color: theme.textMuted
                }
                Text {
                    width: parent.width
                    text: qsTr("Image not found")
                    font.family: theme.fontFamily
                    font.pixelSize: Math.max(9, Math.min(theme.fontSizeBody, root.height * 0.09))
                    color: theme.textSecondary
                    horizontalAlignment: Text.AlignHCenter
                }
                Text {
                    width: parent.width
                    text: root.name
                    visible: root.name.length > 0
                    font.family: theme.fontFamily
                    font.pixelSize: Math.max(8, Math.min(theme.fontSizeSmall, root.height * 0.075))
                    color: theme.textMuted
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideMiddle
                }
            }
        }
    }
}
