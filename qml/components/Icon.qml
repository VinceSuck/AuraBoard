/*
 * AuraBoard — vector icon from the bundled Material Icons Round font.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick

Text {
    id: root

    property string name: ""
    property string glyph: ""
    property int size: 20

    readonly property var glyphs: ({
        "menu": "\ue5d2",
        "close": "\ue5cd",
        "add": "\ue145",
        "image": "\ue3f4",
        "note_add": "\ue89c",
        "grid_on": "\ue3ec",
        "grid_off": "\ue3eb",
        "undo": "\ue166",
        "redo": "\ue15a",
        "zoom_in": "\ue8ff",
        "zoom_out": "\ue900",
        "fit_screen": "\uea10",
        "save": "\ue161",
        "folder_open": "\ue2c8",
        "file_download": "\ue2c4",
        "settings": "\ue8b8",
        "info": "\ue88e",
        "dark_mode": "\ue51c",
        "light_mode": "\ue518",
        "brightness_auto": "\ue1ab",
        "delete": "\ue872",
        "content_copy": "\uf08a",
        "layers": "\ue53b",
        "flip_to_front": "\ue883",
        "flip_to_back": "\ue882",
        "align_horizontal_left": "\ue00d",
        "align_horizontal_center": "\ue00f",
        "align_horizontal_right": "\ue010",
        "align_vertical_top": "\ue00c",
        "align_vertical_center": "\ue011",
        "align_vertical_bottom": "\ue015",
        "format_align_left": "\ue236",
        "format_align_center": "\ue234",
        "format_align_right": "\ue237",
        "broken_image": "\ue3ad",
        "check": "\ue5ca",
        "expand_more": "\ue5cf",
        "palette": "\ue40a",
        "drag_indicator": "\ue945",
        "lock": "\ue897",
        "lock_open": "\ue898",
        "rotate_right": "\ue41a",
        "open_in_full": "\uf1ce",
        "center_focus_strong": "\ue3b4",
        "crop_free": "\ue3c2",
        "more_vert": "\ue5d4",
        "edit": "\ue3c9",
        "file_upload": "\ue2c6",
        "photo_library": "\ue413",
        "photo_size_select_large": "\ue433",
        "warning": "\ue002",
        "keyboard": "\ue312",
        "remove": "\ue15b",
        "add_circle": "\ue147",
        "visibility": "\ue8f4",
        "visibility_off": "\ue8f5",
        "brush": "\ue3ae",
        "texture": "\ue421",
        "format_color_text": "\ue23c",
        "text_fields": "\ue262",
        "aspect_ratio": "\ue85b",
        "opacity": "\ue91c",
        "open_with": "\ue89f",
        "line_weight": "\ue91a",
        "vertical_align_top": "\ue25a",
        "vertical_align_bottom": "\ue258",
        "sticky_note_2": "\uf1fc",
        "dashboard_customize": "\ue99b",
        "download": "\uf090",
        "upload": "\uf09b"
    })

    text: glyph.length > 0 ? glyph : (glyphs[name] !== undefined ? glyphs[name] : "?")
    font.family: theme.iconFontFamily
    font.pixelSize: size
    font.weight: Font.Normal
    color: theme.text
    horizontalAlignment: Text.AlignHCenter
    verticalAlignment: Text.AlignVCenter
    textFormat: Text.PlainText
    renderType: Text.QtRendering
    Accessible.role: Accessible.Graphic
}
