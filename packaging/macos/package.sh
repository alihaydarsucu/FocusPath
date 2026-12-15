#!/usr/bin/env bash
# Packages a macOS build of FocusPath into dist/FocusPath-<version>-macos.dmg
# (with a .sha256 file).
#
#   packaging/macos/package.sh build
#
# Needs macdeployqt (from the Qt used for the build) on PATH. The app is
# signed ad hoc, not with a Developer ID, so on first launch macOS asks the
# user to confirm (see README).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="${1:-build}"
VERSION="$(sed -n 's/^project(focuspath VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
DIST="$ROOT/dist"
APP="$DIST/FocusPath.app"

rm -rf "$DIST"
mkdir -p "$DIST"
cp -R "$BUILD/FocusPath.app" "$APP"

macdeployqt "$APP" -verbose=1

# Qt's own strings (OK, Cancel, ...) in Turkish; Language.cpp looks here.
QT_TRANSLATIONS="$(qtpaths --query QT_INSTALL_TRANSLATIONS 2>/dev/null || qmake -query QT_INSTALL_TRANSLATIONS)"
mkdir -p "$APP/Contents/Resources/translations"
cp "$QT_TRANSLATIONS"/qtbase_tr.qm "$APP/Contents/Resources/translations/" 2>/dev/null || true
cp "$ROOT/PRIVACY.md" "$ROOT/LICENSE" "$APP/Contents/Resources/"

# macdeployqt rewrites the binaries, so sign the whole bundle again (ad hoc).
codesign --force --deep --sign - "$APP"
codesign --verify --deep --strict "$APP"

STAGE="$DIST/dmg"
mkdir -p "$STAGE"
cp -R "$APP" "$STAGE/"
ln -s /Applications "$STAGE/Applications"
DMG="$DIST/FocusPath-$VERSION-macos.dmg"
# hdiutil sometimes fails with "Resource busy" on CI machines; try again.
for attempt in 1 2 3 4 5; do
    hdiutil create -volname "FocusPath $VERSION" -srcfolder "$STAGE" -ov -format UDZO "$DMG" && break
    [ "$attempt" -lt 5 ] || exit 1
    sleep 5
done
rm -rf "$STAGE"
(cd "$DIST" && shasum -a 256 "$(basename "$DMG")" > "$(basename "$DMG").sha256")
echo "Built $DMG"
