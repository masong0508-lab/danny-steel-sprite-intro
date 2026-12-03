#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
exporter=$(mktemp build/street-export.XXXXXX)
bank=$(mktemp build/street-bank.XXXXXX)
trap 'rm -f "$exporter" "$bank"' EXIT
"${HOST_CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -Isrc tools/build_street_cache.c \
  src/hd_canvas.c src/story.c src/studio.c src/hd_world_atlas.c src/hd_facade_art.c -o "$exporter"
"$exporter" "$bank"
mv "$bank" build/street-cache.bin
