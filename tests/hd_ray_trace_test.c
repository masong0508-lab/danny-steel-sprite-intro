#include "hd_ray_trace.h"
#include "hd_scene_geometry.h"
#include <assert.h>
#include <stdio.h>
static void same(const HdRayHit *a,const HdRayHit *b){
 assert(a->type==b->type&&a->depth==b->depth);
 if(a->type){
  assert(a->wx==b->wx&&a->wy==b->wy&&a->tx==b->tx&&a->ty==b->ty);
  assert(a->from_x==b->from_x&&a->from_y==b->from_y);
 }
}
/* Every generated city still supplies the live tiles, not canonical
   seed-zero tiles. Check its actual row width and transitions through
   the rural gateway and both world boundaries. */
static void verify_seeded_rays(void){
 static const int fx[]={1,0,-1,0},fy[]={0,1,0,-1};
 static const int sites[][2]={{20,11},{10,10},{26,5},{35,23},
                              {39,7},{40,7},{63,14},{0,0}};
 static const int phases[][2]={{0,0},{64,128},{128,64},{192,192}};
 unsigned checks=0,tiles=0;
 for(unsigned seed=0;seed<STORY_WORLD_LAYOUTS;seed++){
  story_world_set(seed);
  unsigned stride=0;
  const char *city=story_city_tile_data(&stride);
  assert(city&&stride==(seed?STORY_CITY_W:STORY_CITY_W+1u));
  for(int y=0;y<STORY_H;y++)for(int x=0;x<STORY_CITY_W;x++){
   assert(city[(unsigned)y*stride+(unsigned)x]==story_tile(x,y));
   tiles++;
  }
  for(unsigned site=0;site<sizeof sites/sizeof sites[0];site++)
   for(unsigned phase=0;phase<sizeof phases/sizeof phases[0];phase++)
    for(unsigned facing=0;facing<4;facing++)
     for(int side=-22;side<=22;side++){
      int cx=sites[site][0]*256+phases[phase][0];
      int cy=sites[site][1]*256+phases[phase][1];
      int dx=fx[facing]*32-fy[facing]*side;
      int dy=fy[facing]*32+fx[facing]*side;
      HdRayHit ref,fast;
      hd_ray_reference(cx,cy,dx,dy,&ref);
      hd_ray_trace(cx,cy,dx,dy,&fast);
      same(&ref,&fast);checks++;
     }
 }
 story_world_set(0);
#if !defined(__arm__)
 story_debug_core_map(1);
 unsigned stride=99;
 assert(!story_city_tile_data(&stride)&&!stride);
 for(int side=-22;side<=22;side++){
  HdRayHit ref,fast;
  hd_ray_reference(20*256+128,11*256+128,-32,side,&ref);
  hd_ray_trace(20*256+128,11*256+128,-32,side,&fast);
  same(&ref,&fast);
 }
 story_debug_core_map(0);
#endif
 assert(tiles==230400u&&checks==1105920u);
 printf("Live city ray view: %u tile and %u seeded traversal comparisons\n",tiles,checks);
}
int main(void){
 verify_seeded_rays();
 static const int fx[]={1,0,-1,0},fy[]={0,1,0,-1};
 unsigned checks=0;
 for(int y=-1;y<=STORY_H;y++)for(int x=-1;x<=STORY_W;x++){
  for(unsigned facing=0;facing<4u;facing++)
   for(int a=0;a<4;a++)for(int b=0;b<4;b++)for(int side=-22;side<=22;side++){
    int cx=x*256+a*64,cy=y*256+b*64;
    int dx=fx[facing]*32-fy[facing]*side;
    int dy=fy[facing]*32+fx[facing]*side;
    HdRayHit ref,fast;
    hd_ray_reference(cx,cy,dx,dy,&ref);hd_ray_trace(cx,cy,dx,dy,&fast);same(&ref,&fast);
    if(ref.type){
     HdWallSample p=hd_wall_sample(ref.wx,ref.wy,dx,dy,ref.tx,ref.ty,ref.from_x,ref.from_y);
     HdWallSample q=hd_wall_sample(fast.wx,fast.wy,dx,dy,fast.tx,fast.ty,fast.from_x,fast.from_y);
     assert(p.face==q.face&&p.u==q.u);
    }
    checks++;
   }
 }
 for(int x=-129;x<600;x+=19)for(int y=-129;y<600;y+=29)for(int side=-22;side<=22;side+=7){
  HdRayHit ref,fast;hd_ray_reference(x,y,32,side,&ref);hd_ray_trace(x,y,32,side,&fast);
  same(&ref,&fast);checks++;
 }
 printf("ray crossings: %u exact hit/depth/plane/UV comparisons, quarter-tile phases and off-grid fallback\n",checks);
 return 0;
}
