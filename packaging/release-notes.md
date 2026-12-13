FocusPath fits in with the windows around it on Windows and macOS, and
recognizes more of the apps you work in.

## What's new

- **Native windows on Windows and macOS:** the system's own title bar and
  buttons, snapping to the screen edges and full screen.
- **Half and quarter of the screen**, on Linux too: the window can be as small
  as 640x400. When it is narrow the sidebar shows only icons.
- **Microsoft Store and built-in apps on Windows** (Notepad, Terminal,
  Settings...) can be picked for a session.
- **Steam, Discord, Slack and similar apps** are recognized on Windows. Steam
  used to count as off task; reports of those sessions are corrected too.
- Alt+Tab, the taskbar and the Start menu no longer count as off-task time.
- Safari is in the app list on macOS.

## Download

**Windows 10 / 11 (64-bit)**
- `FocusPath-0.4.0-windows-x64-setup.exe`: installs for your user only, no
  admin rights needed.
- `FocusPath-0.4.0-windows-x64.zip`: portable; unzip and run `FocusPath.exe`.

The builds are not code-signed yet. If SmartScreen warns, choose
**More info → Run anyway**.

**macOS 12 or newer (Apple silicon and Intel)**
- `FocusPath-0.4.0-macos.dmg`: open it and drag FocusPath to Applications.

The app is not notarized yet. The first time, right-click it in Applications
and choose **Open**. FocusPath tracks the app in front without any permission;
to record window titles too, allow it under **System Settings → Privacy &
Security → Accessibility** (the welcome tour has a button for this).

**Linux (x86_64, glibc 2.36 or newer: Debian 12, Pardus 23, Ubuntu 23.04,
Fedora 37 and later)**
- **AppImage**, any distribution: `FocusPath-0.4.0-x86_64.AppImage`
  ```sh
  chmod +x FocusPath-0.4.0-x86_64.AppImage
  ./FocusPath-0.4.0-x86_64.AppImage
  ```
- **.deb**, Debian / Ubuntu / Pardus: `focuspath_0.4.0_amd64.deb`
  ```sh
  sudo apt install ./focuspath_0.4.0_amd64.deb
  ```
- **tar.gz**, a plain folder with no install: `FocusPath-0.4.0-x86_64.tar.gz`
  ```sh
  tar xzf FocusPath-0.4.0-x86_64.tar.gz
  ./FocusPath-0.4.0-x86_64/focuspath      # ./install.sh adds a menu entry
  ```
  Or install, update and remove it with one command:
  ```sh
  curl -fsSL https://raw.githubusercontent.com/alihaydarsucu/FocusPath/main/install.sh | sh
  curl -fsSL https://raw.githubusercontent.com/alihaydarsucu/FocusPath/main/uninstall.sh | sh
  ```
  On GNOME Wayland the welcome tour installs the small tracker extension; log
  out and back in once after that. On KDE Plasma, Hyprland, Sway and similar
  desktops there is nothing to set up.

Verify any download with its `.sha256` file, e.g.
`sha256sum -c focuspath_0.4.0_amd64.deb.sha256`
(on Windows: `Get-FileHash FocusPath-0.4.0-windows-x64-setup.exe`).

## Privacy

FocusPath does not collect any data: no network code, no accounts, no
analytics, no update checks, on every platform. What it records while a
session runs stays on your computer. Details in [PRIVACY.md](https://github.com/alihaydarsucu/FocusPath/blob/main/PRIVACY.md).

See [CHANGELOG.md](https://github.com/alihaydarsucu/FocusPath/blob/main/CHANGELOG.md) for everything in this release.
