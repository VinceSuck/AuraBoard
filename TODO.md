# TODO (for future agents)

This file is the working task list for AuraBoard (Qt 6 + QML + C++20, Linux moodboard app). Use it as the source of truth for “what to do next”. Update checkboxes and add notes as work progresses.

## Project snapshot (read first)
- App: AuraBoard 0.1.0 (see `CMakeLists.txt`, `README.md`). Build system: CMake + presets (`linux-debug`, `linux-release`) in `CMakePresets.json`.
- Key dirs: `src/` (C++ backend), `qml/` (UI), `tests/` (`tst_auraboard`, `tst_ui`), `data/` (desktop/AppStream/mime), `packaging/arch/PKGBUILD`, `docs/project-format.md`, `assets/`, `legacy/` (not built; ignore unless asked).
- Run/build (typical):
  - `cmake --preset linux-debug && cmake --build --preset linux-debug`
  - Binary: `./build/linux-debug/auraboard` (or see preset output)
- Tests:
  - `ctest --preset linux-debug --output-on-failure` (or run binaries directly; UI/tests may need `QT_QPA_PLATFORM=offscreen` as set in CMake)
- Project file format details: `docs/project-format.md` (schema v1, `.auraboard` + `*.assets/`).

## Before publishing (required placeholders) — high priority
These are explicitly called out in `README.md` (“Before publishing”) and `packaging/arch/PKGBUILD`.

- [ ] Replace placeholders in `README.md`:
  - [ ] `<YOUR_REPOSITORY_URL>` (repo home)
  - [ ] Add real screenshots section/images once captured (see `screenshots/README.md`)
- [ ] Replace placeholders in `packaging/arch/PKGBUILD`:
  - [ ] Maintainer: `<YOUR_NAME> <you@example.com>`
  - [ ] `url='<YOUR_REPOSITORY_URL>'`
  - [ ] `source=... <YOUR_RELEASE_TARBALL_URL> ...`
  - [ ] Set real `sha256sums` for the release tarball (currently `SKIP`)
- [ ] Capture real screenshots (no fabricated images). Follow `screenshots/README.md` suggestions:
  - [ ] Light theme board with images + notes
  - [ ] Same board in dark theme
  - [ ] Export dialog at scale != 1x
  - [ ] Put files under `screenshots/` and link them from `README.md`

## Release / packaging follow-ups
- [ ] Decide release tag/versioning strategy for 0.1.0+ (update `CMakeLists.txt` project VERSION and any packaged metadata consistently).
- [ ] Verify `packaging/arch/PKGBUILD` `build()`/`check()`/`package()` match current tree layout (note `check()` currently runs from `"$pkgname-$pkgver"` and expects `./build/tst_auraboard`; validate against actual tarball layout).
- [ ] Confirm install rules still match shipped files: `data/*.desktop`, `data/*.metainfo.xml`, `data/*.mime.xml`, icon rename in `CMakeLists.txt` install block.
- [ ] Test install flow on a clean system (see README “Installation”).

## Build, tests, CI quality
- [ ] Ensure builds are clean with warnings as configured (`-Wall -Wextra -Wpedantic` on GCC/Clang targets) in Debug and Release.
- [x] Run full test suite locally and record results in PR/notes when changing core logic:
  - [x] `ctest --preset linux-debug --output-on-failure` (green: 22 core + 8 UI tests pass)
  - [x] `tst_ui` focus areas after QML changes: note edit, selection/delete/undo, resize+rotate
        geometry, dirty-new-board prompt, project round trip + export, theme switching (all passing)
- [ ] Consider adding CI (GitHub Actions or similar) to build + run tests (headless `QT_QPA_PLATFORM=offscreen`) on Linux; not present in repo today—add if desired.
- [ ] Verify Qt version assumptions (README says Qt 6.5+; `CMakeLists.txt` uses `find_package(Qt6 6.5 ...)` and `qt_standard_project_setup(REQUIRES 6.5)`). Keep docs/CMake aligned.

## Session notes (2026-12-06)
- Fixed broken `tst_ui` build: implemented the missing `UiTest::resizeAndRotateFromCanvas`
  slot body (live geometry set + undo commit + undo/redo assertions).
- Made `UiTest::dirtyPromptCancelsNewBoard` self-contained (it relied on leftover board
  state from prior slots) and `UiTest::projectRoundTripAndExport` start from a clean board.
- Full suite green on both Debug and Release presets (`ctest --preset linux-debug` plus
  `./build/linux-release/tst_auraboard` and `./build/linux-release/tst_ui` under
  `QT_QPA_PLATFORM=offscreen`).
- Created GitHub repository `VinceSuck/AuraBoard` (public) and pushed; remote `origin` set.

## Documentation hygiene
- [ ] Keep `README.md` feature list, shortcuts, and limitations accurate as features change.
- [ ] Keep `docs/project-format.md` in sync with `ProjectData`/serialization code (`src/project/*`) when schema changes (schemaVersion bumps, new keys).
- [ ] Review `THIRD_PARTY_NOTICES.md` and bundled font licenses if fonts/assets change.
- [ ] `legacy/material-clock/` is intentionally out of build; do not reintroduce into CMake unless explicitly planned.

## Codebase areas (quick map for agents)
- C++ core (`src/`): `application/`, `canvas/`, `export/`, `image/`, `project/`, `settings/`, `theme/`, `undo/`, `main.cpp`.
- QML UI (`qml/`): `Main.qml`, `components/*`, `dialogs/*` (registered/loaded via Qt resources in `CMakeLists.txt`).
- Tests (`tests/`): `tst_auraboard.cpp` (core/model/project/export/image/undo), `tst_ui.cpp` (QML smoke/interaction flows).

## Known limitations (from README) — track if work planned
- Notes are plain text only (no rich text/embedded links).
- Single window/single board at a time.
- SVG rasterized for display/export.
- No cloud sync/collaboration; local files only.
- Export flattens board (structure not preserved per-layer in export beyond rendered output).

## How to propose/land changes (conventions)
- Prefer small, focused commits/changes consistent with existing style (Qt idioms, C++20, QML structure already in repo).
- When touching save/load: validate against `docs/project-format.md` and consider backward/forward compatibility notes.
- When touching UI: sanity-check with `tst_ui` patterns and manual run; note any new shortcuts in README.
- If adding dependencies or CMake modules, update `README.md` (Requirements/Build) and install docs as needed.
