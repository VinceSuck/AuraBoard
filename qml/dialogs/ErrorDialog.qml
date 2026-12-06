/*
 * AuraBoard — modal error report.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Layouts
import "../components"

AuraDialog {
    id: root

    property string message: ""

    width: 460
    title: qsTr("Something went wrong")

    function show(title, message) {
        root.title = title
        root.message = message
        open()
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 4
        spacing: 14

        Rectangle {
            Layout.alignment: Qt.AlignTop
            width: 44
            height: 44
            radius: 14
            color: theme.dangerSoft

            Icon {
                anchors.centerIn: parent
                name: "warning"
                size: 22
                color: theme.danger
            }
        }

        Text {
            Layout.fillWidth: true
            text: root.message
            wrapMode: Text.WordWrap
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeBody
            color: theme.textSecondary
            lineHeight: 1.3
        }
    }

    AuraButton {
        Layout.alignment: Qt.AlignRight
        Layout.topMargin: 6
        text: qsTr("Close")
        filled: true
        onClicked: root.close()
    }
}
