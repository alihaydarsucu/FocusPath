#!/usr/bin/env bash
# Builds focuspath_<version>_amd64.deb with CPack.
#
#   packaging/build-deb.sh            # output in build-deb/
#
# Needs: cmake, a C++17 compiler, Qt 6 (base, svg, tools), libx11-dev and
# dpkg-dev (for dpkg-shlibdeps). Build on the oldest release you support
# (CI uses Debian 12): the package installs there and on newer releases.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${BUILD_DIR:-$ROOT/build-deb}"

cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
      -DFOCUSPATH_BUILD_CHECKS=OFF
cmake --build "$BUILD" --parallel
(cd "$BUILD" && cpack -G DEB)

DEB="$(ls "$BUILD"/focuspath_*_amd64.deb)"
(cd "$BUILD" && sha256sum "$(basename "$DEB")" > "$(basename "$DEB").sha256")
echo "Built $DEB"
