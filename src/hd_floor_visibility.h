#pragma once
#include <stdint.h>
/* At most 23 disjoint visible intervals among 45 consecutive rays.
   Bounds are alternating inclusive starts / exclusive ends (0..240).
   next_depth is the largest still-occluding depth, or zero when clear. */
enum { HD_FLOOR_RAYS=45, HD_FLOOR_BOUNDARIES=46 };
typedef struct {
 unsigned count,next_depth;
 uint8_t bounds[HD_FLOOR_BOUNDARIES];
} HdFloorVisibility;
/* Keep this small infrequent rebuild in ordinary cartridge code, outside
   the IWRAM pixel loops. Ray geometry is immutable during a floor draw. */
static __attribute__((noinline)) void hd_floor_visibility_update(
 HdFloorVisibility *v,const uint8_t *type,const uint16_t *depth,
 const uint8_t *ends,unsigned limit){
 unsigned count=0,next=0,begin=0,open=0;
 for(unsigned ray=0;ray<HD_FLOOR_RAYS;ray++){
  unsigned d=depth[begin];
  if(type[begin]&&d<=limit){
   if(open){v->bounds[count++]=(uint8_t)begin;open=0;}
   if(d>next)next=d;
  }else if(!open){v->bounds[count++]=(uint8_t)begin;open=1;}
  begin=ends[ray];
 }
 if(open)v->bounds[count++]=(uint8_t)begin;
 v->count=count;v->next_depth=next;
}
