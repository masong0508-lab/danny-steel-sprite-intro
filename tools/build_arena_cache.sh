#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
"${HOST_CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -Isrc tools/build_arena_cache.c src/hd_arena.c src/hd_canvas.c src/story.c src/studio.c -o build/arena_cache_export
build/arena_cache_export build/arena-cache.bin.tmp
mv build/arena-cache.bin.tmp build/arena-cache.bin
