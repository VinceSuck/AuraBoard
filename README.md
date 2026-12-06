# AuraBoard

AuraBoard is a native moodboard and visual workspace for Linux. Collect reference
images and sticky notes on an infinite canvas, arrange them freely, and export
the finished board as a crisp PNG or JPEG.

Built with Qt 6, QML and C++20. The application is a real, working desktop app —
every control in the interface is wired to a feature.

> **Project status:** 0.1.0 (initial release). The repository URL, release
> tarball and screenshots are intentionally left as placeholders until the
> project is published. See [Before publishing](#before-publishing).

## Features

- **Infinite canvas** with cursor-anchored zoom (8 %–800 %), panning, fit-to-view
  and reset-view commands.
- **Direct manipulation** of images and notes: drag, resize with aspect
  preservation, rotate, marquee and multi-select, duplicate, delete, and layer
  ordering (forward, backward, front, back).
- **Alignment aids**: optional grid with snapping, plus smart alignment guides
  while dragging objects.
- **Image import** for PNG, JPEG, WebP and SVG through drag and drop or a native
  multi-file picker. Images are validated before import, laid out intelligently,
  deduplicated when saved, and rendered asynchronously.
- **Sticky notes** with editable plain text, background and text colours, font
  family/size, alignment, resize, rotation and layer control.
- **Projects** stored as versioned `.auraboard` JSON with a companion
  `<name>.assets/` folder and relative image references. Missing assets are
  reported without breaking the board, and every destructive action prompts to
  save.
- **Undo/redo** for adding, removing, moving, resizing, rotating, editing notes,
  changing properties and reordering layers.
- **Full-board export** to PNG or JPEG at 1×–4× scale, optional background,
  adjustable JPEG quality, and validation of empty/oversized boards.
- **Premium earthy design** with light, dark and system themes, custom-styled
  controls, subtle motion, and a persistent inspector.
- **Linux integration**: XDG paths, recolourable SVG app icon, `.desktop` entry,
  MIME type for `.auraboard` files, AppStream metadata, CMake install rules and
  an Arch/Artix `PKGBUILD`.

## Requirements

- Linux with a working Qt Quick backend (Wayland or X11)
- Qt **6.5 or newer** with the Core, Gui, Qml, Quick, Quick Controls 2, SVG,
  Concurrent and Test modules
- CMake **3.21+**, a C++20 compiler (GCC 11+/Clang 14+), and optionally Ninja
- On Arch/Artix: `qt6-base qt6-declarative qt6-svg qt6-imageformats cmake ninja`

## Build and run

The repository ships CMake presets for Debug and Release builds:

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
./build/linux-debug/auraboard
```

For a release build:

```bash
cmake --preset linux-release
cmake --build --preset linux-release
./build/linux-release/auraboard
```

A manual build works too:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/auraboard
```

Open a board directly from the command line:

```bash
./build/auraboard path/to/board.auraboard
```

## Tests

The Qt Test suite covers project serialization, image probing, canvas model
operations, undo/redo, and PNG/JPEG export.

```bash
ctest --preset linux-debug --output-on-failure
```

or run the test binary directly (a headless platform plugin is useful on CI):

```bash
QT_QPA_PLATFORM=offscreen ./build/linux-debug/tst_auraboard
```

## Installation

```bash
sudo cmake --install build/linux-debug --prefix /usr
```

The install target places the executable, desktop entry, AppStream metadata,
MIME definition and scalable icon in the standard XDG locations. On systems
that require it, refresh the caches:

```bash
sudo update-desktop-database /usr/share/applications
sudo update-mime-database /usr/share/mime
```

## Keyboard shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl+N` | New board |
| `Ctrl+O` | Open board |
| `Ctrl+S` | Save |
| `Ctrl+Shift+S` | Save as |
| `Ctrl+E` | Export |
| `Ctrl+I` | Import images |
| `Ctrl+Z` / `Ctrl+Shift+Z` / `Ctrl+Y` | Undo / redo |
| `Ctrl+A` | Select all |
| `Ctrl+D` | Duplicate selection |
| `Delete` | Delete selection |
| `N` | Add a note |
| `G` | Toggle grid |
| `F` | Fit board to view |
| `+` / `-` | Zoom in / out |
| `0` | Reset view |
| `Escape` | Finish note editing / clear selection |
| `F1` | Shortcut reference |
| `Ctrl+,` | Settings |
| `Ctrl+Q` | Quit |

Shortcuts that would conflict with text entry are disabled while a note or text
field is being edited.

### Canvas gestures

- Drag empty canvas to marquee-select; hold `Space` and drag to pan.
- Use the mouse wheel / touchpad to zoom around the pointer; hold `Shift` while
  scrolling horizontally.
- Double-click a note to edit it; click outside or press `Escape` to commit.
- Right-click an object for duplicate, delete and layer actions.

## Project format

An `.auraboard` file is human-readable JSON. Images are copied into a sibling
`<name>.assets/` directory, and the JSON stores only relative asset paths so a
board folder can be moved or archived as a unit. See
[`docs/project-format.md`](docs/project-format.md) for the schema and missing
asset behaviour.

## Repository layout

```
src/            C++ backend (canvas, project, image, undo, export, settings)
qml/            QML frontend (components, dialogs, Main.qml)
tests/          Qt Test suite
data/           desktop entry, AppStream and shared-mime-info XML
assets/         app icon and bundled fonts
packaging/arch/ Arch/Artix PKGBUILD
docs/           format and integration notes
legacy/         unrelated pre-existing scaffold, kept for reference only
```

`legacy/material-clock/` contains an unrelated Material Clock scaffold that was
present before AuraBoard was started. It is archived verbatim and is **not** part
of the build.

## Packaging (Arch/Artix)

The `PKGBUILD` in `packaging/arch/` builds from a release tarball. It contains
clearly marked placeholders for the tarball URL, checksum and maintainer:

```bash
cd packaging/arch
makepkg -si
```

## Before publishing

The following placeholders must be replaced when the project gets a public
home. Nothing in the code pretends these values already exist:

- `<YOUR_REPOSITORY_URL>` in this README and `packaging/arch/PKGBUILD`
- `<YOUR_RELEASE_TARBALL_URL>` and the `sha256sums` entry in the `PKGBUILD`
- `<YOUR_NAME> <you@example.com>` as the `PKGBUILD` maintainer
- Real screenshots in `screenshots/` (see the README there; the app has no
  fabricated marketing images)

## Limitations

- Notes are plain text; rich-text spans and embedded links are not supported.
- Everything happens in a single window / single board at a time.
- SVG images are rasterised for canvas display and export.
- There is no cloud sync or collaboration; boards are plain local files.
- Export flattens the board, so per-object transparency is preserved but layer
  structure is not.

## License

AuraBoard is free software: you can redistribute it and/or modify it under the
terms of the **GNU General Public License, version 3 or later**
(`GPL-3.0-or-later`). See [`LICENSE`](LICENSE).

Bundled third-party components (Roboto and Material Icons fonts) are covered by
the Apache License 2.0; see [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).
