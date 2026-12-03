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
/* Each command packs the absolute first word and count of consecutive
   unequal words. Zero terminates even an entirely identical view. */
static inline uint32_t hd_battle_word(const uint8_t *view,unsigned index){
 uint32_t word;
 memcpy(&word,view+4u*index,sizeof word);
 return word;
}
static inline unsigned hd_battle_pack(uint32_t *patch,const uint32_t *base,
                                      const uint8_t *view,unsigned count){
 unsigned used=0;
 for(unsigned i=0;i<count;){
  uint32_t word=hd_battle_word(view,i);
  if(base[i]==word){i++;continue;}
  unsigned first=i,command=used++;
  do{
   if(used+1u>=HD_BATTLE_PATCH_WORDS)return 0;
   patch[used++]=base[i]^word;
   ++i;
   if(i==count)break;
   word=hd_battle_word(view,i);
  }while(base[i]!=word);
  patch[command]=first|((i-first)<<16);
 }
 patch[used++]=0;
 return used;
}
static inline void hd_battle_apply(uint32_t *pixels,const uint32_t *patch){
 for(uint32_t command=*patch++;command;command=*patch++){
  uint32_t *out=pixels+(command&65535u);
  unsigned count=command>>16;
  do{*out++^=*patch++;}while(--count);
 }
}
