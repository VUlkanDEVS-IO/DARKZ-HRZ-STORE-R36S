#!/bin/sh
set -eu
[ "$(id -u)" -eq 0 ] || { echo "Execute como root no R36S."; exit 1; }
SRC="$(CDPATH= cd -- "$(dirname -- "$0")/../dist/DARKZ-HRZ-STORE" && pwd)"
DEST=/roms/ports
mkdir -p "$DEST"
STAMP="$(date +%Y%m%d-%H%M%S)"
[ ! -e "$DEST/DARKZ HRZ STORE.sh" ] || cp -a "$DEST/DARKZ HRZ STORE.sh" "$DEST/DARKZ HRZ STORE.sh.backup-$STAMP"
[ ! -d "$DEST/darkz-hrz-store" ] || mv "$DEST/darkz-hrz-store" "$DEST/darkz-hrz-store.backup-$STAMP"
cp -a "$SRC/darkz-hrz-store" "$DEST/"
cp -a "$SRC/DARKZ HRZ STORE.sh" "$DEST/"
chmod +x "$DEST/DARKZ HRZ STORE.sh" "$DEST/darkz-hrz-store/darkz-hrz-store"
echo "Instalado em $DEST; backup preservado."
