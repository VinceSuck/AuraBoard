/*
 * AuraBoard — export destination, format and sizing.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import "../components"

AuraDialog {
    id: root

    property int formatIndex: 0
    property int scaleIndex: Math.max(0, Math.min(3, settings.exportScale - 1))
    property bool includeBackground: settings.exportBackground
    property int quality: settings.jpegQuality
    property bool pathEdited: false

    readonly property string format: formatIndex === 1 ? "jpeg" : "png"
    readonly property real exportScale: scaleIndex + 1
    readonly property var pixelSize: {
        // Touch the bounds so the binding updates as the board changes.
        const bounds = canvasModel.contentBounds
        return appController.exportPixelSize(exportScale)
    }
    readonly property bool tooLarge: pixelSize && pixelSize.width > 0
                                     && (pixelSize.width > 16384 || pixelSize.height > 16384
                                         || pixelSize.width * pixelSize.height > 120000000)
    readonly property bool ready: canvasModel.count > 0 && pathField.text.trim().length > 0
                                  && !tooLarge && !appController.exportBusy

    width: 520
    title: qsTr("Export image")

    function urlToPath(url) {
        const text = url.toString()
        if (text.indexOf("file://") === 0)
            return decodeURIComponent(text.substring(7))
        return decodeURIComponent(text)
    }

    function begin() {
        pathEdited = false
        formatIndex = 0
        scaleIndex = Math.max(0, Math.min(3, settings.exportScale - 1))
        includeBackground = settings.exportBackground
        quality = settings.jpegQuality
        formatCombo.currentIndex = 0
        scaleCombo.currentIndex = scaleIndex
        pathField.text = appController.suggestedExportPath(format)
        open()
    }

    function ensureExtension(path) {
        const trimmed = path.trim()
        if (trimmed.length === 0)
            return trimmed
        const lower = trimmed.toLowerCase()
        const suffix = format === "jpeg" ? ".jpg" : ".png"
        if (format === "jpeg" && (lower.endsWith(".jpg") || lower.endsWith(".jpeg")))
            return trimmed
        if (format === "png" && lower.endsWith(".png"))
            return trimmed
        return trimmed + suffix
    }

    ColumnLayout {
        Layout.fillWidth: true
        Layout.topMargin: 2
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 5

                Text {
                    text: qsTr("Format")
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeSmall
                    color: theme.textMuted
                }
                AuraComboBox {
                    id: formatCombo
                    Layout.fillWidth: true
                    model: [qsTr("PNG — lossless"), qsTr("JPEG — smaller file")]
                    currentIndex: root.formatIndex
                    onActivated: (index) => {
                        root.formatIndex = index
                        if (!root.pathEdited)
                            pathField.text = appController.suggestedExportPath(root.format)
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 5

                Text {
                    text: qsTr("Scale")
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeSmall
                    color: theme.textMuted
                }
                AuraComboBox {
                    id: scaleCombo
                    Layout.fillWidth: true
                    model: [qsTr("1× — actual size"), qsTr("2× — crisp"), qsTr("3×"), qsTr("4×")]
                    currentIndex: root.scaleIndex
                    onActivated: (index) => root.scaleIndex = index
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Text {
                text: qsTr("Destination")
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeSmall
                color: theme.textMuted
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                AuraTextField {
                    id: pathField
                    Layout.fillWidth: true
                    placeholderText: qsTr("Choose where to save the image")
                    onTextEdited: root.pathEdited = true
                }
                AuraButton {
                    text: qsTr("Browse…")
                    onClicked: exportFileDialog.open()
                }
            }
        }

        AuraSwitch {
            Layout.fillWidth: true
            text: qsTr("Include the board background")
            description: qsTr("Turn off to export a transparent PNG")
            checked: root.includeBackground
            onToggled: (value) => root.includeBackground = value
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            visible: root.formatIndex === 1

            Text {
                text: qsTr("JPEG quality — %1%").arg(root.quality)
                font.family: theme.fontFamily
                font.pixelSize: theme.fontSizeSmall
                color: theme.textMuted
            }
            AuraSlider {
                Layout.fillWidth: true
                from: 40
                to: 100
                stepSize: 1
                value: root.quality
                onMoved: root.quality = Math.round(value)
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 2
            height: 52
            radius: theme.radiusSm
            color: root.tooLarge ? theme.dangerSoft : theme.surfaceSunken
            border.width: 1
            border.color: root.tooLarge ? theme.danger : theme.border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 8

                Icon {
                    name: root.tooLarge ? "warning" : "photo_size_select_large"
                    size: 18
                    color: root.tooLarge ? theme.danger : theme.textSecondary
                }
                Text {
                    Layout.fillWidth: true
                    text: {
                        if (root.pixelSize === undefined || root.pixelSize.width <= 0)
                            return qsTr("There is nothing on the board to export yet.")
                        return qsTr("Output: %1 × %2 px")
                                .arg(root.pixelSize.width).arg(root.pixelSize.height)
                    }
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeBody
                    color: root.tooLarge ? theme.danger : theme.text
                }
                Text {
                    visible: root.tooLarge
                    text: qsTr("Too large")
                    font.family: theme.fontFamily
                    font.pixelSize: theme.fontSizeSmall
                    font.weight: Font.Medium
                    color: theme.danger
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 6
        spacing: 8

        Item { Layout.fillWidth: true }

        AuraButton {
            text: qsTr("Cancel")
            onClicked: root.close()
        }
        AuraButton {
            text: qsTr("Export")
            filled: true
            enabled: root.ready
            onClicked: {
                settings.exportScale = root.exportScale
                settings.exportBackground = root.includeBackground
                settings.jpegQuality = root.quality
                appController.exportBoard(root.ensureExtension(pathField.text), root.format,
                                          root.exportScale, root.includeBackground, root.quality)
                root.close()
            }
        }
    }

    FileDialog {
        id: exportFileDialog

        title: qsTr("Export board")
        fileMode: FileDialog.SaveFile
        defaultSuffix: root.format === "jpeg" ? "jpg" : "png"
        nameFilters: root.format === "jpeg"
                     ? [qsTr("JPEG image (*.jpg *.jpeg)")]
                     : [qsTr("PNG image (*.png)")]
        currentFolder: settings.lastExportDir.length > 0
                       ? "file://" + encodeURI(settings.lastExportDir)
                       : "file://" + encodeURI(appController.suggestedExportPath(root.format).split("/")
                                     .slice(0, -1).join("/"))
        onAccepted: {
            pathField.text = root.urlToPath(selectedFile)
            root.pathEdited = true
        }
    }
}
