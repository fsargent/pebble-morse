#!/usr/bin/env bash
# Capture one PNG per target platform using the Pebble emulator (native resolution).
# Requires: pebble CLI, emulators installed for each platform.
set -euo pipefail

DIR="${1:-screenshots}"
PLATFORMS=(aplite basalt chalk diorite emery flint gabbro)

mkdir -p "$DIR"
pebble build

for platform in "${PLATFORMS[@]}"; do
  echo "=== ${platform} ==="
  pebble install --emulator "$platform"
  # Let the app finish launching before capture
  sleep 2
  pebble screenshot --emulator "$platform" --no-open "$DIR/${platform}.png"
  echo "  -> $DIR/${platform}.png"
done

echo "Done. Screenshots in $DIR/"
