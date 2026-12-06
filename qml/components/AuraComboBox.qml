/*
 * AuraBoard — themed combo box.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls

ComboBox {
    id: control

    implicitHeight: 36
    leftPadding: 12
    rightPadding: 34
    topPadding: 0
    bottomPadding: 0
    font.family: theme.fontFamily
    font.pixelSize: theme.fontSizeBody

    contentItem: Text {
        leftPadding: 0
        rightPadding: 0
        text: control.displayText
        font: control.font
        color: control.enabled ? theme.text : theme.textMuted
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    indicator: Icon {
        x: control.width - width - 10
        y: (control.height - height) / 2
        name: "expand_more"
        size: 18
        color: theme.textSecondary
        rotation: control.popup.visible ? 180 : 0
        Behavior on rotation { NumberAnimation { duration: theme.animFast } }
    }

    background: Rectangle {
        radius: theme.radiusSm
        color: control.hovered ? theme.surfaceElevated : theme.surfaceSunken
        border.width: control.activeFocus || control.popup.visible ? 1.5 : 1
        border.color: control.activeFocus || control.popup.visible ? theme.accent
                                                                   : theme.border
        Behavior on color { ColorAnimation { duration: theme.animFast } }
    }

    popup: Popup {
        y: control.height + 6
        width: control.width
        implicitHeight: contentItem.implicitHeight + 8
        padding: 4

        contentItem: ListView {
            clip: true
            implicitHeight: Math.min(contentHeight, 280)
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            ScrollIndicator.vertical: ScrollIndicator {}
        }

        background: Rectangle {
            radius: theme.radiusMd
            color: theme.surfaceElevated
            border.width: 1
            border.color: theme.borderStrong
        }
    }

    delegate: ItemDelegate {
        width: control.width - 8
        height: 36
        highlighted: control.highlightedIndex === index

        contentItem: Text {
            text: control.textRole ? model[control.textRole] : modelData
            font.family: theme.fontFamily
            font.pixelSize: theme.fontSizeBody
            color: highlighted ? theme.accentSoftText : theme.text
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        background: Rectangle {
            radius: theme.radiusSm
            color: parent.highlighted ? theme.accentSoft : "transparent"
        }
    }
}
