#pragma once
#include "hd_potheads_set.h"
#include "hd_potheads_actor.h"
#include "hd_potheads_fixed.h"
#include "roto_codec.h"
#include "roto_cache.h"
#include "potheads_camera_cache.h"
#include "hd_potheads_montage.h"
#define POT_CACHE_DESCENT CINE_OPEN_DESCENT_TICKS
#define POT_CACHE_TICKS (POT_TRACE_LAST_TICK+CINE_OPEN_ROLL_TICKS+1u)
#define POT_CACHE_LAST (POT_CACHE_TICKS-1u)
#define POT_CACHE_SAMPLES (POT_CACHE_LAST/2u+1u+(POT_CACHE_LAST&1u))
/* Source-only canonical camera painter: closer aerial, then original
   down-pan. Its last frame and first dance camera are the same set. */
static void pot_camera_live(uint8_t *p,unsigned t){
 unsigned approach=CINE_OPEN_FLYOVER_TICKS-CINE_OPEN_CITY_TICKS;
 PotCamera c;
 if(t<approach){
  unsigned f=t*256u/(approach-1u);
  unsigned smooth=(f*f*(768u-2u*f)+32768u)>>16;
  c=pot_camera(0u);c.zoom=104+56*(int)smooth/256;
 }else c=pot_camera(t-approach);
 pot_scene(p,&c,0u);pot_dancer(p,&c,0u);
 hd_rect(p,0,135,HD_W,25,HD_INK);
}
/* ROT3 starts at the first settled dance picture, not at the descent.
   Its exact measured timeline and authored roll retain their old painter. */
static void pot_film_live(uint8_t *p,unsigned t){
 PotCamera camera=pot_camera(POT_CACHE_DESCENT);
 pot_scene_fixed(p);
 pot_dancer(p,&camera,t+POT_CACHE_DESCENT);
 hd_rect(p,0,135,HD_W,25,HD_INK);
}
#if defined(DANNY_OPENING_CACHE) && defined(__arm__) && !defined(HOST_TEST)
extern const uint32_t pot_film_cache_words[],pot_camera_cache_words[];
extern const uint8_t pot_camera_cache_end[];
static int pot_film_cached(uint8_t *p,unsigned t){
 return roto_cache_render(p,pot_film_cache_words,t,pot_scene_fixed,pot_film_live);
}
static int pot_camera_cached(uint8_t *p,unsigned t){
 unsigned bytes=(unsigned)((uintptr_t)pot_camera_cache_end-(uintptr_t)pot_camera_cache_words);
 return pot_camera_unpack(p,pot_camera_cache_words,bytes,t/2u);
}
#endif
