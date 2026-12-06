/*
 * AuraBoard — about window.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Layouts
import "../components"

AuraDialog {
    id: root

    width: 480
    title: qsTr("About AuraBoard")

    ColumnLayout {
        Layout.fillWidth: true
        Layout.topMargin: 2
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            Image {
                source: "qrc:/assets/icons/auraboard.svg"
                sourceSize.width: 128
                sourceSize.height: 128
                Layout.preferredWidth: 64
                Layout.preferredHeight: 64
                smooth: true
            }

            ColumnLayout {
                spacing: 2

                Text {
                    text: qsTr("AuraBoard")
                    font.family: theme.displayFamily
                    font.pixelSize: 24
                    font.weight: Font.Medium
                    color: theme.text
                }
                Text {
                    text: qsTr("Version %1").arg(Qt.application.version)
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeSmall
                    color: theme.textMuted
                }
            }
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("A calm, tactile moodboard for collecting images and notes "
                       + "on one infinite canvas. Built with Qt 6 and Qt Quick.")
            wrapMode: Text.WordWrap
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeBody
            color: theme.textSecondary
            lineHeight: 1.35
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: theme.border
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                text: qsTr("Free software")
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeSmall
                font.letterSpacing: 0.8
                font.capitalization: Font.AllUppercase
                color: theme.textMuted
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("AuraBoard is distributed under the GNU General Public "
                           + "License, version 3 or later. You are free to use, study, "
                           + "share and improve it.")
                wrapMode: Text.WordWrap
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeBody
                color: theme.textSecondary
                lineHeight: 1.3
            }
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("Roboto is used under the Apache License 2.0. "
                       + "Material Icons Round is used under the Apache License 2.0.")
            wrapMode: Text.WordWrap
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeSmall
            color: theme.textMuted
            lineHeight: 1.3
        }
    }

    AuraButton {
        Layout.alignment: Qt.AlignRight
        Layout.topMargin: 4
        text: qsTr("Close")
        filled: true
        onClicked: root.close()
    }
}
