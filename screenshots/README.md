# Screenshots

This directory intentionally contains no fabricated marketing images. When the
project is published, capture real screenshots from a running build and add them
here.

Suggested captures:

1. A filled light-theme board with images and notes.
2. The same board in dark theme.
3. The export dialog with a scale other than 1×.

On Wayland, for example:

```bash
grim -g "$(slurp)" screenshots/board-light.png
```

On X11, ImageMagick's `import` works too:

```bash
import -window root screenshots/board-light.png
```

Then update the README with real image links; do not invent screenshots or
release screenshots for features that do not exist.
