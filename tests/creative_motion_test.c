#include "hd_creative_motion.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
int main(void){
 HdBrushPose prior=hd_brush_pose(0);
 unsigned contacts=0;
 for(unsigned t=0;t<512u;t++){
  HdBrushPose p=hd_brush_pose(t);
  assert(p.completed<=HD_BRUSH_COUNT&&p.completed>=prior.completed);
  assert(p.body_x>=128&&p.body_x<=145);
  assert(p.tip.x>=152&&p.tip.x<=200&&p.tip.y>=75&&p.tip.y<=108);
  assert(abs(p.tip.x-prior.tip.x)<=3&&abs(p.tip.y-prior.tip.y)<=4);
  if(p.contact){
   assert(p.completed<HD_BRUSH_COUNT&&t>=HD_BRUSH_START&&t<HD_BRUSH_FINISH);
   HdCreativePoint a=hd_brush_start(p.completed),b=hd_brush_end(p.completed);
   assert(p.tip.x>=a.x&&p.tip.x<=b.x);
   assert(p.tip.y>=(a.y<b.y?a.y:b.y)&&p.tip.y<=(a.y>b.y?a.y:b.y));
   contacts++;
  }
  if(t>=HD_BRUSH_FINISH)assert(p.completed==HD_BRUSH_COUNT&&!p.contact);
  if(t>=HD_BRUSH_SETTLE)assert(p.body_x==128&&p.tip.x==152&&p.tip.y==108);
  prior=p;
 }
 assert(contacts==72u);
 HdBrushPose late=hd_brush_pose(UINT_MAX);assert(late.completed==6u&&late.body_x==128);
 for(unsigned t=0;t<512u;t++){
  HdCreativePoint p=hd_vinyl_point(t,24,7),q=hd_vinyl_point(t+64u,24,7);
  assert(abs(p.x)<=24&&abs(p.y)<=7&&p.x==q.x&&p.y==q.y);
  if(t%64u==0)assert(p.x==24&&p.y==0);
  if(t%64u==16)assert(p.x==0&&p.y==7);
 }
 puts("Creative motion: 512 brush ticks, 72 contact samples, 512 periodic vinyl samples; bounded and settled");
 return 0;
}
