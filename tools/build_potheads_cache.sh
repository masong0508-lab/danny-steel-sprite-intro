#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
"${HOST_CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -DDANNY_ROTO_HOST_TEST -Isrc tools/build_potheads_cache.c src/hd_canvas.c src/roto_codec.c src/roto_cache.c -llz4 -o build/potheads_cache_export
build/potheads_cache_export build/potheads-opening-cache.bin.tmp build/potheads-camera-cache.bin.tmp build/potheads-montage-cache.bin.tmp build/potheads-traffic-cache.bin.tmp
mv build/potheads-traffic-cache.bin.tmp build/potheads-traffic-cache.bin
mv build/potheads-montage-cache.bin.tmp build/potheads-montage-cache.bin
mv build/potheads-camera-cache.bin.tmp build/potheads-camera-cache.bin
mv build/potheads-opening-cache.bin.tmp build/potheads-opening-cache.bin
