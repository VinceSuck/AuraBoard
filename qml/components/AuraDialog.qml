/*
 * AuraBoard — themed modal dialog shell.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: control

    property bool showCloseButton: true
    property string eyebrow: ""

    modal: true
    anchors.centerIn: Overlay.overlay
    width: 520
    padding: 0
    leftPadding: 24
    rightPadding: 24
    bottomPadding: 24
    topPadding: 0
    closePolicy: Popup.CloseOnEscape
    font.family: theme.fontFamily
    standardButtons: Dialog.NoButton

    Overlay.modal: Rectangle {
        color: theme.dark ? Qt.rgba(0, 0, 0, 0.55) : Qt.rgba(0.16, 0.14, 0.12, 0.32)
        Behavior on color { ColorAnimation { duration: theme.animNormal } }
    }

    enter: Transition {
        ParallelAnimation {
            NumberAnimation {
                property: "opacity"; from: 0; to: 1
                duration: theme.animNormal; easing.type: Easing.OutCubic
            }
            NumberAnimation {
                property: "scale"; from: 0.97; to: 1
                duration: theme.animNormal; easing.type: Easing.OutCubic
            }
        }
    }
    exit: Transition {
        NumberAnimation {
            property: "opacity"; from: 1; to: 0
            duration: theme.animFast; easing.type: Easing.InCubic
        }
    }

    background: Rectangle {
        radius: theme.radiusXl
        color: theme.surfaceElevated
        border.width: 1
        border.color: theme.border

        layer.enabled: true
    }

    header: Item {
        implicitHeight: 64

        Column {
            anchors.left: parent.left
            anchors.leftMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            Text {
                visible: control.eyebrow.length > 0
                text: control.eyebrow
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeSmall
                font.letterSpacing: 1.1
                font.capitalization: Font.AllUppercase
                color: theme.textMuted
            }
            Text {
                text: control.title
                font.family: theme.displayFamily
                font.pixelSize: theme.fontSizeTitle
                font.weight: Font.Medium
                color: theme.text
            }
        }

        IconButton {
            visible: control.showCloseButton
            anchors.right: parent.right
            anchors.rightMargin: 18
            anchors.verticalCenter: parent.verticalCenter
            icon: "close"
            tooltip: qsTr("Close")
            subtle: true
            onClicked: control.close()
        }
    }

    contentItem: ColumnLayout {
        spacing: 16
    }
}
