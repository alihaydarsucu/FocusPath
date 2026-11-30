#!/usr/bin/env sh
# Adds this FocusPath folder to your applications menu (current user only).
#
#   ./install.sh               add the menu entry and icon
#   ./install.sh --uninstall   remove them again
#
# Nothing is copied elsewhere: the menu entry starts FocusPath from this
# folder, so run the script again if you move it.
set -eu

APP_ID=io.github.alihaydarsucu.FocusPath
HERE="$(cd "$(dirname "$0")" && pwd)"
DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
DESKTOP="$DATA/applications/$APP_ID.desktop"
ICON="$DATA/icons/hicolor/scalable/apps/$APP_ID.svg"

if [ "${1:-}" = "--uninstall" ]; then
    rm -f "$DESKTOP" "$ICON"
    echo "Removed FocusPath from the applications menu."
    echo "Your sessions are still in $DATA/FocusPath; delete that folder to remove them too."
    exit 0
fi

mkdir -p "$(dirname "$DESKTOP")" "$(dirname "$ICON")"
cp "$HERE/usr/share/icons/hicolor/scalable/apps/$APP_ID.svg" "$ICON"
sed -e "s|^Exec=.*|Exec=\"$HERE/focuspath\"|" \
    -e "s|^TryExec=.*||" \
    "$HERE/usr/share/applications/$APP_ID.desktop" > "$DESKTOP"
command -v update-desktop-database >/dev/null 2>&1 &&
    update-desktop-database "$DATA/applications" >/dev/null 2>&1 || true
echo "FocusPath is now in your applications menu."
