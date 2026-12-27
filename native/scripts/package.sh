#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
NATIVE="$ROOT/native"
BUILD="$NATIVE/build"
STAGE="$NATIVE/dist/DARKZ-HRZ-STORE"
cmake -S "$NATIVE" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD" -j2
rm -rf "$STAGE"
mkdir -p "$STAGE/darkz-hrz-store/scripts" "$STAGE/darkz-hrz-store/data"
cp "$BUILD/darkz-hrz-store" "$STAGE/darkz-hrz-store/"
cp -R "$ROOT/assets" "$STAGE/darkz-hrz-store/"
cp "$NATIVE/data/"*.json "$STAGE/darkz-hrz-store/data/"
cp "$NATIVE/scripts/usb-wifi.sh" "$STAGE/darkz-hrz-store/scripts/"
cat > "$STAGE/DARKZ HRZ STORE.sh" <<'LAUNCH'
#!/bin/sh
PORT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
APP="$PORT_DIR/darkz-hrz-store"
HOME_DIR="${HOME:-/home/ark}"
LOG_DIR="$HOME_DIR/.config/darkz-hrz-store-cpp"
mkdir -p "$LOG_DIR" 2>/dev/null || true

if [ "${1:-}" != "--darkz-vt" ] && { [ ! -t 0 ] || [ ! -t 1 ]; }; then
  PREVIOUS_VT="$(cat /sys/class/tty/tty0/active 2>/dev/null | sed 's/tty//')"
  if command -v openvt >/dev/null 2>&1 && command -v runuser >/dev/null 2>&1 && command -v sudo >/dev/null 2>&1 && sudo -n true 2>/dev/null; then
    sudo -n openvt -f -s -w -c 2 -- /bin/sh -c 'exec </dev/tty2 >/dev/tty2 2>&1; exec runuser -u ark -- env HOME=/home/ark USER=ark LOGNAME=ark /bin/sh "$1" --darkz-vt' sh "$0"
    STATUS=$?
    if [ -n "$PREVIOUS_VT" ] && command -v chvt >/dev/null 2>&1; then sudo -n chvt "$PREVIOUS_VT" >/dev/null 2>&1 || true; fi
    exit "$STATUS"
  fi
fi

export TERM=linux
export PYTHONUNBUFFERED=1
export SDL_RENDER_SCALE_QUALITY=1
export SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1
[ -n "${SDL_VIDEODRIVER:-}" ] || export SDL_VIDEODRIVER=kmsdrm
[ -n "${LANG:-}" ] || export LANG=pt_BR.UTF-8
cd "$APP" || exit 1
exec "$APP/darkz-hrz-store" >> "$LOG_DIR/runtime.log" 2>&1
LAUNCH
chmod +x "$STAGE/DARKZ HRZ STORE.sh" "$STAGE/darkz-hrz-store/darkz-hrz-store" "$STAGE/darkz-hrz-store/scripts/usb-wifi.sh"
mkdir -p "$NATIVE/dist"
cd "$NATIVE/dist"
zip -qr DARKZ-HRZ-STORE-R36S-CPP-BUILD001.zip DARKZ-HRZ-STORE
sha256sum DARKZ-HRZ-STORE-R36S-CPP-BUILD001.zip > DARKZ-HRZ-STORE-R36S-CPP-BUILD001.sha256
echo "ZIP criado: $NATIVE/dist/DARKZ-HRZ-STORE-R36S-CPP-BUILD001.zip"
