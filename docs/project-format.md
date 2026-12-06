# AuraBoard project format

An AuraBoard project is a folder-friendly pair:

```
my-board.auraboard          # JSON document
my-board.assets/            # images referenced by the board
    img-<id>-<name>.png
    ...
```

The JSON stores relative paths into the assets folder, so the two entries can
be moved or archived together. The file is written atomically (temporary file +
rename) and never leaves a partially written board behind.

## Top level

| Key | Type | Notes |
| --- | --- | --- |
| `format` | string | Always `"auraboard"`. |
| `schemaVersion` | int | Currently `1`. Readers reject newer versions with a clear error. |
| `generator` | string | Version string of the writing application. |
| `savedAt` | string | ISO-8601 UTC timestamp. |
| `assetsDirectory` | string | Name of the companion folder, e.g. `my-board.assets`. |
| `board` | object | Board metadata. |
| `items` | array | Canvas objects in bottom-to-top order. |

## `board`

| Key | Type | Notes |
| --- | --- | --- |
| `name` | string | Display name, shown in the window title. |
| `background` | string | `#RRGGBB` canvas colour. Empty means the theme default. |
| `grid.visible` | bool | Whether the grid is drawn. |
| `grid.snap` | bool | Whether dragging snaps to the grid. |
| `grid.size` | int | Grid spacing in world units. |

## `items`

Every item has a stable `id`, a `type` (`"image"` or `"note"`), and shared
geometry:

| Key | Type | Notes |
| --- | --- | --- |
| `id` | string | Stable unique identifier. |
| `type` | string | `"image"` or `"note"`. |
| `x`, `y` | number | Top-left position in world units (before rotation). |
| `width`, `height` | number | Size in world units. |
| `rotation` | number | Degrees clockwise around the centre. |
| `opacity` | number | `0.0`–`1.0`. |
| `aspectLocked` | bool | Whether resizing preserves the aspect ratio. |
| `z` | int | Stacking order hint (the array order is authoritative). |

### Image items

| Key | Type | Notes |
| --- | --- | --- |
| `image.asset` | string | Relative path such as `my-board.assets/img-….png`. |
| `image.originalName` | string | Original file name for display. |
| `image.naturalWidth`, `image.naturalHeight` | int | Source pixel dimensions. |
| `image.missing` | bool | Set by the loader when the asset cannot be found. |

### Note items

| Key | Type | Notes |
| --- | --- | --- |
| `note.text` | string | Plain text, newlines preserved. |
| `note.fontFamily` | string | Font family name. |
| `note.fontSize` | int | Point size in world units. |
| `note.textColor` | string | `#RRGGBB` or `#AARRGGBB`. |
| `note.backgroundColor` | string | `#RRGGBB` or `#AARRGGBB`. |
| `note.alignment` | string | `"left"`, `"center"` or `"right"`. |

## Loading behaviour

- The whole document is parsed and validated into temporary model data before
  the current board is replaced. A malformed file never corrupts the open board.
- A missing or unreadable image asset marks only that item (`missing: true`) and
  shows a placeholder; the rest of the board still loads and a toast reports how
  many assets were missing.
- Unknown keys are ignored for forward compatibility.
- Saving copies newly imported images into the assets folder, reuses identical
  source images, and rewrites absolute references to relative ones.
