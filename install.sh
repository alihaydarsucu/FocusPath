#!/bin/sh
# Installs the latest FocusPath release on any x86_64 Linux distribution.
# On Debian, Ubuntu, Pardus and other apt systems it installs the .deb;
# elsewhere (or with --user) it unpacks the tar.gz into ~/.local/opt/FocusPath
# and adds it to your applications menu, without root.
# Run it again to update; uninstall.sh removes it.
#
#   sh install.sh                  latest release
#   sh install.sh --user           tar.gz in your home folder, no sudo
#   sh install.sh --version 0.2.0  a given release
#
# Without downloading:
#   curl -fsSL https://raw.githubusercontent.com/alihaydarsucu/FocusPath/main/install.sh | sh
set -eu

REPO=alihaydarsucu/FocusPath
USER_MODE=0 VERSION=
while [ $# -gt 0 ]; do
    case "$1" in
        --user) USER_MODE=1 ;;
        --version) [ $# -ge 2 ] || { echo "--version needs a value" >&2; exit 64; }
                   VERSION=${2#v}; shift ;;
        -h|--help) sed -n '2,13p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "Unknown option: $1 (see --help)" >&2; exit 64 ;;
    esac
    shift
done

die() { echo "$*" >&2; exit 1; }

[ "$(uname -s)" = Linux ] && [ "$(uname -m)" = x86_64 ] ||
    die "FocusPath releases are built for x86_64 Linux only. Build it from source instead: https://github.com/$REPO#build-from-source"
command -v sha256sum >/dev/null 2>&1 || die "sha256sum is needed to check the download."

if command -v curl >/dev/null 2>&1; then
    fetch() { curl -fL --progress-bar -o "$2" "$1"; }
    latest_url() { curl -fsSLI -o /dev/null -w '%{url_effective}' "$1"; }
elif command -v wget >/dev/null 2>&1; then
    fetch() { wget -q --show-progress -O "$2" "$1"; }
    latest_url() { wget -S --spider "$1" 2>&1 | sed -n 's/^ *[Ll]ocation: //p' | tail -n 1; }
else
    die "curl or wget is needed to download FocusPath."
fi

as_root() {
    if [ "$(id -u)" = 0 ]; then "$@"
    elif command -v sudo >/dev/null 2>&1; then sudo "$@"
    elif command -v doas >/dev/null 2>&1; then doas "$@"
    else return 127
    fi
}

if [ -z "$VERSION" ]; then
    # .../releases/latest redirects to .../releases/tag/v<version>; no API rate limit.
    tag=$(latest_url "https://github.com/$REPO/releases/latest" | tr -d '\r' | sed -n 's|.*/tag/||p')
    VERSION=${tag#v}
    [ -n "$VERSION" ] || die "Could not find the latest release. Pass one with --version, e.g. --version 0.2.0."
fi
BASE="https://github.com/$REPO/releases/download/v$VERSION"

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT INT TERM
chmod 755 "$TMP" # apt reads the .deb as its own unprivileged user

# get <file>: download it and its .sha256 into $TMP and check it.
get() {
    echo "Downloading $1"
    fetch "$BASE/$1" "$TMP/$1" || die "Download failed: $BASE/$1"
    fetch "$BASE/$1.sha256" "$TMP/$1.sha256" 2>/dev/null || die "Download failed: $BASE/$1.sha256"
    (cd "$TMP" && sha256sum -c --quiet "$1.sha256") || die "Checksum mismatch for $1; nothing was installed."
    chmod 644 "$TMP/$1"
}

if [ "$USER_MODE" = 0 ] && command -v apt-get >/dev/null 2>&1 && command -v dpkg >/dev/null 2>&1; then
    deb="focuspath_${VERSION}_amd64.deb"
    get "$deb"
    rc=0
    as_root apt-get install -y "$TMP/$deb" || rc=$?
    if [ "$rc" = 0 ]; then
        echo "FocusPath $VERSION is installed. Start it from your applications menu or with: focuspath"
        exit 0
    fi
    [ "$rc" = 127 ] || die "apt could not install FocusPath."
    echo "No sudo or doas here; installing into your home folder instead."
fi

[ "$(id -u)" != 0 ] || die "Run this as your normal user (not root or sudo) to install into your home folder, or use a system with apt."

name="FocusPath-$VERSION-x86_64"
get "$name.tar.gz"
tar -xzf "$TMP/$name.tar.gz" -C "$TMP"
[ -x "$TMP/$name/focuspath" ] || die "Unexpected archive layout in $name.tar.gz."

DEST="$HOME/.local/opt/FocusPath"
mkdir -p "$(dirname "$DEST")"
rm -rf "$DEST"
mv "$TMP/$name" "$DEST"
"$DEST/install.sh" >/dev/null
echo "FocusPath $VERSION is installed in $DEST and added to your applications menu."
echo "Start it from the menu or with: $DEST/focuspath"
