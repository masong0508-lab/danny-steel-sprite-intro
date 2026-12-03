#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
exporter=$(mktemp build/fighter-export.XXXXXX)
bank=$(mktemp build/fighter-bank.XXXXXX)
trap 'rm -f "$exporter" "$bank"' EXIT
"${HOST_CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -Isrc tools/build_fighter_cache.c \
  src/hd_arena.c src/hd_canvas.c src/story.c src/studio.c -o "$exporter"
"$exporter" "$bank"
mv "$bank" build/fighter-cache.bin
