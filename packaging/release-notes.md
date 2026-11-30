FocusPath now runs on Windows and macOS as well as Linux, in English and Turkish.

## Download

**Windows 10 / 11 (64-bit)**
- `FocusPath-0.2.0-windows-x64-setup.exe`: installs for your user only, no
  admin rights needed.
- `FocusPath-0.2.0-windows-x64.zip`: portable; unzip and run `FocusPath.exe`.

The builds are not code-signed yet. If SmartScreen warns, choose
**More info → Run anyway**.

**macOS 12 or newer (Apple silicon and Intel)**
- `FocusPath-0.2.0-macos.dmg`: open it and drag FocusPath to Applications.

The app is not notarized yet. The first time, right-click it in Applications
and choose **Open**. FocusPath tracks the app in front without any permission;
to record window titles too, allow it under **System Settings → Privacy &
Security → Accessibility** (the welcome tour has a button for this).

**Linux (x86_64, glibc 2.36 or newer: Debian 12, Pardus 23, Ubuntu 23.04,
Fedora 37 and later)**
- **AppImage**, any distribution: `FocusPath-0.2.0-x86_64.AppImage`
  ```sh
  chmod +x FocusPath-0.2.0-x86_64.AppImage
  ./FocusPath-0.2.0-x86_64.AppImage
  ```
- **.deb**, Debian / Ubuntu / Pardus: `focuspath_0.2.0_amd64.deb`
  ```sh
  sudo apt install ./focuspath_0.2.0_amd64.deb
  ```
- **tar.gz**, a plain folder with no install: `FocusPath-0.2.0-x86_64.tar.gz`
  ```sh
  tar xzf FocusPath-0.2.0-x86_64.tar.gz
  ./FocusPath-0.2.0-x86_64/focuspath      # ./install.sh adds a menu entry
  ```
  On GNOME Wayland the welcome tour installs the small tracker extension; log
  out and back in once after that.

Verify any download with its `.sha256` file, e.g.
`sha256sum -c focuspath_0.2.0_amd64.deb.sha256`
(on Windows: `Get-FileHash FocusPath-0.2.0-windows-x64-setup.exe`).

## Privacy

FocusPath does not collect any data: no network code, no accounts, no
analytics, no update checks, on every platform. What it records while a
session runs stays on your computer. Details in [PRIVACY.md](https://github.com/alihaydarsucu/FocusPath/blob/main/PRIVACY.md).

See [CHANGELOG.md](https://github.com/alihaydarsucu/FocusPath/blob/main/CHANGELOG.md) for everything in this release.
