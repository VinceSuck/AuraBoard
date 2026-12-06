/*
 * AuraBoard — application preferences.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

AuraDialog {
    id: root

    width: 560
    title: qsTr("Settings")

    component SectionLabel: Text {
        font.family: theme.fontFamily
        font.pixelSize: theme.fontSizeSmall
        font.letterSpacing: 1.0
        font.capitalization: Font.AllUppercase
        font.weight: Font.Medium
        color: theme.textMuted
    }

    component Divider: Rectangle {
        width: parent ? parent.width : 0
        height: 1
        color: theme.border
    }

    Flickable {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.topMargin: 2
        Layout.preferredHeight: 470
        contentWidth: width
        contentHeight: form.implicitHeight + 6
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
            width: 8
        }

        Column {
            id: form
            width: parent.width
            spacing: 14

            SectionLabel { text: qsTr("Appearance") }

            Row {
                width: parent.width
                spacing: 8

                AuraButton {
                    width: (form.width - 16) / 3
                    text: qsTr("Follow system")
                    filled: settings.themeMode === "system"
                    onClicked: settings.themeMode = "system"
                }
                AuraButton {
                    width: (form.width - 16) / 3
                    text: qsTr("Light")
                    filled: settings.themeMode === "light"
                    onClicked: settings.themeMode = "light"
                }
                AuraButton {
                    width: (form.width - 16) / 3
                    text: qsTr("Dark")
                    filled: settings.themeMode === "dark"
                    onClicked: settings.themeMode = "dark"
                }
            }

            Divider {}

            SectionLabel { text: qsTr("Canvas") }

            AuraSwitch {
                width: parent.width
                text: qsTr("Show grid")
                description: qsTr("A light reference grid behind your objects")
                checked: settings.gridVisible
                onToggled: (value) => settings.gridVisible = value
            }

            AuraSwitch {
                width: parent.width
                text: qsTr("Snap to grid")
                description: qsTr("Align movements and sizes to the grid")
                checked: settings.snapEnabled
                onToggled: (value) => settings.snapEnabled = value
            }

            Row {
                width: parent.width
                spacing: 12

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 92
                    text: qsTr("Grid size")
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeBody
                    color: theme.text
                }
                AuraSlider {
                    width: parent.width - 152
                    from: 8
                    to: 96
                    stepSize: 4
                    value: settings.gridSize
                    onMoved: settings.gridSize = value
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 48
                    text: Math.round(settings.gridSize) + " px"
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeSmall
                    color: theme.textSecondary
                    horizontalAlignment: Text.AlignRight
                }
            }

            Divider {}

            SectionLabel { text: qsTr("Interface") }

            AuraSwitch {
                width: parent.width
                text: qsTr("Show the inspector")
                description: qsTr("Keep the properties panel visible on the right")
                checked: settings.showInspector
                onToggled: (value) => settings.showInspector = value
            }

            Divider {}

            SectionLabel { text: qsTr("Export defaults") }

            Row {
                width: parent.width
                spacing: 12

                Column {
                    width: (form.width - 12) / 2
                    spacing: 5
                    Text {
                        text: qsTr("Scale")
                        font.family: theme.fontFamily
                        font.pixelSize: theme.fontSizeSmall
                        color: theme.textMuted
                    }
                    AuraComboBox {
                        width: parent.width
                        model: [qsTr("1× — actual size"), qsTr("2×"), qsTr("3×"), qsTr("4×")]
                        currentIndex: Math.max(0, Math.min(3, settings.exportScale - 1))
                        onActivated: (index) => settings.exportScale = index + 1
                    }
                }

                Column {
                    width: (form.width - 12) / 2
                    spacing: 5
                    Text {
                        text: qsTr("JPEG quality — %1").arg(settings.jpegQuality)
                        font.family: theme.fontFamily
                        font.pixelSize: theme.fontSizeSmall
                        color: theme.textMuted
                    }
                    AuraSlider {
                        width: parent.width
                        from: 40
                        to: 100
                        stepSize: 1
                        value: settings.jpegQuality
                        onMoved: settings.jpegQuality = Math.round(value)
                    }
                }
            }

            AuraSwitch {
                width: parent.width
                text: qsTr("Include the board background")
                description: qsTr("Turn off for a transparent PNG")
                checked: settings.exportBackground
                onToggled: (value) => settings.exportBackground = value
            }

            Divider {}

            SectionLabel { text: qsTr("Recent boards") }

            Row {
                width: parent.width
                spacing: 10

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - 140
                    text: settings.recentFiles.length > 0
                          ? qsTr("%1 saved board%2 remembered")
                                .arg(settings.recentFiles.length)
                                .arg(settings.recentFiles.length === 1 ? "" : "s")
                          : qsTr("No recent boards yet")
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeBody
                    color: theme.textSecondary
                }

                AuraButton {
                    width: 130
                    text: qsTr("Clear list")
                    enabled: settings.recentFiles.length > 0
                    onClicked: settings.clearRecentFiles()
                }
            }
        }
    }

    AuraButton {
        Layout.alignment: Qt.AlignRight
        Layout.topMargin: 6
        text: qsTr("Done")
        filled: true
        onClicked: root.close()
    }
}
