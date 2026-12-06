/*
 * AuraBoard — application overflow menu.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls

Menu {
    id: root

    signal newRequested()
    signal openRequested()
    signal openRecentRequested(string path)
    signal saveRequested()
    signal saveAsRequested()
    signal exportRequested()
    signal settingsRequested()
    signal shortcutsRequested()
    signal aboutRequested()
    signal quitRequested()

    width: 252
    padding: 6
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        radius: theme.radiusMd
        color: theme.surfaceElevated
        border.width: 1
        border.color: theme.borderStrong
    }

    component Entry: MenuItem {
        id: entry
        implicitHeight: 34
        leftPadding: 10
        rightPadding: 10
        checkable: false

        contentItem: Row {
            spacing: 8
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: entry.checked ? "check" : ""
                size: 14
                color: theme.accent
                visible: entry.checked
                width: visible ? 14 : 0
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: entry.text
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeBody
                color: entry.enabled
                       ? (entry.highlighted || entry.checked ? theme.accentSoftText : theme.text)
                       : theme.textMuted
                elide: Text.ElideRight
            }
        }

        background: Rectangle {
            radius: theme.radiusSm
            color: (entry.highlighted || entry.checked) ? theme.accentSoft : "transparent"
        }
    }

    Entry {
        text: qsTr("New board")
        onTriggered: root.newRequested()
    }
    Entry {
        text: qsTr("Open board…")
        onTriggered: root.openRequested()
    }
    Entry {
        text: qsTr("Save")
        onTriggered: root.saveRequested()
    }
    Entry {
        text: qsTr("Save as…")
        onTriggered: root.saveAsRequested()
    }

    MenuSeparator {
        contentItem: Rectangle { implicitHeight: 1; color: theme.border }
    }

    Menu {
        id: recentMenu
        title: qsTr("Open recent")
        width: 310
        enabled: settings.recentFiles.length > 0
        background: Rectangle {
            radius: theme.radiusMd
            color: theme.surfaceElevated
            border.width: 1
            border.color: theme.borderStrong
        }

        Repeater {
            model: settings.recentFiles

            Entry {
                required property string modelData
                text: modelData.split("/").pop()
                onTriggered: root.openRecentRequested(modelData)
            }
        }

        Entry {
            visible: settings.recentFiles.length === 0
            enabled: false
            text: qsTr("No recent boards")
        }
    }

    MenuSeparator {
        contentItem: Rectangle { implicitHeight: 1; color: theme.border }
    }

    Entry {
        text: qsTr("Export image…")
        onTriggered: root.exportRequested()
    }

    MenuSeparator {
        contentItem: Rectangle { implicitHeight: 1; color: theme.border }
    }

    Menu {
        title: qsTr("Appearance")
        width: 180
        background: Rectangle {
            radius: theme.radiusMd
            color: theme.surfaceElevated
            border.width: 1
            border.color: theme.borderStrong
        }

        Entry {
            text: qsTr("System")
            checkable: true
            checked: settings.themeMode === "system"
            onTriggered: settings.themeMode = "system"
        }
        Entry {
            text: qsTr("Light")
            checkable: true
            checked: settings.themeMode === "light"
            onTriggered: settings.themeMode = "light"
        }
        Entry {
            text: qsTr("Dark")
            checkable: true
            checked: settings.themeMode === "dark"
            onTriggered: settings.themeMode = "dark"
        }
    }

    Entry {
        text: qsTr("Settings…")
        onTriggered: root.settingsRequested()
    }
    Entry {
        text: qsTr("Keyboard shortcuts")
        onTriggered: root.shortcutsRequested()
    }
    Entry {
        text: qsTr("About AuraBoard")
        onTriggered: root.aboutRequested()
    }

    MenuSeparator {
        contentItem: Rectangle { implicitHeight: 1; color: theme.border }
    }

    Entry {
        text: qsTr("Quit")
        onTriggered: root.quitRequested()
    }
}
