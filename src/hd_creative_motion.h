#pragma once
#include <stdint.h>
/* Six bounded authored brush strokes. The same tip coordinates drive both
   the paint and the hand. Finish before the existing reaction cut at 192. */
enum { HD_BRUSH_START=92, HD_BRUSH_BEAT=16, HD_BRUSH_COUNT=6,
       HD_BRUSH_FINISH=188, HD_BRUSH_SETTLE=212 };
typedef struct {int x,y;} HdCreativePoint;
typedef struct {HdCreativePoint tip; unsigned completed,contact; int body_x;} HdBrushPose;
static inline int hd_creative_lerp(int a,int b,unsigned n,unsigned span){
 if(n>=span)return b;
 return a+(b-a)*(int)n/(int)span;
}
static inline HdCreativePoint hd_brush_start(unsigned stroke){
 return (HdCreativePoint){160+(int)stroke*7,78-(int)(stroke&1u)*3};
}
static inline HdCreativePoint hd_brush_end(unsigned stroke){
 HdCreativePoint p=hd_brush_start(stroke);
 p.x+=5;p.y=76+(int)(stroke&1u)*3;return p;
}
static inline HdBrushPose hd_brush_pose(unsigned t){
 HdBrushPose p={{153,87},0,0,128};
 if(t<HD_BRUSH_START)return p;
 if(t>=HD_BRUSH_FINISH){
  unsigned n=t-HD_BRUSH_FINISH;
  p.completed=HD_BRUSH_COUNT;
  p.body_x=hd_creative_lerp(145,128,n,HD_BRUSH_SETTLE-HD_BRUSH_FINISH);
  HdCreativePoint last=hd_brush_end(HD_BRUSH_COUNT-1u);
  p.tip.x=hd_creative_lerp(last.x,152,n,HD_BRUSH_SETTLE-HD_BRUSH_FINISH);
  p.tip.y=hd_creative_lerp(last.y,108,n,HD_BRUSH_SETTLE-HD_BRUSH_FINISH);
  return p;
 }
 unsigned elapsed=t-HD_BRUSH_START,beat=elapsed%HD_BRUSH_BEAT;
 p.completed=elapsed/HD_BRUSH_BEAT;
 p.body_x=hd_creative_lerp(128,145,elapsed,84u);
 HdCreativePoint a=hd_brush_start(p.completed),b=hd_brush_end(p.completed);
 HdCreativePoint from=p.completed?hd_brush_end(p.completed-1u):(HdCreativePoint){153,87};
 if(beat<4u){
  p.tip.x=hd_creative_lerp(from.x,a.x,beat,4u);
  p.tip.y=hd_creative_lerp(from.y,a.y,beat,4u);
 }else{
  p.contact=1u;
  p.tip.x=hd_creative_lerp(a.x,b.x,beat-4u,10u);
  p.tip.y=hd_creative_lerp(a.y,b.y,beat-4u,10u);
 }
 return p;
}
/* A projected circular record rotates around a fixed spindle, not around
   its stylus. Integer samples avoid runtime trig and mutable state. */
static inline HdCreativePoint hd_vinyl_point(unsigned t,int rx,int ry){
 static const int8_t circle[16][2]={{16,0},{15,6},{11,11},{6,15},
 {0,16},{-6,15},{-11,11},{-15,6},{-16,0},{-15,-6},{-11,-11},{-6,-15},
 {0,-16},{6,-15},{11,-11},{15,-6}};
 unsigned i=(t/4u)&15u;
 return (HdCreativePoint){circle[i][0]*rx/16,circle[i][1]*ry/16};
}
