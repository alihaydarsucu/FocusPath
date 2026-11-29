<p align="center">
  <img src="pictures/FocusPath.png" alt="FocusPath logo" width="350" />
</p>

# FocusPath

FocusPath is a desktop utility designed to help you track your productivity by comparing your intended application usage with your actual focus. It follows which window is focused during a session, separates time in the apps you allowed from time elsewhere, and turns it into a session report.

🎥 **To learn more about FocusPath:** [Watch our video here.](https://youtu.be/2Ad7iqPG2-s)

---

### Key Capabilities
- **Workflow Planning:** Pick the apps a session allows, set the duration and tag it with an emoji. Save it as a template to reuse it.
- **Focus Tracking on X11 and GNOME Wayland:** Logs every change of the focused app or window title (sampled every 250 ms).
- **Live Session Screen:** Countdown ring, what is focused right now (on task / off task) and running totals. A desktop notification fires when the time is up.
- **Session Report:** Focus rate, focused vs. off-task time, distractions, longest focus streak, a timeline of the whole session and time per app. Export it as an image.
- **History & Templates:** Browse past sessions by period and reopen any report.

### Prerequisites
- **OS:** Linux. X11 sessions work directly. On **GNOME Wayland** FocusPath needs its small *FocusPath Tracker* GNOME Shell extension (see below); other Wayland desktops are not supported yet.
- **Framework:** Qt 6 (Widgets, SVG, D-Bus).
- **Build Tools:** CMake 3.16+ and a C++17 compiler. `nlohmann-json` is used from the system if installed, otherwise CMake downloads the pinned header.
- **Packages (Debian/Ubuntu/Pardus):** `qt6-base-dev qt6-svg-dev libx11-dev cmake g++`

### Build & Installation
```bash
git clone https://github.com/alihaydarsucu/FocusPath
cd FocusPath
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/focuspath
```

### GNOME Wayland: the tracker extension
Wayland does not let applications see other applications' windows; only GNOME Shell knows which window is focused. The bundled extension publishes just that (app id, app name, WM class and window title of the focused window) on the session D-Bus so FocusPath can read it. It sends nothing anywhere else.

- **From the app:** start a session; if the extension is missing FocusPath offers **Install tracker**.
- **From a terminal:** `extras/gnome-shell/install.sh`

GNOME loads a newly installed extension only after you **log out and back in once**. To remove it: `gnome-extensions uninstall focuspath-tracker@focuspath`.

### How to Use
1. **Setup:** Open **Workflow Setup**, search for the apps you want to allow and set the session length, name and icon.
2. **Focus:** Click **Start Tracking**. The sidebar locks while the session runs so the timer stays visible; FocusPath's own window counts as neither focus nor distraction.
3. **Review:** When the time is up (or you end the session early) the report opens. Reopen any report from **Dashboard** or **History**.

### Data & Architecture
- **Data:** `~/.local/share/FocusPath/` — `workflows/` (one JSON per session and per template), `logs/` (one JSONL focus log per session) and `results/` (exported report images). Set `FOCUSPATH_DATA_DIR` to use another folder.
- **Log format:** one line per focus segment: `window_class`, `window_title`, `app_id`, `app_name`, `duration_ms`, `ended_at`.
- **Engine (`focuspath_core`):**
    - `FocusSource` → `X11FocusSource` (X11) or `GnomeShellFocusSource` (D-Bus, push-based).
    - `WindowTracker`: turns focus samples into log segments, one log per session; the final segment is written when the session stops.
    - `AppCatalog` / `AppMatcher`: read installed `.desktop` entries and match allowed apps by desktop id, `StartupWMClass`, executable and (localized) name.
    - `LogParser`, `AppUsageAnalyzer`, `AttentionAnalyzer`, `SessionReport`: turn a log into the report. Time with nothing focused (overview, lock screen) is "away" and is not counted as a distraction; switches shorter than 5 s are not counted as distractions.

### Testing
`tests/run_headless_check.sh` starts a private, headless GNOME Shell with only the tracker extension enabled, opens two windows that GNOME maps to real apps and checks the recorded log and analysis end to end. It does not touch your desktop session.

### Troubleshooting
- **"FocusPath can't track windows":** on GNOME Wayland install the tracker extension and log out and back in once.
- **No apps counted as on task:** make sure the apps you use are in the session's allowed list; the report's *Time per app* shows exactly what was focused.
- **Build errors about Qt SVG:** install `qt6-svg-dev`.

### License
Distributed under the terms found in the [LICENSE](LICENSE) file.
