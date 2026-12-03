#pragma once
#include "hd_canvas.h"
#include "hd_arena_view.h"
/* Shared static-room painter is authoritative for the offline bake.
   Only rows overwritten by the final HUD are omitted. */
void hd_arena_background_draw(uint8_t *p,unsigned rival,int x);
#if defined(DANNY_ARENA_CACHE)
extern const uint8_t hd_arena_cache_bank[],hd_arena_cache_end[];
#include "hd_render_copy.h"
static inline int hd_arena_cached_room(uint8_t *p,unsigned rival,int x){
 if(x<ARENA_X_MIN||x>ARENA_X_MAX||rival>=ARENA_RIVALS)return 0;
 unsigned slot=hd_arena_cache_bank[x-ARENA_X_MIN];
 if(slot>=ARENA_CAMERA_COUNT)return 0;
 unsigned off=ARENA_MAP_BYTES+(slot*ARENA_RIVALS+rival)*ARENA_ROOM_BYTES;
 if((uintptr_t)hd_arena_cache_end-(uintptr_t)hd_arena_cache_bank<off+ARENA_ROOM_BYTES)return 0;
 hd_render_copy(p+ARENA_TOP*HD_W,hd_arena_cache_bank+off,ARENA_ROOM_BYTES);
 return 1;
}
#endif
