# Changelog

All notable changes to FocusPath are listed here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and versions follow
[Semantic Versioning](https://semver.org/).

## [0.5.0] - 2026-12-22

Dark mode, Pomodoro cycles and editable templates.

### Added
- Appearance: Light, Dark or System (follows the desktop), chosen in About.
- Pomodoro: optional work blocks with automatic short breaks and a long break
  every fourth block. Each block is saved as its own session, and the run ends
  with a combined summary.
- Templates can be created with **New template** and changed with **Edit** in
  a card's menu. Until now they could only be saved while setting up a session.
- Pomodoro: a notification when a break starts and when it is over.

### Changed
- The app icon has an off-white background, so it stays visible on dark docks
  and menus.

### Fixed
- Linux: the System appearance follows the desktop's light/dark setting in the
  released packages too, from the first window on and while the app runs.
- The current row of drop-down lists is readable in both appearances.
- Linux: notifications carry FocusPath's icon and appear under FocusPath in the
  desktop's notification settings.
- Deleting a template could remove another one created in the same second.

## [0.4.0] - 2026-12-13

Native window management and better app tracking on Windows and macOS.

### Added
- Windows: Microsoft Store and built-in apps (Notepad, Terminal, Settings,
  WhatsApp...) are in the app list and count as on task when allowed.

### Changed
- **Windows and macOS use the system's window frame.** Dragging to the top or
  a screen edge, Snap Layouts, macOS window tiling and the standard window
  buttons (top left on macOS) now work.
- The window can be as small as 640x400 (was 1000x640), so it fits half or a
  quarter of a laptop screen. Below 900 px the sidebar shows only icons, and
  pages scroll when the window is short.

### Fixed
- Windows: apps that draw their window from a helper program count as the app
  you picked. Steam was recorded as "Steam Client WebHelper" and off task;
  reports of those sessions are corrected too.
- Windows: Discord, Slack and other apps that start through `Update.exe` are all
  listed, not just the first one found.
- Windows: the Alt+Tab switcher, taskbar, desktop, Start menu and search no
  longer count as off-task time, and File Explorer is no longer named after
  another Start menu shortcut ("Windows Software Development Kit").
- macOS: Safari is listed among the installed apps and shows its icon.
- Drop-down lists show their arrow.
- The resize cursor no longer sticks after the pointer leaves the window edge.

## [0.3.0] - 2026-12-06

FocusPath on Windows and macOS.

### Added
- **Windows and macOS.** Focus tracking on Windows 10/11 (foreground window
  and its program) and macOS 12+ (app in front; window titles too when the
  Accessibility permission is granted, which the welcome tour asks for).
  Installed apps are listed from the Start Menu and from `/Applications`.
- **Windows downloads:** a per-user installer (no admin rights) and a portable
  zip. **macOS download:** a universal (Apple silicon and Intel) `.dmg`.
  Both are built by CI, with `.sha256` checksums.
- Session-end notifications on Windows and macOS through the system tray.

### Changed
- App icons for the UI are bundled, so they look the same on every platform.

## [0.2.0] - 2026-12-05

Window tracking on most Linux desktops, not just X11 and GNOME.

### Added
- **Focus tracking on Hyprland, Sway, niri, river, labwc, Wayfire** and other
  Wayland compositors that offer `wlr-foreign-toplevel-management`. Nothing to
  install: FocusPath asks the compositor directly over its own Wayland
  connection.
- **Focus tracking on KDE Plasma Wayland** (Plasma 5 and 6). While FocusPath
  runs it loads a small KWin script over D-Bus that reports the focused
  window back to it, and unloads it on exit. Nothing is installed.
- `tests/kwin/run.sh` checks the KDE backend against a fake KWin, without KDE.
- **History:** delete a single session, or clear all history from the "⋯"
  menu; clicking a past session opens its report.
- **Session setup:** click an app's row to add it.
- `install.sh` and `uninstall.sh`: install, update or remove FocusPath on any
  distribution with one command.

### Changed
- The welcome tour and error messages name the supported desktops; Turkish
  translations updated.
- Building from source needs `libwayland-dev` (and `wayland-scanner`).
- The About dialog keeps a fixed size.

### Fixed
- An app whose id is also another desktop file's command (e.g. `foot` and
  `foot-server.desktop`) was shown under the wrong name.

## [0.1.0] - 2026-11-30

First public release.

### Added
- **Linux downloads**, built and published by CI on every `v*` tag, each with
  a `.sha256` checksum: an **AppImage** (with a `.zsync` file for updates), a
  **.deb** for Debian, Ubuntu and Pardus, and a portable **tar.gz** with an
  `install.sh` for a menu entry.
- **PRIVACY.md**: FocusPath collects no data; the page lists exactly what is
  recorded during a session and where it is kept. The welcome tour and About
  say the same.
- **Welcome tour** on first launch: what FocusPath records, checking that
  window tracking works on this desktop (installs the GNOME Wayland tracker
  in place), adding the AppImage to the applications menu, and a first session.
- **Turkish translation.** The welcome tour starts by asking for the language
  (Türkçe or English); About can switch it later. Dates, day names and
  durations follow the chosen language.
- **About** dialog: version, credits, data folder, applications-menu entry and
  a way back into the tour.
- **Desktop integration**: app id `io.github.alihaydarsucu.FocusPath`, app icon,
  `.desktop` entry, AppStream metadata and `cmake --install` rules.
- **Focus tracking on GNOME Wayland** through the bundled *FocusPath Tracker*
  GNOME Shell extension, next to X11.
- **Session report**: a written summary, focus rate, an app-by-app activity grid
  with clock times, a distractions lane and time per app with app icons.
- **History**: a day x hour focus heat map built from each session's log, and
  week-by-week navigation (also on the dashboard).
- **Live session screen** with a countdown ring and what is focused right now.
- Headless end-to-end tracking check (`tests/run_headless_check.sh`).

### Changed
- New design system: bundled Inter and Newsreader fonts, colors taken from the
  logo, GNOME-style header bar and sidebar.
- Sessions, logs and exported reports live in `~/.local/share/FocusPath`.
- Allowed apps are matched by desktop id, WM class, executable and localized
  name, so renamed or localized apps are still recognised.

### Removed
- Unused widgets, images and the old SVG report charts.

[0.5.0]: https://github.com/alihaydarsucu/FocusPath/releases/tag/v0.5.0
[0.4.0]: https://github.com/alihaydarsucu/FocusPath/releases/tag/v0.4.0
[0.3.0]: https://github.com/alihaydarsucu/FocusPath/releases/tag/v0.3.0
[0.2.0]: https://github.com/alihaydarsucu/FocusPath/releases/tag/v0.2.0
[0.1.0]: https://github.com/alihaydarsucu/FocusPath/releases/tag/v0.1.0
