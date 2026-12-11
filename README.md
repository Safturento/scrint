# Scrint

A small screenshot tool for Windows, macOS and Linux (X11), built with Qt 6. It lives in the
tray and has two hotkeys:

- **Selection** (default `Print`): freezes the screen. Click a window to select it, or drag a
  rectangle. Move or resize the box, pick clipboard / file / detailed folder in the toolbar,
  then press **Enter** (or ✓) to capture or **Esc** to cancel. Double-click inside the box also
  captures; right-click cancels.
- **Quick window** (default `Alt+Print`): captures the focused window straight to the
  clipboard and your folder, with no UI.

The clipboard copy always happens first, so a failed save (missing drive, bad folder) never
loses the screenshot. Failures show a notification and play a sound (both configurable).

## File names

Set the folder and patterns in **Settings** (tray menu, or run `scrint --settings`).

| Variable | Meaning |
| --- | --- |
| `${app}` | Simple app name, e.g. `Firefox` |
| `${title}` | Full window title |
| `${shorttitle}` | Window title without the app's name, e.g. `Instagram • Messages` instead of `Instagram • Messages — Firefox Developer Edition` |
| `${capturetime:yyyy-MM-dd HH_mm_ss}` | Capture time ([Qt date format](https://doc.qt.io/qt-6/qdatetime.html#toString)); Greenshot's `d"..."` form also works |

Use `/` or `\` for folders. Default pattern: `${app}/${capturetime:yyyy-MM-dd HH_mm_ss}-${title}`.
The detailed pattern (toolbar folder button) defaults to
`${app}/${shorttitle}/${capturetime:yyyy-MM-dd HH_mm_ss}-${shorttitle}`.

Blank names become `Unknown`, characters the OS doesn't allow become `_`, long names are
shortened, and an existing file gets ` (2)`, ` (3)`, …

`${app}` comes from the program's description on Windows, the app name on macOS and
`WM_CLASS` on Linux. Rename any of them under **Settings → App names**. Linux apps running
through WSL are named from their window title instead of "Remote Desktop".

## Installing and updating

Download `Scrint-Setup-<version>.exe` from the
[latest release](https://github.com/Safturento/scrint/releases/latest) and run it. It installs
for your user only (no admin prompt), adds a Start menu entry and can start Scrint when you
sign in.

Scrint checks for new releases at startup and once a day (Settings → Output → "Check for
updates automatically"), or on demand from the tray menu. On Windows, "Install update"
downloads the new installer, checks it against GitHub's checksum, installs it silently and
restarts Scrint. On macOS and Linux it opens the release page.

**Making a release:** change the number in the `VERSION` file on `main` (e.g. `0.2.1`). The
`release` workflow builds and tests all three systems, then publishes the installer and the
macOS and Linux builds as GitHub Release `v0.2.1`. It can also be started by hand from the
Actions tab, and it skips versions that are already released.

## Building

Needs CMake ≥ 3.21, a C++17 compiler and Qt ≥ 6.4 with Multimedia. QHotkey is fetched
automatically.

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

- **Windows:** install Qt 6.8 or newer (MSVC) with the Qt Multimedia module, build from a
  "x64 Native Tools" prompt, then run `windeployqt build/scrint.exe`.
- **macOS:** Qt from the online installer or Homebrew (`brew install qt`). On first capture
  macOS asks for Screen Recording permission.
- **Linux:** `sudo apt install qt6-base-dev qt6-multimedia-dev libx11-dev libxkbcommon-dev`.

Every push is built and tested on all three systems by GitHub Actions; the builds are
attached to each run as artifacts.

## Debugging

- `scrint --list-windows` prints the windows Scrint can see and the app name it picks.
- `QT_LOGGING_RULES="scrint.*=true" scrint` logs each capture.

## Known limits

- Linux on Wayland: global hotkeys and window detection are blocked by most compositors.
  Use an X11 session for now.
- macOS builds are not signed, so the Screen Recording prompt may come back after updates.
