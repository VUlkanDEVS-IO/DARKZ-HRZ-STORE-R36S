#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
NATIVE="$ROOT/native"
BUILD="${DARKZ_BUILD_DIR:-$NATIVE/build}"
DIST="$NATIVE/dist"
STAGE="$DIST/DARKZ-HRZ-STORE"
SOURCE_APP="$ROOT/src/darkz-hrz-store"
cmake -S "$NATIVE" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD" --parallel 2
BIN="$BUILD/darkz-hrz-store"
if ! command -v file >/dev/null 2>&1; then echo "ERRO: o comando file é necessário para validar a arquitetura."; exit 1; fi
MACHINE="$(file "$BIN")"
case "$MACHINE" in
  *"ARM aarch64"*|*"ARM64"*) ;;
  *) echo "ERRO: o executável não é ARM64: $MACHINE"; exit 2 ;;
esac
rm -rf "$STAGE"
APP="$STAGE/darkz-hrz-store"
mkdir -p "$APP/scripts" "$APP/data" "$DIST"
cp "$BIN" "$APP/darkz-hrz-store"
cp -R "$SOURCE_APP/assets" "$APP/assets"
cp -R "$SOURCE_APP/ui" "$APP/ui"
cp "$NATIVE/data/"*.json "$APP/data/"
cp "$NATIVE/scripts/usb-wifi.sh" "$APP/scripts/"
cp "$SOURCE_APP/config.sh" "$APP/config.sh"
cat > "$STAGE/DARKZ HRZ STORE.sh" <<'LAUNCH'
#!/bin/sh
PORT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
APP_DIR="$PORT_DIR/darkz-hrz-store"
LOG_HOME="${HOME:-/home/ark}"
LOG_DIR="$LOG_HOME/.config/darkz-hrz-store-cpp"
mkdir -p "$LOG_DIR" 2>/dev/null || true
if [ "${1:-}" != "--darkz-vt" ] && { [ ! -t 0 ] || [ ! -t 1 ]; }; then
  PREVIOUS_VT="$(cat /sys/class/tty/tty0/active 2>/dev/null | sed 's/tty//')"
  if command -v openvt >/dev/null 2>&1 && command -v runuser >/dev/null 2>&1 && command -v sudo >/dev/null 2>&1 && sudo -n true 2>/dev/null; then
    echo "$(date 2>/dev/null) launching native SDL2 frontend on VT2" >> "$LOG_DIR/launcher.log"
    sudo -n openvt -f -s -w -c 2 -- /bin/sh -c 'exec </dev/tty2 >/dev/tty2 2>&1; exec runuser -u ark -- env HOME=/home/ark USER=ark LOGNAME=ark /bin/sh "$1" --darkz-vt' sh "$0"
    STATUS=$?
    if [ -n "$PREVIOUS_VT" ] && command -v chvt >/dev/null 2>&1; then sudo -n chvt "$PREVIOUS_VT" >/dev/null 2>&1 || true; fi
    echo "$(date 2>/dev/null) SDL2 exit status=$STATUS" >> "$LOG_DIR/launcher.log"
    exit "$STATUS"
  fi
  echo "$(date 2>/dev/null) ERROR: no openvt/runuser/sudo access" >> "$LOG_DIR/launcher.log"
  exit 1
fi
export TERM=linux
export SDL_RENDER_SCALE_QUALITY=1
export SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1
[ -n "$SDL_VIDEODRIVER" ] || export SDL_VIDEODRIVER=kmsdrm
[ -n "$LANG" ] || export LANG=pt_BR.UTF-8
[ -n "$LC_ALL" ] || export LC_ALL=pt_BR.UTF-8
if [ ! -x "$APP_DIR/darkz-hrz-store" ] || [ ! -f "$APP_DIR/ui/manifest.json" ] || [ ! -f "$APP_DIR/assets/darkz-mark.png" ]; then
  echo "DARKZ HRZ STORE: arquivos do port nativo ausentes." >> "$LOG_DIR/launcher.log"
  exit 1
fi
cd "$APP_DIR" || exit 1
exec "$APP_DIR/darkz-hrz-store" >> "$LOG_DIR/runtime.log" 2>&1
LAUNCH
cat > "$STAGE/INSTALL TO PORTS.sh" <<'INSTALL'
#!/bin/sh
set -eu
HERE="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
DEST=/roms/ports
[ -d "$HERE/darkz-hrz-store" ] || { echo "Pasta do port não encontrada."; exit 1; }
[ -f "$HERE/DARKZ HRZ STORE.sh" ] || { echo "Launcher não encontrado."; exit 1; }
[ -d /roms ] || { echo "Partição /roms não encontrada; nada foi alterado."; exit 1; }
mkdir -p "$DEST"
rm -rf "$DEST/darkz-hrz-store"
rm -f "$DEST/DARKZ HRZ STORE.sh"
cp -a "$HERE/darkz-hrz-store" "$DEST/"
cp -a "$HERE/DARKZ HRZ STORE.sh" "$DEST/"
chmod +x "$DEST/DARKZ HRZ STORE.sh" "$DEST/darkz-hrz-store/darkz-hrz-store"
echo "DARKZ HRZ STORE substituído em $DEST. Nenhum backup foi criado; os outros ports foram preservados."
INSTALL

chmod +x "$STAGE/DARKZ HRZ STORE.sh" "$STAGE/INSTALL TO PORTS.sh" "$APP/darkz-hrz-store" "$APP/scripts/usb-wifi.sh"
sh -n "$STAGE/DARKZ HRZ STORE.sh" "$STAGE/INSTALL TO PORTS.sh"
cd "$DIST"
rm -f DARKZ-HRZ-STORE-R36S-CPP-BUILD002.zip DARKZ-HRZ-STORE-R36S-CPP-BUILD002.sha256
zip -qr DARKZ-HRZ-STORE-R36S-CPP-BUILD002.zip DARKZ-HRZ-STORE
sha256sum DARKZ-HRZ-STORE-R36S-CPP-BUILD002.zip > DARKZ-HRZ-STORE-R36S-CPP-BUILD002.sha256
echo "ARM64 package created: $DIST/DARKZ-HRZ-STORE-R36S-CPP-BUILD002.zip"
