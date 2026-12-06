#!/usr/bin/env bash
# Builds FocusPath-<version>-x86_64.AppImage with linuxdeploy, and from the
# same bundle FocusPath-<version>-x86_64.tar.gz for people who prefer a plain
# folder (run ./focuspath, or ./install.sh for a menu entry).
#
#   packaging/build-appimage.sh            # output in build-appimage/
#   BUILD_DIR=/tmp/fp packaging/build-appimage.sh
#
# Needs: cmake, a C++17 compiler, Qt 6 (base, svg, wayland), libx11-dev,
# curl. Build on the oldest distro you want to support (CI uses Ubuntu
# 22.04): the AppImage runs on systems with the same or a newer glibc.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${BUILD_DIR:-$ROOT/build-appimage}"
APPDIR="$BUILD/AppDir"
TOOLS="$BUILD/tools"
APP_ID="io.github.alihaydarsucu.FocusPath"
VERSION="$(sed -n 's/^project(focuspath VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"

cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
      -DFOCUSPATH_BUILD_CHECKS=OFF
cmake --build "$BUILD" --parallel
rm -rf "$APPDIR"
DESTDIR="$APPDIR" cmake --install "$BUILD"

mkdir -p "$TOOLS"
for tool in linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage \
            linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage; do
    file="$TOOLS/$(basename "$tool")"
    [ -x "$file" ] || { curl -fsSL -o "$file" "https://github.com/linuxdeploy/$tool"; chmod +x "$file"; }
done

# Containers and CI runners have no FUSE; the tools can unpack themselves.
export APPIMAGE_EXTRACT_AND_RUN=1
export QMAKE="${QMAKE:-$(command -v qmake6 || command -v qmake)}"
# X11 and native Wayland, plus the Wayland shell integration Qt needs there.
export EXTRA_PLATFORM_PLUGINS="libqwayland-generic.so;libqwayland-egl.so"
export EXTRA_QT_MODULES="waylandcompositor"
export LDAI_OUTPUT="FocusPath-$VERSION-x86_64.AppImage"
export LDAI_UPDATE_INFORMATION="gh-releases-zsync|alihaydarsucu|FocusPath|latest|FocusPath-*x86_64.AppImage.zsync"

# File managers and the AppImage catalog show .DirIcon, which must be a PNG.
# linuxdeploy links the SVG into the AppDir root and leaves no .DirIcon.
ln -sf "usr/share/icons/hicolor/256x256/apps/$APP_ID.png" "$APPDIR/$APP_ID.png"
ln -sf "$APP_ID.png" "$APPDIR/.DirIcon"

cd "$BUILD"
"$TOOLS/linuxdeploy-x86_64.AppImage" \
    --appdir "$APPDIR" \
    --desktop-file "$APPDIR/usr/share/applications/$APP_ID.desktop" \
    --icon-file "$APPDIR/usr/share/icons/hicolor/256x256/apps/$APP_ID.png" \
    --plugin qt \
    --output appimage

sha256sum "$LDAI_OUTPUT" > "$LDAI_OUTPUT.sha256"
echo "Built $BUILD/$LDAI_OUTPUT"

# The AppDir linuxdeploy filled in is self-contained: libraries next to the
# binary, plugins found through qt.conf.
TARDIR="FocusPath-$VERSION-x86_64"
rm -rf "$TARDIR"
mkdir "$TARDIR"
cp -a "$APPDIR/usr" "$TARDIR/"
ln -s usr/bin/focuspath "$TARDIR/focuspath"
cp "$ROOT/packaging/tarball/install.sh" "$ROOT/packaging/tarball/README.txt" "$ROOT/LICENSE" "$TARDIR/"
tar -czf "$TARDIR.tar.gz" --owner=0 --group=0 "$TARDIR"
rm -rf "$TARDIR"
sha256sum "$TARDIR.tar.gz" > "$TARDIR.tar.gz.sha256"
echo "Built $BUILD/$TARDIR.tar.gz"
