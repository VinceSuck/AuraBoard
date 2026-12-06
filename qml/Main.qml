/*
 * AuraBoard — main window, layout and command wiring.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Window

import "components"
import "dialogs"

Window {
    id: window

    width: settings.windowWidth
    height: settings.windowHeight
    minimumWidth: 880
    minimumHeight: 560
    visible: true
    title: appController.windowTitle
    color: theme.surface

    property string pendingAction: ""
    property string pendingOpenPath: ""
    property bool allowClose: false

    readonly property bool typing: canvasModel.editingId.length > 0
                                   || (activeFocusItem !== null
                                       && activeFocusItem.visible !== false
                                       && activeFocusItem.cursorPosition !== undefined)
    readonly property bool anyDialogOpen: saveChangesDialog.opened || settingsDialog.opened
                                          || exportDialog.opened || aboutDialog.opened
                                          || shortcutsDialog.opened || errorDialog.opened

    function urlToPath(url) {
        const text = url.toString()
        if (text.indexOf("file://") === 0)
            return decodeURIComponent(text.substring(7))
        return decodeURIComponent(text)
    }

    function directoryOf(path) {
        const slash = path.lastIndexOf("/")
        return slash > 0 ? path.substring(0, slash) : ""
    }

    function suggestedBoardFileName() {
        let name = appController.boardName.trim()
        if (name.length === 0 || name === qsTr("Untitled Board"))
            name = qsTr("board")
        name = name.replace(/[\/\\:*?"<>|]/g, "-")
        return name + ".auraboard"
    }

    function settleEdits() {
        canvasView.forceActiveFocus()
        canvasView.finishNoteEditing()
    }

    // ---- project commands ----------------------------------------------------
    function doNew() {
        appController.newBoard()
        canvasView.resetView()
        canvasView.forceActiveFocus()
        Qt.callLater(canvasView.resetView)
    }

    function openPath(path) {
        if (path.length === 0)
            return
        if (appController.openFile(path))
            Qt.callLater(canvasView.fitView)
    }

    function requestNew() {
        settleEdits()
        if (appController.dirty) {
            pendingAction = "new"
            saveChangesDialog.open()
        } else {
            doNew()
        }
    }

    function requestOpen() {
        settleEdits()
        if (appController.dirty) {
            pendingAction = "open"
            saveChangesDialog.open()
        } else {
            openProjectDialog.open()
        }
    }

    function requestOpenRecent(path) {
        settleEdits()
        if (appController.dirty) {
            pendingAction = "openRecent"
            pendingOpenPath = path
            saveChangesDialog.open()
        } else {
            openPath(path)
        }
    }

    function requestSave() {
        settleEdits()
        if (appController.hasFilePath) {
            appController.save()
        } else {
            requestSaveAs()
        }
    }

    function requestSaveAs() {
        settleEdits()
        const dir = settings.lastProjectDir.length > 0
                    ? settings.lastProjectDir
                    : directoryOf(appController.currentFilePath)
        if (dir.length > 0) {
            saveProjectDialog.currentFolder = "file://" + encodeURI(dir)
            saveProjectDialog.selectedFile = "file://" + encodeURI(dir + "/"
                                                                     + suggestedBoardFileName())
        }
        saveProjectDialog.open()
    }

    function requestQuit() {
        settleEdits()
        if (appController.dirty) {
            pendingAction = "quit"
            saveChangesDialog.open()
        } else {
            performQuit()
        }
    }

    function performQuit() {
        settings.saveWindowGeometry(width, height)
        allowClose = true
        close()
    }

    function saveBeforePending() {
        if (appController.hasFilePath) {
            if (appController.save())
                completePending()
        } else {
            requestSaveAs()
        }
    }

    function completePending() {
        const action = pendingAction
        const path = pendingOpenPath
        pendingAction = ""
        pendingOpenPath = ""
        if (action === "new")
            doNew()
        else if (action === "open")
            openProjectDialog.open()
        else if (action === "openRecent")
            openPath(path)
        else if (action === "quit")
            performQuit()
    }

    function cancelPending() {
        pendingAction = ""
        pendingOpenPath = ""
    }

    function showCanvasMenu(x, y) {
        const point = canvasView.mapToItem(window.contentItem, x, y)
        contextMenu.popup(point.x, point.y)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        AppToolbar {
            id: toolbar
            Layout.fillWidth: true
            canvas: canvasView

            onNewRequested: window.requestNew()
            onOpenRequested: window.requestOpen()
            onOpenRecentRequested: (path) => window.requestOpenRecent(path)
            onSaveRequested: window.requestSave()
            onSaveAsRequested: window.requestSaveAs()
            onImportRequested: importDialog.open()
            onExportRequested: exportDialog.begin()
            onSettingsRequested: settingsDialog.open()
            onShortcutsRequested: shortcutsDialog.open()
            onAboutRequested: aboutDialog.open()
            onQuitRequested: window.requestQuit()
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                CanvasView {
                    id: canvasView
                    objectName: "canvasView"
                    anchors.fill: parent
                    onContextMenuRequested: (x, y, id) => window.showCanvasMenu(x, y)
                }

                EmptyState {
                    anchors.fill: parent
                    visible: canvasModel.count === 0
                    onAddNoteRequested: canvasView.addNote()
                    onImportRequested: importDialog.open()
                }

                Toast {
                    id: toast
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 42
                    z: 300
                }
            }

            PropertiesPanel {
                id: inspector
                Layout.fillHeight: true
                Layout.preferredWidth: 308
                visible: settings.showInspector
                canvas: canvasView

                onImportRequested: importDialog.open()
                onAddNoteRequested: canvasView.addNote()
            }
        }

        StatusBar {
            Layout.fillWidth: true
            canvas: canvasView
        }
    }

    ContextMenu {
        id: contextMenu
        noteTarget: canvasModel.hasSelection && canvasModel.selectedItemData.type === "note"
        onClosed: canvasView.forceActiveFocus()
    }

    // ---- file dialogs --------------------------------------------------------
    FileDialog {
        id: openProjectDialog

        title: qsTr("Open board")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("AuraBoard boards (*.auraboard)"), qsTr("All files (*)")]
        acceptLabel: qsTr("Open")
        currentFolder: settings.lastProjectDir.length > 0
                       ? "file://" + encodeURI(settings.lastProjectDir)
                       : ""
        onAccepted: window.openPath(window.urlToPath(selectedFile))
    }

    FileDialog {
        id: saveProjectDialog

        title: qsTr("Save board as")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "auraboard"
        nameFilters: [qsTr("AuraBoard boards (*.auraboard)")]
        acceptLabel: qsTr("Save")
        onAccepted: {
            const path = window.urlToPath(selectedFile)
            if (appController.saveAs(path)) {
                if (window.pendingAction.length > 0)
                    window.completePending()
            }
        }
        onRejected: if (window.pendingAction.length > 0) window.cancelPending()
    }

    FileDialog {
        id: importDialog

        title: qsTr("Import images")
        fileMode: FileDialog.OpenFiles
        nameFilters: appController.imageNameFilters
        acceptLabel: qsTr("Import")
        currentFolder: settings.lastImageDir.length > 0
                       ? "file://" + encodeURI(settings.lastImageDir)
                       : ""
        onAccepted: canvasView.importAtCentre(selectedFiles)
    }

    // ---- application dialogs -------------------------------------------------
    SaveChangesDialog {
        id: saveChangesDialog
        objectName: "saveChangesDialog"

        onSaveRequested: window.saveBeforePending()
        onDiscardRequested: window.completePending()
        onCancelRequested: window.cancelPending()
    }

    ExportDialog {
        id: exportDialog
    }

    SettingsDialog {
        id: settingsDialog
    }

    ShortcutsDialog {
        id: shortcutsDialog
    }

    AboutDialog {
        id: aboutDialog
    }

    ErrorDialog {
        id: errorDialog
    }

    // ---- controller signals --------------------------------------------------
    Connections {
        target: appController

        function onToast(message, error) {
            toast.show(message, error)
        }
        function onErrorOccurred(title, message) {
            errorDialog.show(title, message)
            canvasView.forceActiveFocus()
        }
        function onExportFailed(message) {
            errorDialog.show(qsTr("Export failed"), message)
        }
    }

    onClosing: (close) => {
        settings.saveWindowGeometry(width, height)
        if (allowClose)
            return
        settleEdits()
        if (appController.dirty) {
            close.accepted = false
            pendingAction = "quit"
            saveChangesDialog.open()
        }
    }

    Component.onCompleted: {
        Qt.callLater(function() {
            appController.openInitialProject()
            Qt.callLater(function() {
                if (canvasModel.count > 0)
                    canvasView.fitView()
                else
                    canvasView.resetView()
                canvasView.forceActiveFocus()
            })
        })
    }

    // ---- keyboard commands ---------------------------------------------------
    Shortcut {
        sequence: "Ctrl+N"
        enabled: !window.anyDialogOpen
        onActivated: window.requestNew()
    }
    Shortcut {
        sequence: "Ctrl+O"
        enabled: !window.anyDialogOpen
        onActivated: window.requestOpen()
    }
    Shortcut {
        sequence: "Ctrl+S"
        enabled: !window.anyDialogOpen
        onActivated: window.requestSave()
    }
    Shortcut {
        sequence: "Ctrl+Shift+S"
        enabled: !window.anyDialogOpen
        onActivated: window.requestSaveAs()
    }
    Shortcut {
        sequence: "Ctrl+Q"
        enabled: !window.anyDialogOpen
        onActivated: window.requestQuit()
    }
    Shortcut {
        sequence: "Ctrl+E"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: exportDialog.begin()
    }
    Shortcut {
        sequence: "Ctrl+I"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: importDialog.open()
    }
    Shortcut {
        sequence: "Ctrl+Z"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: undoManager.undo()
    }
    Shortcut {
        sequence: "Ctrl+Shift+Z"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: undoManager.redo()
    }
    Shortcut {
        sequence: "Ctrl+Y"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: undoManager.redo()
    }
    Shortcut {
        sequence: "Ctrl+A"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: canvasModel.selectAll()
    }
    Shortcut {
        sequence: "Ctrl+D"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: canvasView.duplicateSelection()
    }
    Shortcut {
        sequence: "Delete"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: canvasView.deleteSelection()
    }
    Shortcut {
        sequence: "Escape"
        enabled: !window.anyDialogOpen
        onActivated: {
            if (canvasModel.editingId.length > 0)
                canvasView.finishNoteEditing()
            else
                canvasModel.clearSelection()
        }
    }
    Shortcut {
        sequence: "N"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: canvasView.addNote()
    }
    Shortcut {
        sequence: "G"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: settings.gridVisible = !settings.gridVisible
    }
    Shortcut {
        sequence: "F"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: canvasView.fitView()
    }
    Shortcut {
        sequence: "+"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: canvasView.zoomIn()
    }
    Shortcut {
        sequence: "="
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: canvasView.zoomIn()
    }
    Shortcut {
        sequence: "-"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: canvasView.zoomOut()
    }
    Shortcut {
        sequence: "0"
        enabled: !window.typing && !window.anyDialogOpen
        onActivated: canvasView.resetView()
    }
    Shortcut {
        sequence: "F1"
        enabled: !window.anyDialogOpen
        onActivated: shortcutsDialog.open()
    }
    Shortcut {
        sequence: "Ctrl+,"
        enabled: !window.anyDialogOpen
        onActivated: settingsDialog.open()
    }
}
