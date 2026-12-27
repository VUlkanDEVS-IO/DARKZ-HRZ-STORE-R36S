#!/bin/sh
# DARKZ HRZ STORE — native SDL2 frontend / R36S Build 008
PORT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
APP_DIR="$PORT_DIR/darkz-hrz-store"
LOG_HOME="$HOME"
[ -n "$LOG_HOME" ] || LOG_HOME="/home/ark"
LOG_DIR="$LOG_HOME/.config/darkz-hrz-store"
mkdir -p "$LOG_DIR" 2>/dev/null || true

if [ "$1" != "--darkz-vt" ] && { [ ! -t 0 ] || [ ! -t 1 ]; }; then
  PREVIOUS_VT="$(cat /sys/class/tty/tty0/active 2>/dev/null | sed 's/tty//')"
  if command -v openvt >/dev/null 2>&1 && command -v runuser >/dev/null 2>&1 && sudo -n true 2>/dev/null; then
    echo "$(date 2>/dev/null) launching SDL2 on VT2; previous VT=$PREVIOUS_VT" >> "$LOG_DIR/launcher.log"
    sudo -n openvt -f -s -w -c 2 -- /bin/sh -c 'exec </dev/tty2 >/dev/tty2 2>&1; exec runuser -u ark -- env HOME=/home/ark USER=ark LOGNAME=ark /bin/sh "$1" --darkz-vt' sh "$0"
    STATUS=$?
    if [ -n "$PREVIOUS_VT" ] && command -v chvt >/dev/null 2>&1; then
      sudo -n chvt "$PREVIOUS_VT" >/dev/null 2>&1 || true
    fi
    echo "$(date 2>/dev/null) SDL2 exit status=$STATUS" >> "$LOG_DIR/launcher.log"
    exit "$STATUS"
  fi
  echo "$(date 2>/dev/null) ERROR: sudo/openvt/runuser unavailable" >> "$LOG_DIR/launcher.log"
  exit 1
fi

export TERM=linux
export PYTHONUNBUFFERED=1
export SDL_RENDER_SCALE_QUALITY=1
export SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1
[ -n "$SDL_VIDEODRIVER" ] || export SDL_VIDEODRIVER=kmsdrm
[ -n "$LANG" ] || export LANG=en_US.UTF-8
[ -n "$LC_ALL" ] || export LC_ALL=en_US.UTF-8

if [ ! -f "$APP_DIR/darkz_sdl.py" ] || [ ! -f "$APP_DIR/ui/manifest.json" ]; then
  echo "DARKZ HRZ STORE SDL: required interface files are missing."
  sleep 5
  exit 1
fi

cd "$APP_DIR" || exit 1
exec python3 "$APP_DIR/darkz_sdl.py" >> "$LOG_DIR/sdl.log" 2>&1
