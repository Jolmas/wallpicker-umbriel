cmake_minimum_required(VERSION 3.24)
project(umbriel-wallpicker VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)
include(CheckIPOSupported)
check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error)
if(ipo_supported AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    DBus
    Concurrent
    ShaderTools
)
find_package(LayerShellQt QUIET)
find_package(PkgConfig REQUIRED)
pkg_check_modules(THEME_DEPS REQUIRED gdk-pixbuf-2.0 gio-2.0 glib-2.0)
pkg_check_modules(HEIF QUIET libheif)

qt_standard_project_setup(REQUIRES 6.5)
qt_policy(SET QTP0004 NEW)

qt_add_executable(umbriel-wallpicker
    src/main.cpp
    src/WallpaperController.h
    src/WallpaperController.cpp
    src/theme_engine.h
    src/theme_engine.c
)

qt_add_qml_module(umbriel-wallpicker
    URI UmbrielWallpicker
    VERSION 1.0
    QML_FILES
        src/qml/Main.qml
)

qt_add_shaders(umbriel-wallpicker "wallpicker_shaders"
    PREFIX "/shaders"
    BASE "src/qml"
    FILES
        src/qml/rounded_card.frag
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(umbriel-wallpicker PRIVATE
        -Wall -Wextra
        $<$<CONFIG:Release>:-O3>
    )
endif()

target_include_directories(umbriel-wallpicker PRIVATE ${THEME_DEPS_INCLUDE_DIRS})
target_link_directories(umbriel-wallpicker PRIVATE ${THEME_DEPS_LIBRARY_DIRS})

target_link_libraries(umbriel-wallpicker PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::DBus
    Qt6::Concurrent
    ${THEME_DEPS_LIBRARIES}
)

if(LayerShellQt_FOUND)
    target_compile_definitions(umbriel-wallpicker PRIVATE HAVE_LAYERSHELLQT)
    target_link_libraries(umbriel-wallpicker PRIVATE LayerShellQt::Interface)
endif()

if(HEIF_FOUND)
    message(STATUS "libheif found: built-in HEIC/HEIF decoding enabled")
    target_compile_definitions(umbriel-wallpicker PRIVATE HAVE_LIBHEIF)
    target_include_directories(umbriel-wallpicker PRIVATE ${HEIF_INCLUDE_DIRS})
    target_link_directories(umbriel-wallpicker PRIVATE ${HEIF_LIBRARY_DIRS})
    target_link_libraries(umbriel-wallpicker PRIVATE ${HEIF_LIBRARIES})
else()
    message(STATUS "libheif not found: HEIC/HEIF decoding relies on Qt image plugins or external tools")
endif()

install(TARGETS umbriel-wallpicker RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/umbriel-wallpicker.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
