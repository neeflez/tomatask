#!/bin/sh
# Installs Tomatask for the current user on any 64-bit Linux, without root:
#   curl -fsSL https://raw.githubusercontent.com/neeflez/tomatask/main/install.sh | sh
# Uninstall with: sh install.sh --uninstall
#
# The AppImage is unpacked rather than run as-is, so it needs no FUSE and
# starts faster.
set -eu

REPO="neeflez/tomatask"
DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
APP="$DATA/tomatask/app"
BIN="$HOME/.local/bin"
DESKTOP="$DATA/applications/tomatask.desktop"
ICON="$DATA/icons/hicolor/scalable/apps/tomatask.svg"

if [ "${1:-}" = "--uninstall" ]; then
  rm -rf "$APP" "$BIN/tomatask" "$DESKTOP" "$ICON"
  echo "Tomatask removed. Your tasks are still in $DATA/tomatask/tasks.json."
  exit 0
fi

if [ "$(uname -s)" != "Linux" ] || [ "$(uname -m)" != "x86_64" ]; then
  echo "This script is for 64-bit Linux. See https://github.com/$REPO#install for other systems." >&2
  exit 1
fi

fetch() {
  if command -v curl >/dev/null 2>&1; then curl -fL --progress-bar "$1" -o "$2"
  else wget -q --show-progress "$1" -O "$2"; fi
}

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "Downloading Tomatask..."
fetch "https://github.com/$REPO/releases/latest/download/Tomatask-x86_64.AppImage" "$TMP/Tomatask.AppImage"
chmod +x "$TMP/Tomatask.AppImage"
(cd "$TMP" && ./Tomatask.AppImage --appimage-extract >/dev/null)

rm -rf "$APP"
mkdir -p "$(dirname "$APP")" "$BIN" "$(dirname "$DESKTOP")" "$(dirname "$ICON")"
mv "$TMP/squashfs-root" "$APP"
ln -sf "$APP/AppRun" "$BIN/tomatask"
cp "$APP/usr/share/icons/hicolor/scalable/apps/tomatask.svg" "$ICON"
sed "s|^Exec=.*|Exec=$BIN/tomatask|" "$APP/usr/share/applications/tomatask.desktop" > "$DESKTOP"
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$(dirname "$DESKTOP")" >/dev/null 2>&1 || true

echo "Tomatask is installed. Open it from your app launcher, or run: tomatask"
case ":$PATH:" in *":$BIN:"*) ;; *) echo "Note: $BIN is not on your PATH, so use the launcher or the full path." ;; esac
