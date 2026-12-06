# Umbriel Wallpicker

A lightweight wallpaper picker overlay for **Umbriel/Wayland** (Quickshell/Wayland-friendly workflow), built with Qt 6 and QML.

It scans a wallpaper directory, shows a visual carousel picker, and applies the selected wallpaper through your preferred backend. It is a port/rewrite of `plasma-wallpicker` adapted for a Wayland-first setup.

## Features

- **Visual wallpaper picker overlay** with a keyboard- and mouse-driven carousel UI.
- **Image and video wallpaper support** (`png`, `jpg`, `jpeg`, `webp`, `mp4`, `mkv`, `webm`, `mov`).
- **Automatic library indexing** from a configured wallpaper folder.
- **Category filtering** based on subfolders (when present).
- **Color filtering** using automatically detected dominant colors.
- **Search** by wallpaper name/title.
- **Thumbnail and preview generation** with local cache for faster reloads.
- **Animated preview support** (can be disabled in settings).
- **Random wallpaper selection**.
- **Quick folder switching** from inside the picker.
- **Persistent settings** stored in a JSON config file.
- **Theme/color sync options** (powered by the bundled theme engine) for supported targets such as Quickshell, Waybar, Kitty, Foot, Ghostty, Alacritty, Starship, Hyprland, Niri, GTK, Hyprlock, Dunst, Rofi, btop, cava, yazi, Pywalfox, Neovim, Vesktop, AGS, Eww, Polybar, SwayNC, Wezterm, Discord clients, and an optional hook.
- **Backend-agnostic wallpaper apply**:
  1. Custom `apply_command` from config (`{path}` / `{uri}` placeholders)
  2. `dms ipc call wallpaper set ...` (DMS/Umbriel setups)
  3. Fallback to `awww`, `swww`, or `swaybg`
- **Wayland layer-shell integration** when `LayerShellQt` is available.

## Requirements

### Build dependencies

- CMake >= 3.24
- A C/C++ compiler with C++20 support
- Ninja (recommended, used by default in the provided scripts/Makefile)
- pkg-config
- Qt 6.5+ modules:
  - Core
  - Gui
  - Qml
  - Quick
  - QuickControls2
  - DBus
  - Concurrent
  - ShaderTools
- `gdk-pixbuf-2.0`, `gio-2.0`, `glib-2.0`
- Optional: `LayerShellQt` (improves Wayland overlay/layer-shell behavior)

### Runtime notes

For wallpaper application, you need at least one of:

- a working custom `apply_command`, or
- `dms` (for Umbriel/DMS setups), or
- `awww` / `swww` / `swaybg`

For thumbnails/previews of some formats (especially video), external tools used by the app may be required (for example `ffmpeg`/`ffmpegthumbnailer` depending on your system/setup).

## Installation

### Option 1: Quick install script (user-local)

Installs to `~/.local` by default:

```bash
./install.sh
```

Or install to a custom prefix:

```bash
./install.sh /custom/prefix
```

### Option 2: Makefile

Build and install to `~/.local`:

```bash
make install
```

Useful overrides:

```bash
make PREFIX=/usr BUILD_TYPE=Release install
make BUILD_DIR=build-debug BUILD_TYPE=Debug build
make DESTDIR=/tmp/pkg PREFIX=/usr install
```

Available targets:

- `make build` (default) - configure and build
- `make install` - build and install
- `make clean` - remove compiled artifacts
- `make distclean` - remove the build directory
- `make run` - build and run locally

### Option 3: Manual CMake build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build
cmake --install build
```

The installed binary is:

```bash
~/.local/bin/umbriel-wallpicker
```

A desktop entry is also installed:

```bash
~/.local/share/applications/umbriel-wallpicker.desktop
```

## Usage

Run:

```bash
umbriel-wallpicker
```

Example Umbriel keybind:

```toml
"Mod+W" = "spawn umbriel-wallpicker"
```

### Keyboard shortcuts

- `Left` / `Right`: navigate wallpapers
- `Enter`: apply selected wallpaper
- `R`: select a random wallpaper
- `/`: focus search
- `Esc`: close settings panel (if open) or close the picker

## Configuration

Config file:

```text
~/.config/umbriel-wallpicker/config.json
```

Example:

```json
{
  "wallpaper_dir": "/home/user/Pictures/Wallpapers",
  "notifications": false,
  "animated_preview": true,
  "transition_duration_ms": 900,
  "backdrop_opacity": 0.12,
  "apply_command": "",
  "sync_colors": true
}
```

### Config options

- `wallpaper_dir`: Root folder containing wallpapers (subfolders become categories).
- `notifications`: Enable/disable notifications (if supported by your setup).
- `animated_preview`: Enable animated previews for supported media.
- `transition_duration_ms`: Transition duration used by supported backends.
- `backdrop_opacity`: Overlay backdrop opacity (`0.0` to `0.75`).
- `apply_command`: Custom command used to apply wallpapers. Supports placeholders:
  - `{path}`: absolute file path
  - `{uri}`: file URI
- `sync_colors`: Enable/disable theme color synchronization.

### Custom apply command examples

```json
{
  "apply_command": "awww img \"{path}\" --transition-type fade"
}
```

```json
{
  "apply_command": "swww img \"{path}\""
}
```

## Cache and data locations

- Config: `~/.config/umbriel-wallpicker/`
- Cache: `~/.cache/umbriel-wallpicker/`
  - thumbnails: `~/.cache/umbriel-wallpicker/thumbs/`
  - previews: `~/.cache/umbriel-wallpicker/previews/`
  - index: `~/.cache/umbriel-wallpicker/index.json`

## Credits / License

MIT License. See [LICENSE](LICENSE).

Based on:

- [RehamPrism](https://github.com/PzN2s/RehamPrism) © 2026 Reham (`src/theme_engine.c`)
- [plasma-wallpicker](https://github.com/BlueCatsz/plasma-wallpicker) © 2026 BlueDragonReal (picker/UI/backend)
