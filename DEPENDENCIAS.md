# Dependencias de Umbriel Wallpicker

Lista de dependencias necesarias para **compilar** y **ejecutar** `umbriel-wallpicker`,
extraída de `CMakeLists.txt`, `src/` y `README.md`.

- Requiere **Linux con Wayland** (probado en Umbriel; usa `wlr-layer-shell`).
- Versiones mínimas: **CMake 3.24**, **Qt 6.5**, compilador con **C++20**.

---

## 1. Requisitos para compilar

### Obligatorios

| Dependencia | Uso | Debian/Ubuntu | Arch Linux |
|---|---|---|---|
| CMake ≥ 3.24 | Sistema de build | `cmake` | `cmake` |
| Ninja | Generador usado por `Makefile` / `install.sh` | `ninja-build` | `ninja` |
| Compilador C y C++ (C++20) | Código C y C++ | `build-essential` | `base-devel` |
| pkg-config | Detecta glib/gdk-pixbuf/libheif | `pkg-config` | `pkgconf` |
| Qt6 Base (`Core`, `Gui`, `DBus`, `Concurrent`) | Núcleo de la app | `qt6-base-dev` | `qt6-base` |
| Qt6 Declarative (`Qml`, `Quick`, `QuickControls2`) | UI QML | `qt6-declarative-dev` | `qt6-declarative` |
| Qt6 ShaderTools | Compila `rounded_card.frag` en build | `qt6-shadertools-dev` | `qt6-shadertools` |
| Qt6 Wayland | Plugin de plataforma Wayland | `qt6-wayland-dev` | `qt6-wayland` |
| LayerShellQt | Integración `wlr-layer-shell` | `liblayershellqtinterface-dev` | `layer-shell-qt` |
| GLib / GIO | Usado por `theme_engine.c` | `libglib2.0-dev` | `glib2` |
| gdk-pixbuf 2.0 | Carga de imágenes en `theme_engine.c` | `libgdk-pixbuf-2.0-dev` | `gdk-pixbuf2` |

> `LayerShellQt` y `libheif` se buscan de forma **opcional** en CMake. Si faltan, la
> app compila, pero sin integración de capa/overlay Wayland (LayerShellQt) o sin
> decodificación nativa HEIC/HEIF (libheif).

### Opcional (recomendado)

| Dependencia | Uso | Debian/Ubuntu | Arch Linux |
|---|---|---|---|
| libheif | Decodificación nativa HEIC/HEIF | `libheif-dev` | `libheif` |

### Instalación de dependencias de compilación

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

### Compilar e instalar

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build            # por defecto en /usr/local o usa ./install.sh
```

También puedes usar el `Makefile`: `make` (compilar) y `make install`.

---

## 2. Requisitos para ejecutar

### Obligatorios

| Dependencia | Uso | Debian/Ubuntu | Arch Linux |
|---|---|---|---|
| Bibliotecas Qt6 (`Core`, `Gui`, `Qml`, `Quick`, `QuickControls2`, `DBus`, `Concurrent`) | Runtime de la app | `qt6-base` + `qt6-declarative` | `qt6-base` + `qt6-declarative` |
| Módulos QML `QtQuick`, `QtQuick.Controls`, `QtQuick.Layouts`, `QtQuick.Shapes` | `src/qml/Main.qml` | `qml6-module-qtquick` `qml6-module-qtquick-controls` `qml6-module-qtquick-layouts` `qml6-module-qtquick-shapes` `qml6-module-qtquick-templates` `qml6-module-qtquick-window` | `qt6-declarative` |
| Plugin Qt Wayland | Mostrar la ventana en Wayland | `qt6-wayland` | `qt6-wayland` |
| LayerShellQt (runtime) | Overlay a pantalla completa | `liblayershellqtinterface6` + `layer-shell-qt` | `layer-shell-qt` |
| GLib / GIO / gdk-pixbuf | Runtime de `theme_engine` | `libglib2.0-0` `libgdk-pixbuf-2.0-0` | `glib2` `gdk-pixbuf2` |
| Un backend de fondos de pantalla (al menos uno) | Aplicar el wallpaper | ver abajo | ver abajo |

**Backends de wallpaper** (el programa usa el primero disponible):
`dms` (DankMaterialShell), `awww`, `swww`, `swaybg`.
Para **vídeos animados** se usa `mpvpaper`.

| Backend | Debian/Ubuntu | Arch Linux |
|---|---|---|
| `dms` (DankMaterialShell) | no empaquetado (instalar aparte) | AUR `dms-shell` |
| `awww` | no empaquetado (compilar desde fuente) | `awww` |
| `swww` | no empaquetado (compilar desde fuente) | AUR / compilar desde fuente |
| `swaybg` | `swaybg` | `swaybg` |
| `mpvpaper` (vídeo) | no empaquetado | AUR `mpvpaper` |

### Recomendados / opcionales

| Herramienta | Para qué | Debian/Ubuntu | Arch Linux |
|---|---|---|---|
| `ffmpeg` | Miniaturas y frames de vídeo, previews y conversión de formatos no soportados por el backend | `ffmpeg` | `ffmpeg` |
| `libnotify` (`notify-send`) | Notificaciones al cambiar el fondo | `libnotify-bin` | `libnotify` |
| `zenity` o `kdialog` | Selector de carpeta de wallpapers | `zenity` / `kdialog` | `zenity` / `kdialog` |
| `libheif` (runtime) | Decodificación HEIC/HEIF nativa | `libheif1` | `libheif` |
| `libheif-examples` (`heif-convert`) | Fallback de conversión HEIC/HEIF | `libheif-examples` | `libheif` |
| ImageMagick (`magick`/`convert`) | Fallback de conversión de imágenes | `imagemagick` | `imagemagick` |
| Plugins de imagen Qt | Soporte TGA/TIFF/WEBP/etc. | `qt6-image-formats-plugins` | `qt6-imageformats` |
| Qt6 Svg | Previews de imágenes SVG | `libqt6svg6` | `qt6-svg` |

### Instalación de dependencias de ejecución

**Debian / Ubuntu:**

```bash
sudo apt install qt6-base-dev qt6-declarative-dev qt6-wayland \
    liblayershellqtinterface6 layer-shell-qt libglib2.0-0 libgdk-pixbuf-2.0-0 \
    qt6-image-formats-plugins libqt6svg6 ffmpeg libnotify-bin zenity \
    libheif1 libheif-examples
# Opcional, si están en los repos de tu distro:
sudo apt install swaybg
```

**Arch Linux:**

```bash
sudo pacman -S --needed qt6-base qt6-declarative qt6-wayland layer-shell-qt \
    glib2 gdk-pixbuf2 qt6-imageformats qt6-svg ffmpeg libnotify zenity \
    libheif swaybg
# Backends según tu setup (dms/awww/mpvpaper pueden venir de AUR):
#   yay -S awww mpvpaper dms-shell
```

---

## 3. Verificación rápida

```bash
# Comprobar enlazado de bibliotecas
ldd build/umbriel-wallpicker | grep -E 'Qt6|glib|gdk|LayerShell|heif'

# Ejecutar (desde una sesión Wayland)
./build/umbriel-wallpicker
```

Si faltan módulos QML, Qt imprime un error indicando el import que no encuentra;
instala el paquete `qml6-module-...` (Debian) o `qt6-declarative` (Arch) correspondiente.
