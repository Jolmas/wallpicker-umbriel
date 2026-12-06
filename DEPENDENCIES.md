# Umbriel Wallpicker Dependencies

List of dependencies required to **build** and **run** `umbriel-wallpicker`,
extracted from `CMakeLists.txt`, `src/` and `README.md`.

- Requires **Linux with Wayland** (tested on Umbriel; uses `wlr-layer-shell`).
- Minimum versions: **CMake 3.24**, **Qt 6.5**, a compiler with **C++20** support.

---

## 1. Build requirements

### Required

| Dependency | Purpose | Debian/Ubuntu | Arch Linux |
|---|---|---|---|
| CMake ≥ 3.24 | Build system | `cmake` | `cmake` |
| Ninja | Generator used by `Makefile` / `install.sh` | `ninja-build` | `ninja` |
| C and C++ compiler (C++20) | C and C++ code | `build-essential` | `base-devel` |
| pkg-config | Detects glib/gdk-pixbuf/libheif | `pkg-config` | `pkgconf` |
| Qt6 Base (`Core`, `Gui`, `DBus`, `Concurrent`) | Application core | `qt6-base-dev` | `qt6-base` |
| Qt6 Declarative (`Qml`, `Quick`, `QuickControls2`) | QML UI | `qt6-declarative-dev` | `qt6-declarative` |
| Qt6 ShaderTools | Compiles `rounded_card.frag` during the build | `qt6-shadertools-dev` | `qt6-shadertools` |
| Qt6 Wayland | Wayland platform plugin | `qt6-wayland-dev` | `qt6-wayland` |
| LayerShellQt | `wlr-layer-shell` integration | `liblayershellqtinterface-dev` | `layer-shell-qt` |
| GLib / GIO | Used by `theme_engine.c` | `libglib2.0-dev` | `glib2` |
| gdk-pixbuf 2.0 | Image loading in `theme_engine.c` | `libgdk-pixbuf-2.0-dev` | `gdk-pixbuf2` |

> `LayerShellQt` and `libheif` are looked up **optionally** by CMake. If missing,
> the app still builds, but without Wayland layer/overlay integration (LayerShellQt)
> or native HEIC/HEIF decoding (libheif).

### Optional (recommended)

| Dependency | Purpose | Debian/Ubuntu | Arch Linux |
|---|---|---|---|
| libheif | Native HEIC/HEIF decoding | `libheif-dev` | `libheif` |

### Installing build dependencies

**Debian / Ubuntu:**

```bash
sudo apt install build-essential cmake ninja-build pkg-config \
    qt6-base-dev qt6-declarative-dev qt6-shadertools-dev qt6-wayland-dev \
    liblayershellqtinterface-dev libglib2.0-dev libgdk-pixbuf-2.0-dev \
    libheif-dev
```

**Arch Linux:**

```bash
sudo pacman -S --needed base-devel cmake ninja pkgconf \
    qt6-base qt6-declarative qt6-shadertools qt6-wayland \
    layer-shell-qt glib2 gdk-pixbuf2 libheif
```

### Build and install

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build            # defaults to /usr/local, or use ./install.sh
```

You can also use the `Makefile`: `make` (build) and `make install`.

---

## 2. Runtime requirements

### Required

| Dependency | Purpose | Debian/Ubuntu | Arch Linux |
|---|---|---|---|
| Qt6 libraries (`Core`, `Gui`, `Qml`, `Quick`, `QuickControls2`, `DBus`, `Concurrent`) | Application runtime | `qt6-base` + `qt6-declarative` | `qt6-base` + `qt6-declarative` |
| QML modules `QtQuick`, `QtQuick.Controls`, `QtQuick.Layouts`, `QtQuick.Shapes` | `src/qml/Main.qml` | `qml6-module-qtquick` `qml6-module-qtquick-controls` `qml6-module-qtquick-layouts` `qml6-module-qtquick-shapes` `qml6-module-qtquick-templates` `qml6-module-qtquick-window` | `qt6-declarative` |
| Qt Wayland plugin | Displays the window on Wayland | `qt6-wayland` | `qt6-wayland` |
| LayerShellQt (runtime) | Fullscreen overlay | `liblayershellqtinterface6` + `layer-shell-qt` | `layer-shell-qt` |
| GLib / GIO / gdk-pixbuf | `theme_engine` runtime | `libglib2.0-0` `libgdk-pixbuf-2.0-0` | `glib2` `gdk-pixbuf2` |
| A wallpaper backend (at least one) | Applies the wallpaper | see below | see below |

**Wallpaper backends** (the program uses the first one available):
`dms` (DankMaterialShell), `awww`, `swww`, `swaybg`.
For **animated videos**, `mpvpaper` is used.

| Backend | Debian/Ubuntu | Arch Linux |
|---|---|---|
| `dms` (DankMaterialShell) | not packaged (install separately) | AUR `dms-shell` |
| `awww` | not packaged (build from source) | `awww` |
| `swww` | not packaged (build from source) | AUR / build from source |
| `swaybg` | `swaybg` | `swaybg` |
| `mpvpaper` (video) | not packaged | AUR `mpvpaper` |

### Recommended / optional

| Tool | Purpose | Debian/Ubuntu | Arch Linux |
|---|---|---|---|
| `ffmpeg` | Video thumbnails and frames, previews, and conversion of formats not supported by the backend | `ffmpeg` | `ffmpeg` |
| `libnotify` (`notify-send`) | Notifications when the wallpaper changes | `libnotify-bin` | `libnotify` |
| `zenity` or `kdialog` | Wallpaper folder picker | `zenity` / `kdialog` | `zenity` / `kdialog` |
| `libheif` (runtime) | Native HEIC/HEIF decoding | `libheif1` | `libheif` |
| `libheif-examples` (`heif-convert`) | HEIC/HEIF conversion fallback | `libheif-examples` | `libheif` |
| ImageMagick (`magick`/`convert`) | Image conversion fallback | `imagemagick` | `imagemagick` |
| Qt image plugins | TGA/TIFF/WEBP/etc. support | `qt6-image-formats-plugins` | `qt6-imageformats` |
| Qt6 Svg | SVG image previews | `libqt6svg6` | `qt6-svg` |

### Installing runtime dependencies

**Debian / Ubuntu:**

```bash
sudo apt install qt6-base-dev qt6-declarative-dev qt6-wayland \
    liblayershellqtinterface6 layer-shell-qt libglib2.0-0 libgdk-pixbuf-2.0-0 \
    qt6-image-formats-plugins libqt6svg6 ffmpeg libnotify-bin zenity \
    libheif1 libheif-examples
# Optional, if available in your distro's repositories:
sudo apt install swaybg
```

**Arch Linux:**

```bash
sudo pacman -S --needed qt6-base qt6-declarative qt6-wayland layer-shell-qt \
    glib2 gdk-pixbuf2 qt6-imageformats qt6-svg ffmpeg libnotify zenity \
    libheif swaybg
# Backends depending on your setup (dms/awww/mpvpaper may come from the AUR):
#   yay -S awww mpvpaper dms-shell
```

---

## 3. Quick verification

```bash
# Check library linking
ldd build/umbriel-wallpicker | grep -E 'Qt6|glib|gdk|LayerShell|heif'

# Run (from a Wayland session)
./build/umbriel-wallpicker
```

If QML modules are missing, Qt prints an error indicating the import it cannot find;
install the corresponding `qml6-module-...` package (Debian) or `qt6-declarative` (Arch).
