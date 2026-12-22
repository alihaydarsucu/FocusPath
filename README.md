<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="pictures/FocusPath-dark.svg" />
    <img src="pictures/FocusPath.svg" alt="FocusPath logo" width="400" />
  </picture>
</p>

# FocusPath

FocusPath is a desktop app for focus sessions on Linux, Windows and macOS. You pick the apps a session allows and set a timer; FocusPath notes which app has focus while it runs and then shows how much of the session went where you meant it to, and what pulled you away.

<p align="center">
  <img src="docs/screenshots/after-report.png" alt="Session report with a written summary, focus rate, activity grid and time per app" width="800" />
</p>

## Install

On Linux, one command installs the latest release on any x86_64 distribution: the `.deb` where apt is available, otherwise the tar.gz in `~/.local/opt/FocusPath` with a menu entry (no root needed; `--user` picks this on apt systems too). It checks the download's checksum; run it again to update.

```sh
curl -fsSL https://raw.githubusercontent.com/alihaydarsucu/FocusPath/main/install.sh | sh
```

Or download it yourself. Every [release](https://github.com/alihaydarsucu/FocusPath/releases/latest) has downloads for Linux, Windows and macOS. Pick one:

| Download | For | How |
| --- | --- | --- |
| `FocusPath-<version>-x86_64.AppImage` | any distribution | `chmod +x FocusPath-*.AppImage` then run it |
| `focuspath_<version>_amd64.deb` | Debian, Ubuntu, Pardus | `sudo apt install ./focuspath_*_amd64.deb` |
| `FocusPath-<version>-x86_64.tar.gz` | a plain folder, no install | `tar xzf FocusPath-*.tar.gz`, then `./focuspath` inside it (`./install.sh` adds a menu entry) |
| `FocusPath-<version>-windows-x64-setup.exe` | Windows 10 and 11 (64-bit) | run it; installs for your user only, no admin rights needed |
| `FocusPath-<version>-windows-x64.zip` | Windows, portable | unzip anywhere and run `FocusPath.exe` |
| `FocusPath-<version>-macos.dmg` | macOS 12 or newer, Apple silicon and Intel | open it and drag FocusPath to Applications |

On first launch a short welcome tour checks that window tracking works, offers to add FocusPath to your applications menu and walks you to your first session. You can open the tour again from **About** in the sidebar.

- **Linux requirements:** x86_64 with glibc 2.36 or newer (Debian 12, Pardus 23, Ubuntu 23.04, Fedora 37 and later).
- **Windows:** the builds are not code-signed yet, so SmartScreen may warn on first run: choose **More info → Run anyway**.
- **macOS:** the app is not notarized yet. The first time, right-click FocusPath in Applications and choose **Open** (or allow it under **System Settings → Privacy & Security → Open Anyway**). FocusPath tracks the app in front without any permission; to record window titles too, allow it under **Privacy & Security → Accessibility**. The welcome tour has a button for this.
- **Linux desktops:** X11 sessions work as they are. **GNOME Wayland** needs the small FocusPath Tracker extension, which the tour installs for you; log out and back in once afterwards. **Hyprland, Sway, niri, river, labwc, Wayfire** and other compositors with the `wlr-foreign-toplevel-management` protocol work with nothing to set up. **KDE Plasma** works too: while FocusPath runs it loads a small KWin script over D-Bus that reports only the focused window to it, and unloads it on exit. COSMIC on Wayland is not supported yet; X11 sessions work everywhere.
- **Checksums:** every download has a `.sha256` file, e.g. `sha256sum -c FocusPath-*.AppImage.sha256`.
- **Older systems or Ubuntu 22.04:** build from source (below).

### Uninstall

On Linux, one command finds and removes FocusPath however it was installed, on any distribution. It asks before each step and keeps your sessions unless you say otherwise (`--yes` to skip the questions, `--purge` to delete your data too):

```sh
curl -fsSL https://raw.githubusercontent.com/alihaydarsucu/FocusPath/main/uninstall.sh | sh
```

Or by hand:

| Installed with | Remove with |
| --- | --- |
| `.deb` | `sudo apt remove focuspath` |
| AppImage | **About → Applications menu → Remove** (if you added it to the menu), then delete the `.AppImage` file |
| `tar.gz` | `./install.sh --uninstall` inside the folder (if you ran `./install.sh`), then delete the folder |
| `sudo cmake --install build` | `sudo xargs rm < build/install_manifest.txt` |
| Windows installer | **Settings → Apps → Installed apps → FocusPath → Uninstall** |
| Windows zip | delete the folder |
| macOS | drag FocusPath from Applications to the Trash |

On GNOME Wayland, also remove the tracker extension: `gnome-extensions uninstall focuspath-tracker@focuspath`. The KWin script is never installed, so there is nothing to remove on KDE Plasma.

Your sessions, templates and settings stay in place. To delete them too: on Linux `rm -rf ~/.local/share/FocusPath ~/.config/FocusPath`; on Windows delete `%LOCALAPPDATA%\FocusPath` and the `HKEY_CURRENT_USER\Software\FocusPath` registry key; on macOS delete `~/Library/Application Support/FocusPath` and the FocusPath file in `~/Library/Preferences`.

## Features

- **Session planning:** choose the allowed apps, the length, a name and an emoji; save it as a template to reuse it. Templates can also be made with **New template** and changed with **Edit** on the Templates page.
- **Pomodoro cycles:** turn on **Pomodoro cycles** in the session setup and FocusPath repeats work blocks with automatic breaks (5 minutes by default, three times longer after every fourth block) until you stop. A notification marks each break's start and end; each block is saved as its own session and the run ends with a combined summary.
- **Focus tracking on Windows, macOS, X11, GNOME, KDE Plasma and wlroots-style compositors (Hyprland, Sway, niri...):** every change of the focused app or window title is logged (sampled every 250 ms), only while a session runs.
- **Live session screen:** a countdown ring, what is focused right now (on task or off task) and running totals. A desktop notification fires when time is up.
- **Session report:** a two-or-three sentence summary, focus rate, focused and off-task time, distractions and the longest focus streak; an app-by-app activity grid with clock times and a lane for every distraction; time per app with app icons. Export it as an image.
- **Dashboard and History:** week-by-week totals, a day × hour heat map of focused and distracted hours, and every past session with its report.
- **Light and dark:** pick Light, Dark or System in About. System follows the desktop's light/dark setting, also when it changes while FocusPath runs.
- **English and Turkish:** the welcome tour asks for the language first; change it later in About.

<table>
  <tr>
    <td><img src="docs/screenshots/after-dashboard.png" alt="Dashboard" /></td>
    <td><img src="docs/screenshots/after-history.png" alt="History with the weekly focus heat map" /></td>
  </tr>
  <tr>
    <td><img src="docs/screenshots/after-setup.png" alt="Choosing the allowed apps for a session" /></td>
    <td><img src="docs/screenshots/after-running.png" alt="A running session" /></td>
  </tr>
  <tr>
    <td colspan="2"><img src="docs/screenshots/templates-light-dark.webp" alt="The Templates page and the template editor with Pomodoro cycles, in the dark and the light appearance" /></td>
  </tr>
</table>

## How to use

1. **Set up:** open **Workflow Setup**, add the apps you want to work in, then set the length, name and icon.
2. **Focus:** click **Start Tracking**. The sidebar locks while the session runs so the timer stays visible. FocusPath's own window counts as neither focus nor distraction.
3. **Review:** when time is up (or you end early) the report opens. Reopen any report from **Dashboard** or **History**.

## Privacy and data

**FocusPath does not collect any data.** It has no network code, no accounts, no analytics, no crash reporting and no update checks. It records which app has focus only while a session runs, and keeps that on your computer. See [PRIVACY.md](PRIVACY.md) for exactly what is recorded.

- **Location** (also shown in **About**): `~/.local/share/FocusPath/` on Linux, `%LOCALAPPDATA%\FocusPath\` on Windows, `~/Library/Application Support/FocusPath/` on macOS.
  - `workflows/`: one JSON file per session and per template.
  - `logs/`: one JSONL focus log per session.
  - `results/`: exported report images.
- **Other folder:** set `FOCUSPATH_DATA_DIR` to keep data elsewhere.
- **What a log line holds:** `window_class`, `window_title`, `app_id`, `app_name`, `duration_ms`, `ended_at`.
- **Settings:** the language, the appearance and the welcome tour's state are kept in `~/.config/FocusPath/FocusPath.conf` on Linux, the registry key `HKEY_CURRENT_USER\Software\FocusPath` on Windows and the FocusPath file in `~/Library/Preferences/` on macOS.

## GNOME Wayland: the tracker extension

Wayland does not let applications see other applications' windows; only GNOME Shell knows which window is focused. The bundled extension publishes just that (app id, app name, WM class and window title of the focused window) on the session D-Bus so FocusPath can read it. It sends nothing anywhere else.

- **From the app:** the welcome tour installs it, and so does starting a session when it is missing.
- **From a terminal:** `extras/gnome-shell/install.sh`

GNOME loads a newly installed extension only after you **log out and back in once**. To remove it: `gnome-extensions uninstall focuspath-tracker@focuspath`.

## Build from source

Needs Qt 6 (Widgets, SVG, D-Bus), CMake 3.16+ and a C++17 compiler. `nlohmann-json` is used from the system if installed, otherwise CMake downloads the pinned header.

```bash
# Debian / Ubuntu / Pardus
sudo apt install qt6-base-dev qt6-svg-dev qt6-tools-dev qt6-l10n-tools libx11-dev libwayland-dev pkg-config cmake g++

git clone https://github.com/alihaydarsucu/FocusPath
cd FocusPath
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/focuspath
```

To install it system-wide, with the menu entry, icon and AppStream metadata, run `sudo cmake --install build`. This installs under `/usr/local` unless you set `-DCMAKE_INSTALL_PREFIX`.

### Build the AppImage

```bash
sudo apt install qt6-wayland qt6-wayland-dev zsync file curl
packaging/build-appimage.sh          # writes build-appimage/FocusPath-<version>-x86_64.AppImage
```

The script installs into an AppDir and bundles Qt with [linuxdeploy](https://github.com/linuxdeploy/linuxdeploy). An AppImage runs on systems with the same or a newer glibc than the one it was built on, so build on the oldest distribution you want to support. CI does this in a Debian 12 container (`.github/workflows/appimage.yml`).

### Making a release

Do the release work on a branch named `release/vX.Y.Z` (e.g. `release/v0.4.0`) and open a pull request into `main`:

1. Bump the version in `CMakeLists.txt` (`project(focuspath VERSION …)`) and add a `<release>` entry to `packaging/io.github.alihaydarsucu.FocusPath.metainfo.xml`.
2. Add the changes to `CHANGELOG.md` and update `packaging/release-notes.md`.
3. Merge the pull request. `.github/workflows/tag-release.yml` tags the merge commit `vX.Y.Z` (it stops if the branch name and `CMakeLists.txt` disagree, or the tag exists) and starts the Linux and Windows/macOS builds, which publish the GitHub Release. The website picks up the new version once every platform's files are in the release.

To release without that pull request, tag and push by hand: `git tag vX.Y.Z && git push origin vX.Y.Z`.

## Architecture

- **`focuspath_core`** (no UI):
  - `FocusSource` picks one backend: `WindowsFocusSource`, `MacFocusSource`, `X11FocusSource` (X11), `GnomeShellFocusSource` (GNOME Wayland, D-Bus, push-based), `KWinFocusSource` (KDE Plasma, a KWin script over D-Bus) or `WlrFocusSource` (`wlr-foreign-toplevel-management` compositors).
  - `WindowTracker` turns focus samples into log segments: one log per session, with the final segment written when the session stops.
  - `AppCatalog` / `AppMatcher` read installed `.desktop` entries and match allowed apps by desktop id, `StartupWMClass`, executable and localized name.
  - `LogParser`, `AppUsageAnalyzer`, `AttentionAnalyzer` and `SessionReport` turn a log into the report.
    - Time with nothing focused (overview, lock screen) counts as "away", not as a distraction.
    - Switches shorter than 5 s are not counted as distractions.
  - `TrackerExtension` installs the GNOME Shell extension.
  - `DesktopIntegration` adds an AppImage to the applications menu.
- **UI** (`src/ui`): Qt Widgets with a custom-drawn design system (`Theme.h`, light and dark palettes; on Linux, System mode listens to the desktop portal's `color-scheme`), a client-side header bar and sidebar, and QPainter charts (`ReportCharts`, `FocusHeatmap`, `WeeklyBarChart`).
- **Translations** (`translations/`): English is the source language; `focuspath_tr.ts` holds Turkish and `focuspath_en.ts` only English plural forms. After changing UI text, run `cmake --build build --target update_translations`, translate the new entries (Qt Linguist works) and rebuild.

## Testing

`tests/run_headless_check.sh` checks tracking end to end without touching your desktop session:

1. Starts a private, headless GNOME Shell with only the tracker extension enabled.
2. Opens two windows that GNOME maps to real apps.
3. Checks the recorded log and the analysis.

## Troubleshooting

- **"FocusPath can't track windows":** on GNOME Wayland, install the tracker extension (About → Show welcome tour) and log out and back in once.
- **The AppImage doesn't start:** make it executable (`chmod +x`). On distributions without FUSE 2, run it with `--appimage-extract-and-run`.
- **FocusPath vanished from the menu after moving the AppImage:** open it once from its new location and the menu entry follows it.
- **No apps counted as on task:** make sure the apps you use are in the session's allowed list; the report's *Time per app* shows exactly what was focused.
- **Build errors about Qt SVG:** install `qt6-svg-dev`.

## Contributors

- [Ali Haydar Sucu](https://github.com/alihaydarsucu)
- [Alpdoğan Kurt](https://github.com/AlpdoganK)
- [Burak Semih Bileci](https://github.com/BurakBileci)
- [İbrahim Hakkı Ergin](https://github.com/06ergin06)
- [Mehmet Fatih Şenal](https://github.com/MFSenal)

## License

MIT. See [LICENSE](LICENSE). The bundled Inter and Newsreader fonts are under the SIL Open Font License; see `resources/fonts/`.
