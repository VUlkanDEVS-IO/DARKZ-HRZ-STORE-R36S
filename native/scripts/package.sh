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
mkdir -p "$HOME/.config/darkz-hrz-store-cpp"
export SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1
export SDL_RENDER_SCALE_QUALITY=1
export LANG="${LANG:-pt_BR.UTF-8}"
[ -n "${SDL_VIDEODRIVER:-}" ] || export SDL_VIDEODRIVER=kmsdrm
cd "$APP" || exit 1
exec "$APP/darkz-hrz-store" >> "$HOME/.config/darkz-hrz-store-cpp/runtime.log" 2>&1
LAUNCH
chmod +x "$STAGE/DARKZ HRZ STORE.sh" "$STAGE/darkz-hrz-store/darkz-hrz-store" "$STAGE/darkz-hrz-store/scripts/usb-wifi.sh"
mkdir -p "$NATIVE/dist"
cd "$NATIVE/dist"
zip -qr DARKZ-HRZ-STORE-R36S-CPP-BUILD001.zip DARKZ-HRZ-STORE
sha256sum DARKZ-HRZ-STORE-R36S-CPP-BUILD001.zip > DARKZ-HRZ-STORE-R36S-CPP-BUILD001.sha256
echo "ZIP criado: $NATIVE/dist/DARKZ-HRZ-STORE-R36S-CPP-BUILD001.zip"
