#!/bin/sh
set -eu
[ -d /roms ] || { echo "Partição /roms não encontrada; nada foi alterado."; exit 1; }
SRC="$(CDPATH= cd -- "$(dirname -- "$0")/../dist/DARKZ-HRZ-STORE" && pwd)"
DEST=/roms/ports
[ -d "$SRC/darkz-hrz-store" ] || { echo "Pacote fonte ausente."; exit 1; }
[ -f "$SRC/DARKZ HRZ STORE.sh" ] || { echo "Launcher fonte ausente."; exit 1; }
mkdir -p "$DEST"
rm -rf "$DEST/darkz-hrz-store"
rm -f "$DEST/DARKZ HRZ STORE.sh"
cp -a "$SRC/darkz-hrz-store" "$DEST/"
cp -a "$SRC/DARKZ HRZ STORE.sh" "$DEST/"
chmod +x "$DEST/DARKZ HRZ STORE.sh" "$DEST/darkz-hrz-store/darkz-hrz-store"
echo "DARKZ HRZ STORE substituído em $DEST; nenhum backup criado; outros ports preservados."
