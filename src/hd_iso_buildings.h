#pragma once
#include "hd_canvas.h"
#include "hd_iso_buildings.inc"
/* Keep the painter in ordinary cartridge code: IWRAM is nearly full.
   Rows contain only original palette bytes or the unused 64 key. */
typedef uint32_t IsoBuildingWord __attribute__((may_alias));
static inline unsigned hd_building_index(unsigned h,unsigned v,unsigned r){
 static const uint8_t height_id[53]={[27]=1,[32]=2,[36]=3,[40]=4,
                                    [42]=5,[44]=6,[46]=7,[52]=8};
 if(h>=sizeof height_id||!height_id[h]||v>=8u||r<20u||r>25u)return 0;
 return iso_building_combo[height_id[h]-1u][v][r-20u];
}
static __attribute__((noinline)) int hd_building_stamp(uint8_t *p,int sx,int sy,
                                      unsigned h,unsigned v,unsigned roof,unsigned mask){
 unsigned combo=hd_building_index(h,v,roof);
 if(!combo||mask>=8u)return 0;
 int height=(int)h+21,top=sy-(int)h-4;
 int first=top<0?-top:0,last=top+height>HD_H?HD_H-top:height;
 int left=sx<0?-sx:0,right=sx+32>HD_W?HD_W-sx:32;
 if(first>=last||left>=right)return 1;
 const uint16_t *ids=iso_building_row_ids+iso_building_offsets[combo-1u]+mask*(unsigned)height;
 for(int y=first;y<last;y++){
  unsigned id=ids[y],span=iso_building_spans[id];
  if(!span)continue;
  const uint8_t *src=iso_building_rows+id*32u;
  if(span==65535u){
   for(int x=left;x<right;x++)if(src[x]<64u)p[(top+y)*HD_W+sx+x]=src[x];
   continue;
  }
  int lo=(int)(span&63u),hi=(int)(span>>6);
  if(lo<left)lo=left;
  if(hi>right)hi=right;
  if(lo>=hi)continue;
  uint8_t *out=p+(top+y)*HD_W+sx+lo;src+=lo;
  unsigned n=(unsigned)(hi-lo);
  if((((uintptr_t)out^(uintptr_t)src)&3u)==0u){
   while(n&&((uintptr_t)out&3u)){*out++=*src++;--n;}
   volatile IsoBuildingWord *dst=(volatile IsoBuildingWord *)(void *)out;
   const IsoBuildingWord *in=(const IsoBuildingWord *)(const void *)src;
   while(n>=16u){dst[0]=in[0];dst[1]=in[1];dst[2]=in[2];dst[3]=in[3];dst+=4;in+=4;n-=16u;}
   while(n>=4u){*dst++=*in++;n-=4u;}
   out=(uint8_t *)(void *)dst;src=(const uint8_t *)(const void *)in;
  }
  while(n--)*out++=*src++;
 }
 return 1;
}
