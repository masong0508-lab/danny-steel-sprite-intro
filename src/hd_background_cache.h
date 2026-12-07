#pragma once
#include "hd_canvas.h"
#include "hd_render_copy.h"
/* Mutually exclusive exploration and battle environment snapshots.
   All owners share exactly the original 38,400-byte image and four
   metadata words. A snapshot never includes actors, rain, or HUD
   when used by either exploration renderer. */
typedef struct {
 uint32_t pixels[HD_BYTES/4];
 unsigned valid,sky_key,checked,wet;
} HdBackgroundCache;
enum { HD_ENV_EMPTY=0u,HD_ENV_FIRST_PERSON=1u,HD_ENV_BATTLE=2u,
       HD_ENV_ISOMETRIC=3u };
extern HdBackgroundCache hd_environment_cache;
static inline void hd_background_copy(void *dst,const void *src){
 hd_render_copy(dst,src,HD_BYTES);
}
static inline unsigned hd_background_sky_key(unsigned tick){
 return ((tick/180u)%5u)*40u+(tick/42u)%40u;
}
