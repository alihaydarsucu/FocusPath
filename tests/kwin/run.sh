#!/bin/bash
# Checks the KDE Plasma backend without KDE: a fake org.kde.KWin on a private
# session bus loads FocusPath's KWin script, runs it against a mocked
# workspace (harness.js, needs node) and replays its Focus() calls, plus one
# from another client that FocusPath must ignore.
#
#   tests/kwin/run.sh <build dir> [6|5]
set -euo pipefail
if [ -z "${DBUS_SESSION_BUS_ADDRESS:-}" ] || [ "${FOCUSPATH_KWIN_TEST_INNER:-}" != 1 ]; then
    FOCUSPATH_KWIN_TEST_INNER=1 exec dbus-run-session -- "$0" "$@"
fi
BUILD=$(realpath "$1"); PLASMA=${2:-6}
HERE=$(dirname "$(realpath "$0")")
python3 -I "$HERE/fake_kwin.py" "$HERE/harness.js" "$PLASMA" &
FAKE=$!
trap 'kill $FAKE 2>/dev/null || true' EXIT
for _ in $(seq 20); do
    gdbus call --session -d org.freedesktop.DBus -o /org/freedesktop/DBus \
        -m org.freedesktop.DBus.NameHasOwner org.kde.KWin 2>/dev/null | grep -q true && break
    timeout 0.2 tail -f /dev/null || true
done
XDG_CURRENT_DESKTOP=KDE XDG_SESSION_TYPE=wayland "$BUILD/focuspath_tracker_check" 5 kitty
