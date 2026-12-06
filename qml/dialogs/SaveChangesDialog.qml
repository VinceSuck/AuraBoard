/*
 * AuraBoard — unsaved-changes confirmation.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

AuraDialog {
    id: root

    property string chosenAction: ""

    signal saveRequested()
    signal discardRequested()
    signal cancelRequested()

    width: 470
    title: qsTr("Save your changes?")
    closePolicy: Popup.CloseOnEscape

    function choose(action) {
        chosenAction = action
        close()
    }

    Text {
        Layout.fillWidth: true
        Layout.topMargin: 2
        text: qsTr("“%1” has changes that have not been saved. "
                   + "Save them before closing the board?").arg(appController.boardName)
        wrapMode: Text.WordWrap
        font.family: theme.fontFamily
        font.pixelSize: theme.fontSizeBody
        color: theme.textSecondary
        lineHeight: 1.3
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 8
        spacing: 8

        Item { Layout.fillWidth: true }

        AuraButton {
            text: qsTr("Cancel")
            onClicked: root.choose("cancel")
        }
        AuraButton {
            text: qsTr("Discard")
            danger: true
            onClicked: root.choose("discard")
        }
        AuraButton {
            text: qsTr("Save")
            filled: true
            onClicked: root.choose("save")
        }
    }

    onClosed: {
        const action = chosenAction
        chosenAction = ""
        if (action === "save")
            root.saveRequested()
        else if (action === "discard")
            root.discardRequested()
        else
            root.cancelRequested()
    }
}
