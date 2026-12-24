#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -Isrc/c tests/test.c src/c/editor.c src/c/listener.c src/c/morse_codec.c -lm -o "$binary"
"$binary"
