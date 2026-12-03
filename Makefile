# GBA build - requires devkitARM (https://devkitpro.org/wiki/Getting_Started)
TARGET := danny_steel_title
TITLE  := DANNYSTEEL

DEVKITPRO ?= /opt/devkitpro
DEVKITARM ?= $(DEVKITPRO)/devkitARM
export DEVKITPRO DEVKITARM
export PATH := $(DEVKITARM)/bin:$(DEVKITPRO)/tools/bin:$(PATH)

# Cached opening builds also require a host C compiler and liblz4 development headers.
# Check the compiler by its full path. (`which` inside $(shell) does NOT see the PATH exported above on
# older GNU make, which made this check fail even inside the devkitARM container.)
ifeq ($(wildcard $(DEVKITARM)/bin/arm-none-eabi-gcc*),)
$(error arm-none-eabi-gcc not found in $(DEVKITARM)/bin. Install devkitARM or set DEVKITPRO=/path/to/devkitpro)
endif

CC      := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy
ARCH    := -mthumb -mthumb-interwork -mcpu=arm7tdmi
CFLAGS  := $(ARCH) -O2 -Wall -std=gnu11 -fomit-frame-pointer -Isrc
LDFLAGS := $(ARCH) -specs=gba.specs -Wl,-Map=$(TARGET).map
SRC     := $(wildcard src/*.c)
HDR     := $(wildcard src/*.h)
INC     := $(wildcard src/*.inc)
ART     := $(wildcard assets/neighborhood/*.bin assets/interiors/*.bin)
HOST_CC ?= cc
# The hidden World Tools menu is included in the ordinary cartridge;
# access is handled by the pause-screen Konami sequence in story.c.
OPENING_CACHE ?= 1
ifeq ($(OPENING_CACHE),1)
CACHE_BIN := build/potheads-opening-cache.bin
CAMERA_BIN := build/potheads-camera-cache.bin
MONTAGE_BIN := build/potheads-montage-cache.bin
TRAFFIC_BIN := build/potheads-traffic-cache.bin
CACHE_ASM := tools/potheads_cache_blob.S
CFLAGS += -DDANNY_OPENING_CACHE
endif

ARENA_CACHE ?= 1
ifeq ($(ARENA_CACHE),1)
ARENA_BIN := build/arena-cache.bin
ARENA_ASM := tools/arena_cache_blob.S
ARENA_DEFINE := -DDANNY_ARENA_CACHE
endif

FIGHTER_CACHE ?= 1
ifeq ($(FIGHTER_CACHE),1)
FIGHTER_BIN := build/fighter-cache.bin
FIGHTER_ASM := tools/fighter_cache_blob.S
FIGHTER_DEFINE := -DDANNY_FIGHTER_CACHE
endif

STREET_CACHE ?= 1
ifeq ($(STREET_CACHE),1)
STREET_BIN := build/street-cache.bin
STREET_ASM := tools/street_cache_blob.S
STREET_DEFINE := -DDANNY_STREET_CACHE
endif

all: $(TARGET).gba

ifeq ($(STREET_CACHE),1)
$(STREET_BIN): tools/build_street_cache.c tools/build_street_cache.sh $(HDR) $(INC) src/hd_perspective.c src/hd_canvas.c src/story.c src/studio.c src/hd_world_atlas.c src/hd_facade_art.c
	HOST_CC="$(HOST_CC)" sh tools/build_street_cache.sh
endif

ifeq ($(FIGHTER_CACHE),1)
$(FIGHTER_BIN): tools/build_fighter_cache.c tools/build_fighter_cache.sh $(HDR) $(INC) src/hd_arena.c src/hd_canvas.c src/story.c src/studio.c
	HOST_CC="$(HOST_CC)" sh tools/build_fighter_cache.sh
endif

ifeq ($(ARENA_CACHE),1)
$(ARENA_BIN): tools/build_arena_cache.c tools/build_arena_cache.sh $(HDR) $(INC) src/hd_arena.c src/hd_canvas.c src/story.c src/studio.c
	HOST_CC="$(HOST_CC)" sh tools/build_arena_cache.sh
endif

ifeq ($(OPENING_CACHE),1)
$(CACHE_BIN): tools/build_potheads_cache.c tools/build_potheads_cache.sh $(HDR) src/hd_canvas.c src/roto_codec.c src/roto_cache.c
	HOST_CC="$(HOST_CC)" sh tools/build_potheads_cache.sh
$(CAMERA_BIN): $(CACHE_BIN)
	@test -f $@ || HOST_CC="$(HOST_CC)" sh tools/build_potheads_cache.sh
$(MONTAGE_BIN): $(CAMERA_BIN)
	@test -f $@ || HOST_CC="$(HOST_CC)" sh tools/build_potheads_cache.sh
$(TRAFFIC_BIN): $(MONTAGE_BIN)
	@test -f $@ || HOST_CC="$(HOST_CC)" sh tools/build_potheads_cache.sh
endif

$(TARGET).elf: $(SRC) $(HDR) $(INC) $(ART) $(CACHE_BIN) $(CAMERA_BIN) $(MONTAGE_BIN) $(TRAFFIC_BIN) $(CACHE_ASM) $(ARENA_BIN) $(ARENA_ASM) $(FIGHTER_BIN) $(FIGHTER_ASM) $(STREET_BIN) $(STREET_ASM) Makefile
	$(CC) $(CFLAGS) $(ARENA_DEFINE) $(FIGHTER_DEFINE) $(STREET_DEFINE) $(SRC) $(CACHE_ASM) $(ARENA_ASM) $(FIGHTER_ASM) $(STREET_ASM) $(LDFLAGS) -o $@

$(TARGET).gba: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	@if which gbafix >/dev/null 2>&1; then gbafix $@ -t$(TITLE); \
	else echo "warning: gbafix not found; ROM header not fixed"; fi

clean:
	rm -f $(TARGET).elf $(TARGET).gba $(TARGET).map build/potheads-opening-cache.bin build/potheads-camera-cache.bin build/potheads-montage-cache.bin build/potheads-traffic-cache.bin build/potheads_cache_export build/arena-cache.bin build/arena_cache_export build/fighter-cache.bin build/street-cache.bin

.PHONY: all clean
