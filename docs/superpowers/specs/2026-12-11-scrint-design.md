# Scrint: design

Date: 2026-12-11. Status: draft for Safturento's approval.

## Intent

Scrint replaces Greenshot for Safturento. Greenshot does the two things they use (window capture and region capture, saved to a folder and copied to the clipboard), but:

- It sometimes leaves `${title}` blank, so the path starts with `\`, the save fails with "unable to find suitable location", and because the clipboard copy comes after the save, the image never reaches the clipboard either.
- `${title}` is the full window title, so every Firefox tab name becomes its own folder holding one screenshot.

Scrint keeps the fast two-hotkey workflow, never loses a capture to a bad path, and groups files by a simple app name. It must build for Windows, macOS and Linux from one codebase. Safturento's main machine is Windows (they also use WSL).

## Goals

1. **Quick window hotkey.** Captures the currently focused window with no UI. Copies to the clipboard and saves to the configured folder. Optional notification and optional sound, each separately for success and failure.
2. **Selection hotkey (the 95% case).** Enters selection mode over a frozen image of the screen(s):
   - A click (mouse down and up with almost no movement) selects the window under the cursor: the selection box snaps to that window's bounds.
   - A drag from point A to point B selects that rectangle.
   - Either way the result is the same editable selection box: it can be moved, and resized by edges and corners.
   - A small icon toolbar sits beside the box (placed so it stays on screen) with:
     - Clipboard toggle.
     - Save-to-file toggle, with a preview of the resolved file path.
     - Detailed-folder toggle (see Naming), which updates the path preview live.
     - Confirm and cancel buttons.
   - Enter confirms, Esc cancels. Toggles start from configured defaults.
3. **Naming with two variables.** `${app}` is the simple application name ("Firefox"), `${title}` is the full window title. Safturento's intended default pattern is roughly
   `${app}\${capturetime:yyyy-MM-dd HH_mm_ss}-${title}`
   so files group by app folder, and the title lives in the file name.
4. **Detailed folder option.** A second, configurable "detailed" pattern (e.g. `${app}\${title}\...`) chosen by the toolbar toggle per capture.
5. **Settings window** using native-looking OS dialogs: hotkeys, output folder, patterns, image format, default toggle states, notification and sound options, start with OS.
6. **Never lose a capture.** Clipboard copy happens first, independent of saving. Saving always produces a valid path.
7. Runs in the background with a tray / menu-bar icon (settings, capture actions, quit).

## Non-goals (for now)

- Annotation editor and scrolling capture. Wanted later, so the design should leave room (captures pass through a single pipeline where an editor step can later be inserted).
- Video recording. Maybe much later.
- Uploading / sharing services.

## Anti-goals

- Any capture that silently ends up nowhere. If saving fails, the user is told (notification/sound per settings), and the image is still on the clipboard if clipboard was on.
- A folder per window title by default.
- Selection mode that feels slower than Greenshot: the overlay must appear essentially instantly after the hotkey.

## Constraints

- One C++ / Qt 6 codebase, CMake build, producing Windows, macOS and Linux binaries. Target the current Qt LTS (6.12 at time of writing; 6.8 LTS acceptable as a floor).
- Global hotkeys via QHotkey (now maintained at github.com/QtCommunity/QHotkey), vendored or fetched by CMake.
- Small per-OS code is expected for: window under cursor and its bounds, focused window, simple app name, start-with-OS.
- macOS: needs Screen Recording permission (prompted once by the OS) and possibly Accessibility for some window info.
- Linux: full support on X11. On Wayland, global capture, window enumeration and global hotkeys are restricted by the compositor; Wayland is best-effort (region capture via the screenshot portal if feasible), not a launch requirement.
- High-DPI and multiple monitors with different scale factors must work on Windows (Safturento's main use). Saved images are at native pixel resolution.

## Approaches considered

1. **Qt 6 in C++ (chosen by Safturento).** One toolkit for overlay, toolbar, tray and settings; Qt widgets use each OS's style so settings look native on Windows/macOS. Flameshot proves the overlay approach in Qt. Trade-off: styled-native rather than truly native controls; heavier build setup.
2. **wxWidgets in C++.** Truly native controls everywhere, but the custom overlay with draggable box and floating toolbar is clunkier and less proven.
3. **Rust core with a separate native settings UI per OS.** Small and fast, but three settings UIs to write and keep in sync.

Web-UI toolkits (Electron, Tauri) were ruled out by the native-settings requirement.

## Decided by Safturento

- Two hotkeys, behaviors as in Goals 1 and 2.
- `${app}` and `${title}` variables; app folder with title in the file name.
- Detailed-folder choice is a toggle in the selection toolbar.
- Clipboard and file both on by default (matches current Greenshot setup); toolbar has toggles for each.
- Settings menu with native OS look.
- Qt 6 / C++.
- Quick window capture shows what's on screen: a crop of the screen at the window's bounds, overlapping windows included (not an OS window-only capture).
- Repo: github.com/Safturento/scrint.

## Proposed by Claude (correct me)

- **Clipboard first, then save**, each step independent; a failed save shows a failure notification (if enabled) naming the reason.
- **Path safety:** blank `${app}` or `${title}` falls back to `Unknown`; characters invalid on the target OS are replaced with `_`; trailing dots/spaces trimmed (Windows); each path component capped (e.g. 100 chars) and the whole path kept under OS limits; if the file exists, append ` (2)`, ` (3)`.
- **Simple app name source:**
  - Windows: the executable's version-info `FileDescription` / `ProductName` (gives "Firefox"), falling back to the exe name without extension.
  - macOS: the owning app's localized name (`NSRunningApplication.localizedName`).
  - Linux X11: `WM_CLASS` class name, falling back to the process name.
  - A user-editable alias table in settings (e.g. `firefox.exe -> Firefox`, or merge `Code` into `VS Code`).
- **Selection mode freezes the screen:** on hotkey, grab every monitor, then show a fullscreen overlay per monitor drawing the frozen image dimmed outside the selection. The final image is cropped from the frozen grab, so what you see is exactly what you get and the toolbar never appears in the shot.
- **Window snapping during selection:** at hotkey time, record the list of visible top-level windows with bounds and z-order (from the OS, not from the frozen image), and hit-test the click against it. Hovering highlights the window that a click would select.
- **Window bounds:** on Windows, come from DWM extended frame bounds so the invisible resize border isn't included.
- **Image format:** PNG by default; JPG with quality setting as an option.
- **Pattern syntax:** keep Greenshot-style `${capturetime:<Qt date format>}` so their existing pattern ports over with `${title}` changed to `${app}`.
- **Settings storage:** QSettings (registry on Windows by default is fine, or an INI next to the user config dir; prefer INI for easy backup).
- **Sounds:** short bundled success/failure sounds, user-replaceable.
- **Single instance:** a second launch just opens settings.
- **CI:** GitHub Actions builds for windows-latest, macos-latest, ubuntu-latest on every push, so "compiles on all three" is continuously checked.

- **Multi-monitor selections:** one shared selection in virtual-desktop coordinates across all overlays, so a box can span monitors. A box crossing monitors with different scale factors is saved at the highest scale among them, with the lower-scale part upscaled.
- **Platform depth:** Windows gets the full feature set and real testing first. macOS and Linux (X11) must compile in CI and get the per-OS code, with best-effort testing; macOS signing/notarization comes later (until then the Screen Recording prompt may repeat after rebuilds).
- **WSL GUI apps** show up on Windows as the Remote Desktop client (`msrdc`). For those, `${app}` uses the Linux app name parsed from the window title / class rather than `msrdc`. Scrint itself runs natively on Windows, not inside WSL.
- **Default hotkeys:** PrintScreen for selection, Alt+PrintScreen for quick window, both configurable. If a key can't be registered (Greenshot or Windows' Snipping Tool holds it), Scrint says so and points to settings. No Greenshot settings import; the pattern is typed in once.

## Left to the builder

- Internal class structure and file layout.
- Exact toolbar icon set (simple monochrome icons bundled as resources).
- Toolbar placement rules beyond "beside the box and fully on screen".
- Packaging/installers (a zipped Windows build first; installers later).
