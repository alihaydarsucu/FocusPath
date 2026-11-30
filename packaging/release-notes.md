First public release of FocusPath, in English and Turkish.

## Download

Pick one (all x86_64 Linux, glibc 2.36 or newer: Debian 12, Pardus 23,
Ubuntu 23.04, Fedora 37 and later):

- **AppImage**, any distribution: `FocusPath-0.1.0-x86_64.AppImage`
  ```sh
  chmod +x FocusPath-0.1.0-x86_64.AppImage
  ./FocusPath-0.1.0-x86_64.AppImage
  ```
- **.deb**, Debian / Ubuntu / Pardus: `focuspath_0.1.0_amd64.deb`
  ```sh
  sudo apt install ./focuspath_0.1.0_amd64.deb
  ```
- **tar.gz**, a plain folder with no install: `FocusPath-0.1.0-x86_64.tar.gz`
  ```sh
  tar xzf FocusPath-0.1.0-x86_64.tar.gz
  ./FocusPath-0.1.0-x86_64/focuspath      # ./install.sh adds a menu entry
  ```

Verify a download with its `.sha256` file, e.g.
`sha256sum -c focuspath_0.1.0_amd64.deb.sha256`.

The welcome tour asks for the language first, checks that window tracking
works and, for the AppImage, offers to add FocusPath to your applications
menu. On GNOME Wayland it installs the small tracker extension; log out and
back in once after that.

## Privacy

FocusPath does not collect any data: no network code, no accounts, no
analytics, no update checks. What it records while a session runs stays on
your computer. Details in [PRIVACY.md](https://github.com/alihaydarsucu/FocusPath/blob/main/PRIVACY.md).

See [CHANGELOG.md](https://github.com/alihaydarsucu/FocusPath/blob/main/CHANGELOG.md) for everything in this release.
