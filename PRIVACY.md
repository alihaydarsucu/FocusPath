# Privacy

**FocusPath does not collect any data.** It has no servers, no accounts, no analytics, no crash reporting and no update checks. Everything it records stays on your computer, and only you can see it.

*Türkçesi aşağıda.*

## What FocusPath records, and when

Only while a focus session is running, FocusPath notes which app has focus:

| Field | Example |
| --- | --- |
| App name and id | `Firefox`, `firefox.desktop` |
| Window class | `firefox` |
| Window title | `main.cpp — FocusPath` |
| How long it had focus | `90000` ms, ended at a timestamp |

It does not record keystrokes, screenshots, screen contents, clipboard, files, browsing history or anything outside a running session.

## Where it is kept

- The FocusPath data folder, shown in **About**: `~/.local/share/FocusPath/` on Linux, `%LOCALAPPDATA%\FocusPath\` on Windows, `~/Library/Application Support/FocusPath/` on macOS. It holds:
  - `workflows/`: your sessions and templates,
  - `logs/`: one focus log per session,
  - `results/`: report images you export.
- Settings: the chosen language and whether you finished the welcome tour, in `~/.config/FocusPath/FocusPath.conf` on Linux, the registry key `HKEY_CURRENT_USER\Software\FocusPath` on Windows and the FocusPath file in `~/Library/Preferences/` on macOS.

The data files are plain JSON and text. Delete them (and the settings) and FocusPath forgets everything.

## Nothing leaves your computer

- **No network code.** FocusPath does not open network connections. You can check the source: there is no use of `QNetwork`, sockets or HTTP clients.
- **Links you click** (Website in About) open in your browser; FocusPath itself sends nothing.
- **The GNOME tracker extension** (GNOME Wayland only) reports the focused app and window title to FocusPath over your local session D-Bus, and nowhere else. Its source is in [`extras/gnome-shell`](extras/gnome-shell).
- **The KWin script** (KDE Plasma on Wayland only) is loaded into KWin while FocusPath runs and unloaded when it quits. It sends the focused window's app id, class and title to FocusPath over your local session D-Bus, and nowhere else; FocusPath ignores such calls from anyone but KWin. Its source is in [`src/core/KWinFocusSource.cpp`](src/core/KWinFocusSource.cpp).
- **Hyprland, Sway and other wlroots-style compositors** are asked directly over the local Wayland connection; nothing is installed.
- **macOS Accessibility permission** is optional. With it, FocusPath reads the title of the focused window during a session; without it, only the name of the app in front. It reads nothing else through that permission.
- **Windows** focus is read with the standard `GetForegroundWindow` API; nothing is injected into other programs.
- **AppImage updates:** the AppImage contains update information for tools like AppImageUpdate, but FocusPath never checks for updates on its own.

If you find anything that contradicts this page, please [open an issue](https://github.com/alihaydarsucu/FocusPath/issues).

---

## Gizlilik (Türkçe)

**FocusPath hiçbir veri toplamaz.** Sunucusu, hesabı, analitiği, çökme raporlaması ya da güncelleme denetimi yoktur. Kaydettiği her şey bilgisayarınızda kalır ve yalnızca siz görebilirsiniz.

- **Ne kaydeder:** Yalnızca bir odak oturumu sürerken odaktaki uygulamanın adını, kimliğini, pencere sınıfını, pencere başlığını ve ne kadar süre odakta kaldığını. Tuş vuruşu, ekran görüntüsü, ekran içeriği, pano, dosya ya da tarama geçmişi kaydetmez.
- **Nerede tutar:** Veriler Linux'ta `~/.local/share/FocusPath/`, Windows'ta `%LOCALAPPDATA%\FocusPath\`, macOS'ta `~/Library/Application Support/FocusPath/` klasöründe (Hakkında penceresinde gösterilir). Ayarlar Linux'ta `~/.config/FocusPath/FocusPath.conf`, Windows'ta `HKEY_CURRENT_USER\Software\FocusPath` kayıt defteri anahtarı, macOS'ta `~/Library/Preferences/` içindeki FocusPath dosyasıdır. Bunları silerseniz FocusPath her şeyi unutur.
- **macOS Erişilebilirlik izni** isteğe bağlıdır: verilirse oturum sırasında yalnızca odaktaki pencerenin başlığı okunur, verilmezse yalnızca öndeki uygulamanın adı.
- **Hiçbir şey bilgisayardan çıkmaz:** FocusPath ağ bağlantısı açmaz. Hakkında'daki Web sitesi bağlantısı tarayıcınızda açılır. GNOME eklentisi ve KDE Plasma'da FocusPath açıkken KWin'e yüklenen küçük betik, odaktaki uygulamayı yalnızca yerel oturum D-Bus'ı üzerinden FocusPath'e bildirir; betik FocusPath kapanınca kaldırılır. AppImage kendi kendine güncelleme denetimi yapmaz.

Bu sayfayla çelişen bir şey görürseniz lütfen [bir issue açın](https://github.com/alihaydarsucu/FocusPath/issues).
