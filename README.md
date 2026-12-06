# Umbriel Wallpicker

Port/rewrite of `plasma-wallpicker` for **Umbriel/Wayland**
(Quickshell/Wayland-friendly workflow), with a lightweight Qt6/QML overlay UI.

## What changed

- Wallpaper apply is backend-agnostic:
  1. optional `apply_command` in config (`{path}` / `{uri}` placeholders)
  2. `dms ipc call wallpaper set ...` (DMS/Umbriel setups)
  3. fallback to `awww`/`swww`/`swaybg`
- Config/cache paths moved to `~/.config/umbriel-wallpicker` and
  `~/.cache/umbriel-wallpicker`.

## Supported formats

- **Images:** png, jpg, jpeg, jfif, webp, gif, bmp, tga, tif, tiff, svg,
  avif, jxl, heic, heif
- **Videos:** mp4, mkv, webm, mov, avi, m4v, flv, ts, ogv, wmv

HEIC/HEIF decoding uses Qt's image plugins when available, then an optional
`libheif` linked at build time, then fallbacks to `ffmpeg`, `heif-convert` or
ImageMagick (`magick`/`convert`). Formats that wallpaper daemons usually cannot
load (HEIC/HEIF, AVIF, JPEG XL, TIFF, TGA, SVG, JFIF) are converted once to a
cached JPEG under `~/.cache/umbriel-wallpicker/converted/` before being passed
to the backend, so `apply_command` receives that decodable copy in `{path}` /
`{uri}`.

To enable native HEIC decoding at build time, install `libheif` development
headers before configuring; otherwise the runtime fallbacks are used.

## Build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$HOME/.local
cmake --build build
cmake --install build
```

## Run

```bash
umbriel-wallpicker
```

Bind in Umbriel config (example):

```toml
"Mod+W" = "spawn umbriel-wallpicker"
```

## Config

`~/.config/umbriel-wallpicker/config.json`

```json
{
    "wallpaper_dir": "/home/user/Pictures/Wallpapers",
    "notifications": false,
    "animated_preview": true,
    "transition_duration_ms": 900,
    "backdrop_opacity": 0.12,
    "apply_command": ""
}
```

`apply_command` example (custom): `awww img "{path}" --transition-type fade`
