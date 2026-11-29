#!/usr/bin/env bash
# End-to-end check of Wayland tracking without touching your desktop session.
#
# Starts a private, headless GNOME Shell with only the FocusPath Tracker
# extension enabled, opens two windows that GNOME maps to real apps
# (Calculator for 4 s, Text Editor for 7 s), leaves nothing focused for 3.5 s,
# and runs focuspath_tracker_check with Calculator as the allowed app.
#
#   tests/run_headless_check.sh [build-dir]
#
# Expected: ~4 s allowed, ~7 s elsewhere, 1 distraction, away time excluded.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$(cd "${1:-$ROOT/build}" && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

mkdir -p "$WORK/config/glib-2.0/settings" "$WORK/data/gnome-shell/extensions" "$WORK/runtime"
chmod 700 "$WORK/runtime"
cp -r "$ROOT/extras/gnome-shell/focuspath-tracker@focuspath" "$WORK/data/gnome-shell/extensions/"
cat > "$WORK/config/glib-2.0/settings/keyfile" <<'KEY'
[org/gnome/shell]
enabled-extensions=['focuspath-tracker@focuspath']
disable-user-extensions=false
welcome-dialog-last-shown-version='999'
KEY

cat > "$WORK/window.py" <<'PY'
import sys, gi
gi.require_version('Gtk', '3.0')
from gi.repository import Gtk, GLib
app_id, title, secs = sys.argv[1], sys.argv[2], float(sys.argv[3])
GLib.set_prgname(app_id)  # GNOME maps the window to <app_id>.desktop
w = Gtk.Window(title=title); w.set_default_size(400, 300); w.show_all(); w.present()
GLib.timeout_add(int(secs * 1000), Gtk.main_quit); Gtk.main()
PY

cat > "$WORK/inner.sh" <<'INNER'
#!/usr/bin/env bash
set -u
WORK=$1 BUILD=$2
DATA_DIRS="${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
export XDG_CONFIG_HOME=$WORK/config XDG_DATA_HOME=$WORK/data XDG_RUNTIME_DIR=$WORK/runtime GSETTINGS_BACKEND=keyfile
unset DISPLAY WAYLAND_DISPLAY
gnome-shell --headless --wayland --virtual-monitor 1280x800 > "$WORK/shell.log" 2>&1 &
SHELL_PID=$!
SVC=io.github.alihaydarsucu.FocusPath.Tracker
for _ in $(seq 1 40); do
  gdbus introspect --session -d $SVC -o /io/github/alihaydarsucu/FocusPath/Tracker >/dev/null 2>&1 && break
  sleep 0.5
done
export WAYLAND_DISPLAY=wayland-0 XDG_DATA_DIRS="$DATA_DIRS"
# The shell starts in the overview; windows opened then don't get focus.
sleep 1.5
gdbus call --session -d org.gnome.Shell -o /org/gnome/Shell \
  -m org.freedesktop.DBus.Properties.Set org.gnome.Shell OverviewActive '<false>' >/dev/null
sleep 1
XDG_CURRENT_DESKTOP=GNOME XDG_SESSION_TYPE=wayland \
  "$BUILD/focuspath_tracker_check" 15 org.gnome.Calculator.desktop --log "$WORK/session.jsonl" \
  > "$WORK/result.json" &
CHECK_PID=$!
sleep 0.5
python3 -I "$WORK/window.py" org.gnome.Calculator 'Calculator — 2+2' 4
python3 -I "$WORK/window.py" org.gnome.TextEditor 'notes.txt — Text Editor' 7
wait $CHECK_PID; RC=$?
kill $SHELL_PID 2>/dev/null; wait 2>/dev/null
exit $RC
INNER
chmod +x "$WORK/inner.sh"

dbus-run-session -- "$WORK/inner.sh" "$WORK" "$BUILD" 2>/dev/null
python3 - "$WORK/result.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
for e in d["events"]:
    print(f"{e['ms']:>6} ms  {'away' if e['away'] else e['app']!s:<20} {e['title']}")
ok = (3000 < d["allowed_ms"] < 5000 and 6000 < d["elsewhere_ms"] < 8000
      and d["distractions"] == 1)
print(f"allowed {d['allowed_ms']} ms, elsewhere {d['elsewhere_ms']} ms, "
      f"focus {d['focus_percent']:.1f}%, distractions {d['distractions']}")
print("PASS" if ok else "FAIL")
sys.exit(0 if ok else 1)
PY
