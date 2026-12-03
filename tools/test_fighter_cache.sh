#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh tools/build_fighter_cache.sh
objects=$(mktemp -d)
trap 'rm -rf "$objects"' EXIT
cc=${HOST_CC:-cc}
flags='-std=c11 -O2 -Wall -Wextra -Werror -DDANNY_FIGHTER_CACHE -Isrc'
"$cc" $flags -Dhd_fighter_cached=observed_fighter_cached -c src/hd_arena.c -o "$objects/arena.o"
"$cc" $flags tests/fighter_cache_test.c src/hd_fighter_cache.c src/hd_canvas.c \
  src/story.c src/studio.c tools/fighter_cache_blob.S "$objects/arena.o" -o "$objects/check"
"$objects/check"
