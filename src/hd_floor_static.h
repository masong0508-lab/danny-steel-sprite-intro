#pragma once
#include "hd_canvas.h"
#include "hd_stone_rain.h"
#include "hd_floor_short_span.h"
#include "hd_floor_static_ends.inc"
#include "hd_floor_static_stone.inc"
typedef uint32_t HdStaticWord __attribute__((may_alias));
static inline unsigned hd_static_projection(int origin,int dq,int y){
 return ((dq<0?4u:0u)+(((unsigned)origin>>6)&3u))*60u+(unsigned)(y-80);
}
static inline unsigned hd_static_stone_state(int along,unsigned fixed){
 return (unsigned)along*4u+(fixed<(along?7u:8u)?0u:fixed>244u?1u:
                  ((fixed>>(along?6u:5u))&1u)?2u:3u);
}
/* Ordinary ROM code: this replaces the two scalar IWRAM material loops.
   Exact quarter-tile cameras use preprojected packed rows; unusual
   camera phases still use the original scalar sampler. */
static __attribute__((noinline)) int hd_floor_static_tile(
 uint8_t *row,int x,int end,int q,int dq,int y,int origin,int fixed,int along,unsigned kind){
 int step=y<98?2:1;
 if(origin&63){
  int tile=q>>16;
  const uint8_t *strip=hd_stone_strip(along,(unsigned)fixed&255u);
  do{
   unsigned ink=kind==4u?HD_BRICK_DARK:strip[((unsigned)q>>8)&255u];
   hd_floor_sample_store(row,x,step,ink);
   x+=step;q+=dq;
  }while(x<end&&(q>>16)==tile);
  return x;
 }
 unsigned projection=hd_static_projection(origin,dq,y);
 const uint8_t *ends=hd_static_end_rows+(unsigned)hd_static_end_ids[projection]*HD_W;
 int next=ends[x];
 if(next>end)next=end;
 if(kind==4u){hd_rect(row,x,0,next-x,1,HD_BRICK_DARK);return next;}
 unsigned state=hd_static_stone_state(along,(unsigned)fixed&255u);
 const uint8_t *packed=hd_static_stone_rows+
  (unsigned)hd_static_stone_ids[projection*8u+state]*60u;
 if(((uintptr_t)row&3u)==0u){
  while(x<next&&(x&3)){
   row[x]=(uint8_t)(HD_MORTAR+((packed[x>>2]>>((x&3)*2))&3u));++x;
  }
  for(;x+4<=next;x+=4)
   *(volatile HdStaticWord *)(void *)(row+x)=hd_static_stone_expand[packed[x>>2]];
 }
 while(x<next){
  row[x]=(uint8_t)(HD_MORTAR+((packed[x>>2]>>((x&3)*2))&3u));++x;
 }
 return next;
}
