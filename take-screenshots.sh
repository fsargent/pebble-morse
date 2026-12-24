#!/usr/bin/env bash
# Reproduce the store screenshots with the same button sequence on each watch.
set -euo pipefail
cd "$(dirname "$0")"
out="${1:-store-assets/screens}"
mkdir -p "$out"
pebble build

click() { pebble emu-button --emulator "$platform" click "$1"; }
capture() { pebble screenshot --no-open --emulator "$platform" "$out/${platform}_$1.png"; }

for platform in gabbro chalk basalt aplite diorite emery flint; do
  pebble install --emulator "$platform"
  sleep 1
  click down
  click select
  click up
  click down
  capture 1_trainer

  click back
  click down
  click select
  click down
  click down
  capture 2_guide

  click back
  click up
  click up
  click select
  click up
  click down
  capture 3_type

  if [[ "$platform" == gabbro ]]; then
    click back
    click up
    click select
    capture 4_listen
  fi
done
