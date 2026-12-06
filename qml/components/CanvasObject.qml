/*
 * AuraBoard — canvas delegate dispatcher.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Item {
    id: root

    required property string itemId
    required property string itemType
    required property real itemX
    required property real itemY
    required property real itemWidth
    required property real itemHeight
    required property real itemRotation
    required property real itemOpacity
    required property bool itemSelected
    required property bool aspectLocked
    required property bool editing

    required property string imageSource
    required property string imageName
    required property bool assetMissing
    required property real naturalWidth
    required property real naturalHeight

    required property string noteText
    required property string noteFontFamily
    required property int noteFontSize
    required property color noteTextColor
    required property color noteBackgroundColor
    required property string noteAlignment

    x: itemX
    y: itemY
    width: Math.max(1, itemWidth)
    height: Math.max(1, itemHeight)
    rotation: itemRotation
    opacity: itemOpacity
    transformOrigin: Item.Center
    antialiasing: true

    Loader {
        anchors.fill: parent
        active: true
        sourceComponent: root.itemType === "image" ? imageComponent : noteComponent
    }

    Component {
        id: imageComponent
        ImageObject {
            source: root.imageSource
            missing: root.assetMissing
            name: root.imageName
            selected: root.itemSelected
        }
    }

    Component {
        id: noteComponent
        NoteObject {
            text: root.noteText
            fontFamily: root.noteFontFamily
            fontSize: root.noteFontSize
            textColor: root.noteTextColor
            paperColor: root.noteBackgroundColor
            alignment: root.noteAlignment
            editing: root.editing
            selected: root.itemSelected
            itemId: root.itemId
        }
    }
}
