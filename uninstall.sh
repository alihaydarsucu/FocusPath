#!/bin/sh
# Removes FocusPath from this computer, however it was installed: the .deb
# (or another distribution package), `sudo cmake --install`, an AppImage or
# tar.gz added to the applications menu, and the GNOME tracker extension.
# Your sessions, templates and settings are kept unless you ask otherwise.
#
#   sh uninstall.sh            ask before each step
#   sh uninstall.sh --yes      remove everything without asking, keep your data
#   sh uninstall.sh --purge    also delete your sessions, templates and settings
#
# Without downloading:
#   curl -fsSL https://raw.githubusercontent.com/alihaydarsucu/FocusPath/main/uninstall.sh | sh
#
# Run it as your normal user; it asks for sudo only for system-wide files.
set -eu

APP_ID=io.github.alihaydarsucu.FocusPath
EXT_UUID=focuspath-tracker@focuspath
YES=0 PURGE=0
for arg in "$@"; do
    case "$arg" in
        -y|--yes) YES=1 ;;
        --purge) PURGE=1 ;;
        -h|--help) sed -n '2,15p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "Unknown option: $arg (see --help)" >&2; exit 64 ;;
    esac
done

# Under sudo, clean the invoking user's home, not root's.
if [ "$(id -u)" = 0 ] && [ -n "${SUDO_USER:-}" ]; then
    HOME=$(getent passwd "$SUDO_USER" | cut -d: -f6)
    unset XDG_DATA_HOME XDG_CONFIG_HOME
fi
DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
CONFIG="${XDG_CONFIG_HOME:-$HOME/.config}"

if [ "$YES" = 0 ] && ! (: </dev/tty) 2>/dev/null; then
    echo "No terminal to ask questions on. Run again with --yes (and --purge to delete your data)." >&2
    exit 1
fi

# ask "question" y|n  (second argument is the answer to an empty reply)
ask() {
    [ "$YES" = 1 ] && return 0
    printf '%s ' "$1" >/dev/tty
    read -r reply </dev/tty || reply=
    case "$reply" in
        [yYeE]*) return 0 ;;
        '') [ "$2" = y ] ;;
        *) return 1 ;;
    esac
}

as_root() {
    if [ "$(id -u)" = 0 ]; then "$@"
    elif command -v sudo >/dev/null 2>&1; then sudo "$@"
    elif command -v doas >/dev/null 2>&1; then doas "$@"
    else echo "Need root for: $* (no sudo or doas found)" >&2; return 1
    fi
}

package_manager() {
    if command -v dpkg-query >/dev/null 2>&1 &&
        dpkg-query -W -f='${Status}' focuspath 2>/dev/null | grep -q 'ok installed'; then echo dpkg
    elif command -v rpm >/dev/null 2>&1 && rpm -q focuspath >/dev/null 2>&1; then echo rpm
    elif command -v pacman >/dev/null 2>&1 && pacman -Q focuspath >/dev/null 2>&1; then echo pacman
    fi
}

found=0

# 1. A running FocusPath would keep logging and could recreate files.
if command -v pgrep >/dev/null 2>&1 && pgrep -x focuspath >/dev/null 2>&1; then
    found=1
    if ask "FocusPath is running. Close it? [Y/n]" y; then
        pkill -x focuspath || true
    fi
fi

# 2. Distribution package.
pm=$(package_manager)
if [ -n "$pm" ]; then
    found=1
    if ask "Remove the installed focuspath package ($pm)? [Y/n]" y; then
        case "$pm" in
            dpkg) if command -v apt-get >/dev/null 2>&1; then as_root apt-get remove -y focuspath
                  else as_root dpkg -r focuspath; fi ;;
            rpm) if command -v dnf >/dev/null 2>&1; then as_root dnf remove -y focuspath
                 elif command -v zypper >/dev/null 2>&1; then as_root zypper --non-interactive remove focuspath
                 else as_root rpm -e focuspath; fi ;;
            pacman) as_root pacman -R --noconfirm focuspath ;;
        esac
    fi
fi

# 3. Files from `sudo cmake --install` (default prefix /usr/local, or /usr).
#    /usr is left alone while a package still owns it.
for prefix in /usr/local /usr; do
    [ "$prefix" = /usr ] && [ -n "$(package_manager)" ] && continue
    files=""
    for f in "$prefix/bin/focuspath" \
             "$prefix/share/applications/$APP_ID.desktop" \
             "$prefix/share/metainfo/$APP_ID.metainfo.xml" \
             "$prefix/share/icons/hicolor/scalable/apps/$APP_ID.svg" \
             "$prefix"/share/icons/hicolor/*x*/apps/"$APP_ID".png; do
        [ -e "$f" ] && files="$files $f"
    done
    [ -z "$files" ] && continue
    found=1
    if ask "Remove FocusPath installed under $prefix? [Y/n]" y; then
        # shellcheck disable=SC2086 # paths contain no spaces
        as_root rm -f $files
        as_root sh -c "command -v update-desktop-database >/dev/null && update-desktop-database -q '$prefix/share/applications'" || true
    fi
done

# 4. Menu entry added by an AppImage (About → Applications menu) or by the
#    tar.gz folder's install.sh. Its Exec line says where that copy lives.
desktop="$DATA/applications/$APP_ID.desktop"
if [ -f "$desktop" ]; then
    found=1
    target=$(sed -n 's/^Exec=//p' "$desktop" | head -n 1 | sed 's/^"\([^"]*\)".*/\1/; s/ .*//')
    if ask "Remove FocusPath from your applications menu? [Y/n]" y; then
        rm -f "$desktop" "$DATA/icons/hicolor/scalable/apps/$APP_ID.svg"
        command -v update-desktop-database >/dev/null 2>&1 &&
            update-desktop-database -q "$DATA/applications" 2>/dev/null || true
    fi
    case "$target" in
        *.AppImage|*.appimage)
            if [ -f "$target" ] && ask "Delete the AppImage $target? [Y/n]" y; then
                rm -f "$target" "$target.zs-old"
            fi ;;
        */focuspath)
            dir=$(dirname "$target")
            # Only a folder that looks like the unpacked tar.gz.
            if [ -f "$dir/install.sh" ] && [ -d "$dir/usr" ] && ask "Delete the FocusPath folder $dir? [Y/n]" y; then
                rm -rf "$dir"
            fi ;;
    esac
fi

# 5. GNOME tracker extension.
ext="$DATA/gnome-shell/extensions/$EXT_UUID"
if [ -d "$ext" ]; then
    found=1
    if ask "Remove the FocusPath Tracker GNOME extension? [Y/n]" y; then
        gnome-extensions uninstall "$EXT_UUID" 2>/dev/null || rm -rf "$ext"
    fi
fi

# 6. Your data: kept unless asked.
data_dirs=""
for d in "$DATA/FocusPath" "$CONFIG/FocusPath"; do
    [ -d "$d" ] && data_dirs="$data_dirs $d"
done
if [ -n "$data_dirs" ]; then
    if [ "$PURGE" = 1 ] || { [ "$YES" = 0 ] && ask "Also delete your sessions, templates and settings ($data_dirs )? [y/N]" n; }; then
        rm -rf "$DATA/FocusPath" "$CONFIG/FocusPath" # quoted: $HOME may contain spaces
        echo "Deleted your FocusPath data."
    else
        echo "Kept your sessions and settings in:$data_dirs"
    fi
fi

if [ "$found" = 0 ]; then
    echo "FocusPath is not installed here. (An AppImage you never added to the menu is just a file: delete it.)"
else
    echo "Done. On KDE Plasma there is nothing else to remove: FocusPath never installs its KWin script."
fi
