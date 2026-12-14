#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
cli=${ARDUINO_CLI:-/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli}
mode=${1:-screen}
case "$mode" in
  screen) flag=1 ;;
  headless) flag=0 ;;
  *) echo 'Usage: scripts/build.sh [screen|headless]' >&2; exit 1 ;;
esac
"$cli" compile --fqbn arduino:renesas_uno:unor4wifi --libraries libraries \
  --build-property "compiler.cpp.extra_flags=-DARDUNODES_SCREEN=$flag" \
  --build-path "build/$mode" firmware/Ardunodes
