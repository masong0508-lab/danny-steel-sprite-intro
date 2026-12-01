#include "hd_floor_visibility.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const uint8_t ends[HD_FLOOR_RAYS]={
 3,9,14,19,25,30,35,41,46,51,57,62,67,73,78,83,89,94,99,105,110,115,
 126,131,136,142,147,152,158,163,168,174,179,184,190,195,200,206,211,216,
 222,227,232,238,240
};
static unsigned exercise(const uint8_t *type,const uint16_t *depth){
 HdFloorVisibility v={.next_depth=UINT16_MAX};
 unsigned refreshes=0;
 for(unsigned y=80;y<140;y++){
  unsigned limit=10400u/(y-78u)-60u;
  if(limit<v.next_depth){
   hd_floor_visibility_update(&v,type,depth,ends,limit);refreshes++;
  }
  assert(v.count<=HD_FLOOR_BOUNDARIES&&!(v.count&1u));
  uint8_t guarded[242];memset(guarded,0,sizeof guarded);
  guarded[0]=guarded[241]=0xa6;
  uint8_t *visible=guarded+1;
  unsigned previous=0;
  for(unsigned i=0;i<v.count;i+=2){
   unsigned left=v.bounds[i],right=v.bounds[i+1];
   assert(left>=previous&&left<right&&right<=240u);
   memset(visible+left,1,right-left);previous=right;
  }
  unsigned max_hidden=0;
  for(unsigned x=0;x<240;x++){
   unsigned blocked=type[x]&&depth[x]<=limit;
   assert(visible[x]==!blocked);
   if(blocked&&depth[x]>max_hidden)max_hidden=depth[x];
  }
  assert(v.next_depth==max_hidden);
  assert(guarded[0]==0xa6&&guarded[241]==0xa6);
 }
 assert(refreshes>=1&&refreshes<=46u);
 return refreshes;
}
int main(void){
 unsigned previous=0;
 for(unsigned ray=0;ray<HD_FLOOR_RAYS;ray++){
  for(unsigned x=previous;x<ends[ray];x++)
   assert(((int)x-120)*3/16+22==(int)ray);
  previous=ends[ray];
 }
 uint32_t rng=0x8ca1b435u;
 unsigned total=0;
 uint8_t type[240];uint16_t depth[240];
 for(unsigned scene=0;scene<4096u;scene++){
  unsigned begin=0;
  for(unsigned ray=0;ray<HD_FLOOR_RAYS;ray++){
   rng=rng*1664525u+1013904223u;
   unsigned d=32u*(1u+((rng>>16)%72u));
   if(d>2300u)d=2300u;
   unsigned hit=(rng>>8)&3u;
   if(scene<72u){d=32u*(scene+1u);if(d>2300u)d=2300u;hit=1;}
   else if(scene==72u)hit=0;
   else if(scene==73u){d=32u;hit=ray&1u;}
   else if(scene==74u){d=32u;hit=!(ray&1u);}
   else if(scene==75u){d=32u;hit=1;}
   for(unsigned x=begin;x<ends[ray];x++){
    type[x]=(uint8_t)(hit?'#':0);depth[x]=(uint16_t)d;
   }
   begin=ends[ray];
  }
  unsigned refreshes=exercise(type,depth);
  if(scene<72u)assert(refreshes<=2u);
  if(scene>=72u&&scene<=75u)assert(refreshes==1u);
  total+=refreshes;
 }
 printf("Floor visibility: 4096 layouts, 245760 rows, 58982400 exact pixel coverage checks; %u rebuilds vs 245760 original scans\n",total);
 assert(total<245760u);
 return 0;
}
