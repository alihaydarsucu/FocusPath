#!/usr/bin/env bash
# Installs the FocusPath Tracker GNOME Shell extension for the current user.
# On Wayland, GNOME Shell only loads newly installed extensions after you
# log out and back in.
set -euo pipefail
UUID="focuspath-tracker@focuspath"
SRC="$(cd "$(dirname "$0")" && pwd)/$UUID"
DEST="${XDG_DATA_HOME:-$HOME/.local/share}/gnome-shell/extensions/$UUID"
mkdir -p "$DEST"
cp "$SRC/metadata.json" "$SRC/extension.js" "$DEST/"
if gnome-extensions enable "$UUID" 2>/dev/null; then
  echo "Enabled $UUID."
else
  # Shell has not scanned the new extension yet: pre-enable it for next login.
  current="$(gsettings get org.gnome.shell enabled-extensions)"
  if [[ "$current" != *"'$UUID'"* ]]; then
    if [[ "$current" == "@as []" || "$current" == "[]" ]]; then
      gsettings set org.gnome.shell enabled-extensions "['$UUID']"
    else
      gsettings set org.gnome.shell enabled-extensions "${current%]*}, '$UUID']"
    fi
  fi
  echo "Installed $UUID. Log out and back in once to activate it."
fi
