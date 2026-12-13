#!/bin/sh
# Installs Planer for the current user on any 64-bit Linux, without root:
#   curl -fsSL https://raw.githubusercontent.com/neeflez/planer/main/install.sh | sh
# Uninstall with: sh install.sh --uninstall
#
# The AppImage is unpacked rather than run as-is, so it needs no FUSE and
# starts faster.
set -eu

REPO="neeflez/planer"
DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
APP="$DATA/planer/app"
BIN="$HOME/.local/bin"
DESKTOP="$DATA/applications/planer.desktop"
ICON="$DATA/icons/hicolor/scalable/apps/planer.svg"

if [ "${1:-}" = "--uninstall" ]; then
  rm -rf "$APP" "$BIN/planer" "$DESKTOP" "$ICON"
  echo "Planer removed. Your tasks are still in $DATA/planer/tasks.json."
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

echo "Downloading Planer..."
fetch "https://github.com/$REPO/releases/latest/download/Planer-x86_64.AppImage" "$TMP/Planer.AppImage"
chmod +x "$TMP/Planer.AppImage"
(cd "$TMP" && ./Planer.AppImage --appimage-extract >/dev/null)

rm -rf "$APP"
mkdir -p "$(dirname "$APP")" "$BIN" "$(dirname "$DESKTOP")" "$(dirname "$ICON")"
mv "$TMP/squashfs-root" "$APP"
ln -sf "$APP/AppRun" "$BIN/planer"
cp "$APP/usr/share/icons/hicolor/scalable/apps/planer.svg" "$ICON"
sed "s|^Exec=.*|Exec=$BIN/planer|" "$APP/usr/share/applications/planer.desktop" > "$DESKTOP"
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$(dirname "$DESKTOP")" >/dev/null 2>&1 || true

echo "Planer is installed. Open it from your app launcher, or run: planer"
case ":$PATH:" in *":$BIN:"*) ;; *) echo "Note: $BIN is not on your PATH, so use the launcher or the full path." ;; esac
