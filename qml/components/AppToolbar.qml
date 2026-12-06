/*
 * AuraBoard — top application bar.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    property var canvas: null

    signal newRequested()
    signal openRequested()
    signal openRecentRequested(string path)
    signal saveRequested()
    signal saveAsRequested()
    signal importRequested()
    signal exportRequested()
    signal settingsRequested()
    signal shortcutsRequested()
    signal aboutRequested()
    signal quitRequested()

    implicitHeight: 64
    color: theme.surface

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: theme.border
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 10

        // Brand and board identity -------------------------------------------
        RowLayout {
            spacing: 10

            Image {
                source: "qrc:/assets/icons/auraboard.svg"
                sourceSize.width: 72
                sourceSize.height: 72
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                smooth: true
            }

            Column {
                Layout.preferredWidth: Math.min(260, boardTitle.implicitWidth)
                spacing: 1

                Row {
                    spacing: 6

                    Text {
                        id: boardTitle
                        text: appController.boardName
                        font.family: theme.displayFamily
                        font.pixelSize: theme.fontSizeSubtitle
                        font.weight: Font.Medium
                        color: theme.text
                        elide: Text.ElideRight
                        width: Math.min(implicitWidth, 210)
                    }

                    Rectangle {
                        width: 6
                        height: 6
                        radius: 3
                        color: theme.accent
                        visible: appController.dirty
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                Text {
                    width: parent.width
                    text: appController.hasFilePath
                          ? (appController.dirty ? qsTr("Unsaved changes") : appController.currentFileName)
                          : qsTr("Not saved yet")
                    font.family: theme.fontFamily
                    font.pixelSize: 10
                    color: appController.dirty ? theme.accentSoftText : theme.textMuted
                    elide: Text.ElideMiddle
                }
            }
        }

        Item { Layout.fillWidth: true }

        ToolbarGroup {
            IconButton {
                icon: "undo"
                tooltip: undoManager.canUndo
                         ? qsTr("Undo %1").arg(undoManager.undoText) : qsTr("Nothing to undo")
                enabled: undoManager.canUndo
                onClicked: undoManager.undo()
            }
            IconButton {
                icon: "redo"
                tooltip: undoManager.canRedo
                         ? qsTr("Redo %1").arg(undoManager.redoText) : qsTr("Nothing to redo")
                enabled: undoManager.canRedo
                onClicked: undoManager.redo()
            }
        }

        ToolbarGroup {
            IconButton {
                icon: settings.gridVisible ? "grid_on" : "grid_off"
                tooltip: settings.gridVisible ? qsTr("Hide grid (G)")
                                              : qsTr("Show grid (G)")
                checked: settings.gridVisible
                onClicked: settings.gridVisible = !settings.gridVisible
            }
            IconButton {
                icon: "open_with"
                tooltip: qsTr("Pan tool (hold Space)")
                checked: root.canvas ? root.canvas.panMode : false
                onClicked: if (root.canvas) root.canvas.panMode = !root.canvas.panMode
            }
        }

        ToolbarGroup {
            IconButton {
                icon: "zoom_out"
                tooltip: qsTr("Zoom out (−)")
                enabled: root.canvas && root.canvas.zoom > root.canvas.minZoom
                onClicked: if (root.canvas) root.canvas.zoomOut()
            }
            Text {
                width: 46
                height: 34
                text: root.canvas ? root.canvas.zoomPercent + "%" : "100%"
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeSmall
                font.weight: Font.Medium
                color: theme.textSecondary
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            IconButton {
                icon: "zoom_in"
                tooltip: qsTr("Zoom in (+)")
                enabled: root.canvas && root.canvas.zoom < root.canvas.maxZoom
                onClicked: if (root.canvas) root.canvas.zoomIn()
            }
            IconButton {
                icon: "fit_screen"
                tooltip: qsTr("Fit board (F)")
                onClicked: if (root.canvas) root.canvas.fitView()
            }
        }

        ToolbarGroup {
            IconButton {
                icon: "note_add"
                tooltip: qsTr("Add note (N)")
                onClicked: if (root.canvas) root.canvas.addNote()
            }
            IconButton {
                icon: "image"
                tooltip: qsTr("Import images (Ctrl+I)")
                onClicked: root.importRequested()
            }
        }

        Button {
            id: exportButton
            Layout.preferredHeight: 36
            Layout.preferredWidth: 106
            padding: 0
            text: qsTr("Export")
            onClicked: root.exportRequested()

            background: Rectangle {
                radius: theme.radiusSm
                color: exportButton.pressed ? Qt.darker(theme.accent, 1.1)
                                            : (exportButton.hovered ? theme.accentHover
                                                                    : theme.accent)
                Behavior on color { ColorAnimation { duration: theme.animFast } }
            }

            contentItem: Row {
                spacing: 7
                anchors.centerIn: parent
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    name: "download"
                    size: 17
                    color: theme.textOnAccent
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: exportButton.text
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeBody
                    font.weight: Font.Medium
                    color: theme.textOnAccent
                }
            }
        }

        ToolbarGroup {
            IconButton {
                icon: "dashboard_customize"
                tooltip: settings.showInspector ? qsTr("Hide inspector")
                                                : qsTr("Show inspector")
                checked: settings.showInspector
                onClicked: settings.showInspector = !settings.showInspector
            }
            IconButton {
                icon: theme.dark ? "light_mode" : "dark_mode"
                tooltip: theme.dark ? qsTr("Switch to light theme")
                                    : qsTr("Switch to dark theme")
                onClicked: settings.themeMode = theme.dark ? "light" : "dark"
            }
            IconButton {
                id: menuButton
                icon: "more_vert"
                tooltip: qsTr("More")
                onClicked: {
                    const point = menuButton.mapToItem(root, 0, menuButton.height)
                    overflowMenu.x = Math.min(root.width - overflowMenu.width - 10, point.x)
                    overflowMenu.y = point.y + 6
                    overflowMenu.open()
                }
            }
        }
    }

    AppMenu {
        id: overflowMenu

        onNewRequested: root.newRequested()
        onOpenRequested: root.openRequested()
        onOpenRecentRequested: (path) => root.openRecentRequested(path)
        onSaveRequested: root.saveRequested()
        onSaveAsRequested: root.saveAsRequested()
        onExportRequested: root.exportRequested()
        onSettingsRequested: root.settingsRequested()
        onShortcutsRequested: root.shortcutsRequested()
        onAboutRequested: root.aboutRequested()
        onQuitRequested: root.quitRequested()
    }
}
