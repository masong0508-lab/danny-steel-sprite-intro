#pragma once
#include "hd_battle_cache.h"
#include "hd_render_copy.h"

/* Offsets in the source-generated bank are aligned byte offsets. A view
   references independent opaque geometry, water coordinates, wall depths
   and back-to-front billboard layers. Transparent sky stays in the canvas. */
enum { HD_STREET_MAP_WORDS=STORY_WORLD_LAYOUTS*3*4*HD_BATTLE_VIEWS };
static inline unsigned hd_street_index(unsigned seed,unsigned enemy,unsigned facing,unsigned pose){
 return ((seed*3u+enemy)*4u+facing)*HD_BATTLE_VIEWS+pose;
}
#ifdef DANNY_STREET_CACHE
extern const uint32_t hd_street_bank[];
static const uint32_t *street_data(unsigned offset){return hd_street_bank+offset/4u;}
static void street_spans(uint8_t *p,const uint32_t *data){
 for(uint32_t cmd=*data++;cmd;cmd=*data++){
  unsigned start=cmd&65535u,n=cmd>>16;
  const uint8_t *src=(const uint8_t *)data+(start&3u);
  data+=(n+(start&3u)+3u)/4u;
  uint8_t *dst=p+start;
  /* Stored spans share the canvas word alignment, including spans that
     start midway through a row. Use DMA for long aligned interiors. */
  if(n>=48u&&((uintptr_t)p&3u)==0){
   unsigned head=(0u-start)&3u,middle=(n-head)&~3u;
   memcpy(dst,src,head);
   hd_render_copy(dst+head,src+head,middle);
   dst+=head+middle;src+=head+middle;n-=head+middle;
  }
  memcpy(dst,src,n);
 }
}
static unsigned street_variant(const Story *s,unsigned kind){
 if(kind=='R')return (s->art_steps<4u?s->art_steps:4u)+5u*!!(s->project_style&STORY_STYLE_ART_WARM);
 if(kind=='M')return (s->song_steps<4u?s->song_steps:4u)+5u*!!(s->project_style&STORY_STYLE_SONG_SOFT);
 if(kind=='F')return (unsigned)hd_mara_absent(s);
 return 0;
}
#endif
