# Spotlight Pointer

Dims the screen and keeps lit the part you are reading. Windows and Linux (X11).

## Modes

- **Circle** - a soft spotlight that follows the mouse.
- **Band** - a full-width reading ruler that follows the mouse.
- **Areas** - only the rectangles you draw stay lit.

Drawn areas stay lit in every mode. Clicks and scrolling pass through the dimmed layer.

## Shortcuts

| Shortcut | Action |
|---|---|
| Ctrl+Alt+L | On / off |
| Ctrl+Alt+M | Next mode |
| Ctrl+Alt+A | Draw areas (drag to add, right-click removes, Esc finishes) |
| Ctrl+Alt+C | Clear areas |
| Ctrl+Alt+= / Ctrl+Alt+- | Bigger / smaller |
| Ctrl+Alt+0 / Ctrl+Alt+9 | Darker / lighter |
| Ctrl+Alt+Q | Quit |

The same actions are in the tray icon menu.

## Build

Needs Qt 6 and CMake.

On Debian or Ubuntu:

    sudo apt install build-essential cmake pkg-config qt6-base-dev libx11-dev libxcb1-dev
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ./build/spotlight-pointer

On Windows, open `CMakeLists.txt` in Qt Creator, or run from a Qt command prompt:

    cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    windeployqt build\spotlight-pointer.exe

## Linux notes

A compositor is required for transparency. Wayland sessions are not supported: the app
runs through XWayland there, which cannot see the mouse over native Wayland windows.
