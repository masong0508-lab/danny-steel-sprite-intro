#pragma once
#include <stdint.h>
#include <string.h>

/* A sidestep has five camera positions. Keep the currently selected view
   unpacked in the town backdrop. Four reversible word patches visit the
   other viewpoints through the centre, so stationary frames need one DMA.
   The whole structure aliases the existing four town floor snapshots. */
enum { HD_BATTLE_VIEWS=5, HD_BATTLE_CENTER=2, HD_BATTLE_RAYS=45,
       HD_BATTLE_PATCH_WORDS=3500 };
typedef struct {uint16_t depth;uint8_t top,bottom;} HdBattleWall;
typedef struct {int16_t sx,ground,height,depth;uint8_t kind;} HdBattleBillboard;
typedef struct {
 uint32_t delta[HD_BATTLE_VIEWS-1][HD_BATTLE_PATCH_WORDS];
 HdBattleWall walls[HD_BATTLE_VIEWS][HD_BATTLE_RAYS];
 HdBattleBillboard near[HD_BATTLE_VIEWS];
 uint16_t nearest_wall[HD_BATTLE_VIEWS];
 unsigned words[HD_BATTLE_VIEWS],active,entry_tick;
 int x,y,fx,fy;
} HdBattleViews;
static inline uint32_t *hd_battle_delta(HdBattleViews *v,unsigned pose){
 return v->delta[pose<HD_BATTLE_CENTER?pose:pose-1u];
}
/* Each tile of four native pixels needs only 24 payload bits. Long
   contiguous differences share one (word offset, word count) header;
   an all-zero header terminates the stream. Byte loads also work for
   an unaligned destination supplied by a host capture. */
static inline uint32_t hd_battle_word(const uint8_t *view,unsigned index){
 uint32_t word;
 memcpy(&word,view+4u*index,sizeof word);
 return word;
}
static inline unsigned hd_battle_pack(uint32_t *patch,const uint32_t *base,
                                      const uint8_t *view,unsigned count){
 uint8_t *out=(uint8_t *)patch;
 unsigned used=0,capacity=HD_BATTLE_PATCH_WORDS*4u;
 for(unsigned i=0;i<count;){
  uint32_t diff=base[i]^hd_battle_word(view,i);
  if(!diff){i++;continue;}
  if(used+8u>capacity)return 0;
  unsigned first=i,header=used;used+=4;
  do{
   if(used+7u>capacity)return 0;
   uint32_t packed=(diff&63u)|((diff>>2)&0xfc0u)|
                   ((diff>>4)&0x3f000u)|((diff>>6)&0xfc0000u);
   out[used++]=(uint8_t)packed;out[used++]=(uint8_t)(packed>>8);out[used++]=(uint8_t)(packed>>16);
   if(++i==count)break;
   diff=base[i]^hd_battle_word(view,i);
  }while(diff);
  unsigned n=i-first;
  out[header]=(uint8_t)first;out[header+1]=(uint8_t)(first>>8);
  out[header+2]=(uint8_t)n;out[header+3]=(uint8_t)(n>>8);
 }
 memset(out+used,0,4u);
 return (used+7u)/4u;
}
static inline void hd_battle_apply(uint32_t *pixels,const uint32_t *patch){
 const uint8_t *src=(const uint8_t *)patch;
 for(;;){
  unsigned first=src[0]|((unsigned)src[1]<<8),n=src[2]|((unsigned)src[3]<<8);
  if(!n)return;
  src+=4;
  for(unsigned i=0;i<n;i++,src+=3){
   uint32_t v=src[0]|((uint32_t)src[1]<<8)|((uint32_t)src[2]<<16);
   pixels[first+i]^=(v&63u)|((v&0xfc0u)<<2)|((v&0x3f000u)<<4)|((v&0xfc0000u)<<6);
  }
 }
}
