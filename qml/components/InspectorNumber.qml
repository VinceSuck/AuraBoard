/*
 * AuraBoard — numeric inspector field with explicit commit.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Column {
    id: root

    property string label: ""
    property real value: 0
    property real from: -100000
    property real to: 100000
    property int decimals: 1
    property string suffix: ""

    signal committed(real value)

    width: parent ? parent.width : 120
    spacing: 4

    function format(v) {
        if (root.suffix.length > 0)
            return Number(v).toFixed(root.decimals) + root.suffix
        return Number(v).toFixed(root.decimals)
    }

    Text {
        text: root.label
        font.family: theme.fontFamily
        font.pixelSize: theme.fontSizeSmall
        color: theme.textMuted
    }

    AuraTextField {
        id: field
        width: parent.width
        height: 32
        horizontalAlignment: TextInput.AlignLeft
        text: root.format(root.value)
        font.pixelSize: theme.fontSizeBody

        function commit() {
            let raw = text.replace(",", ".").replace(root.suffix, "").trim()
            const parsed = Number(raw)
            if (raw.length === 0 || !isFinite(parsed)) {
                text = root.format(root.value)
                return
            }
            const bounded = Math.max(root.from, Math.min(root.to, parsed))
            text = root.format(bounded)
            root.committed(bounded)
        }

        onEditingFinished: commit()
        onActiveFocusChanged: if (!activeFocus) text = root.format(root.value)
    }

    Connections {
        target: root
        function onValueChanged() {
            if (!field.activeFocus)
                field.text = root.format(root.value)
        }
    }
}
