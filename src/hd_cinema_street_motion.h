#pragma once
#include "hd_canvas.h"
/* Existing arrival/door beats remain authoritative. Wheel rotation derives
   from actual travelled pixels, so easing and parking cannot spin the hubs. */
typedef struct { int x; unsigned wheel,door; } HdCinemaBusPose;
static inline unsigned hd_street_eased(unsigned elapsed,unsigned span){
 if(elapsed>=span)return 256u;
 unsigned f=elapsed*256u/span;
 return f*f*(768u-2u*f)>>16;
}
static inline HdCinemaBusPose hd_cinema_bus_pose(unsigned t){
 int x=260-186*(int)hd_street_eased(t,116u)/256;
 unsigned door=t<=116u?0u:12u*hd_street_eased(t-116u,36u)/256u;
 return (HdCinemaBusPose){x,(unsigned)(260-x)/3u&7u,door};
}
static void hd_cinema_bus_wheel(uint8_t *p,int x,int y,unsigned phase){
 static const int8_t spoke[8][2]={{0,-4},{3,-3},{4,0},{3,3},
                                    {0,4},{-3,3},{-4,0},{-3,-3}};
 hd_ellipse(p,x,y,8,8,HD_INK);
 hd_ellipse(p,x,y,6,6,HD_STONE_DARK);
 hd_ellipse(p,x,y,4,4,HD_STONE);
 hd_line(p,x-spoke[phase][0],y-spoke[phase][1],
         x+spoke[phase][0],y+spoke[phase][1],HD_STONE_LIT);
 hd_line(p,x-spoke[(phase+2u)&7u][0],y-spoke[(phase+2u)&7u][1],
         x+spoke[(phase+2u)&7u][0],y+spoke[(phase+2u)&7u][1],HD_ROAD_COOL);
 hd_ellipse(p,x,y,2,2,HD_COPPER);
}
static void hd_cinema_bus_draw(uint8_t *p,HdCinemaBusPose pose,int y){
 int x=pose.x;
 if(x>=HD_W||x+115<0)return;
 /* A left-facing bus: low roof crown, tapered windshield, body belt,
    wheel arches and grounded reflected lamps. Keep the original footprint. */
 hd_ellipse(p,x+55,y+42,57,4,HD_SHADOW);
 hd_line(p,x+2,y+50,x+18,y+50,HD_WET);
 hd_line(p,x+4,y+51,x+12,y+51,HD_COPPER);
 hd_rect(p,x+8,y,96,2,HD_STONE_LIT);
 hd_rect(p,x+4,y+2,104,3,HD_PLASTER);
 hd_rect(p,x+2,y+5,108,30,HD_RED_SHADE);
 hd_rect(p,x,y+12,112,21,HD_RED_SHADE);
 hd_rect(p,x+3,y+22,106,9,HD_RED);
 hd_line(p,x+4,y+3,x+105,y+3,HD_PAPER);
 hd_rect(p,x+6,y+7,100,17,HD_INK);
 /* Front windshield has a sloped lower frame, not a flat box. */
 hd_rect(p,x+7,y+9,14,12,HD_GLASS);
 hd_rect(p,x+5,y+13,2,8,HD_GLASS);
 hd_line(p,x+7,y+10,x+5,y+14,HD_PLASTER_LIT);
 hd_line(p,x+9,y+10,x+19,y+10,HD_GLASS_LIT);
 hd_line(p,x+8,y+19,x+17,y+16,HD_REFLECT);
 for(int k=0;k<3;k++){
  int xx=x+25+k*27;
  hd_rect(p,xx,y+8,23,15,HD_GLASS);
  hd_rect(p,xx+1,y+9,21,2,HD_GLASS_LIT);
  hd_rect(p,xx+2,y+18,20,5,HD_ROAD_COOL);
  hd_rect(p,xx+4,y+17,5,5,HD_WET);
  hd_rect(p,xx+14,y+17,5,5,HD_WET);
  hd_line(p,xx+12,y+11,xx+20,y+14,HD_REFLECT);
 }
 hd_rect(p,x+3,y+25,106,2,HD_PLASTER_LIT);
 hd_line(p,x+3,y+28,x+108,y+28,HD_COPPER);
 hd_rect(p,x+2,y+32,108,5,HD_BRICK_DARK);
 hd_rect(p,x,y+34,112,2,HD_STONE_DARK);
 /* Stable route display and lights: front faces the direction of travel. */
 hd_rect(p,x+7,y+4,12,8,HD_INK);
 hd_text(p,x+8,y+4,"01",HD_GOLD,1,0);
 hd_rect(p,x+1,y+27,6,4,HD_PLASTER_LIT);
 hd_rect(p,x+1,y+28,3,2,HD_LAMP);
 hd_rect(p,x+106,y+28,4,4,HD_RED);
 hd_pixel(p,x+108,y+29,HD_GOLD);
 /* The opening is one fixed doorway cut through glazing AND body.
    Two leaves retract symmetrically, revealing a dark interior and step. */
 const int door=x+65,left=door+2,right=door+20;
 int leaf=9-(int)pose.door/2;
 hd_rect(p,door,y+7,22,31,HD_INK);
 hd_rect(p,left,y+9,18,26,HD_WET);
 hd_rect(p,left+1,y+12,16,13,HD_GLASS);
 if(leaf){
  hd_rect(p,left,y+9,leaf,16,HD_GLASS_LIT);
  hd_rect(p,right-leaf,y+9,leaf,16,HD_GLASS_LIT);
  hd_rect(p,left,y+25,leaf,10,HD_RED_SHADE);
  hd_rect(p,right-leaf,y+25,leaf,10,HD_RED_SHADE);
  hd_line(p,left+leaf-1,y+10,left+leaf-1,y+34,HD_COPPER);
  hd_line(p,right-leaf,y+10,right-leaf,y+34,HD_COPPER);
 }
 hd_rect(p,left,y+35,18,2,HD_STONE_LIT);
 if(pose.door)hd_line(p,left+1,y+36,right-2,y+36,HD_LAMP);
 hd_cinema_bus_wheel(p,x+24,y+40,pose.wheel);
 hd_cinema_bus_wheel(p,x+93,y+40,pose.wheel);
}
/* One continuous leftward walk. The wrap occurs with the entire figure
   beyond the frame; no visible jump from the pavement back to the lamp. */
static inline int hd_cinema_passer_x(unsigned t){return 252-(int)((t/5u)%265u);}
static void hd_cinema_passer_draw(uint8_t *p,unsigned t){
 int x=hd_cinema_passer_x(t);
 if(x<-9||x>248)return;
 static const int8_t gait[8]={-3,-2,0,2,3,2,0,-2};
 unsigned phase=(t/5u)&7u;
 int a=gait[phase],b=gait[(phase+4u)&7u];
 int ay=phase<4u?0:1,by=phase<4u?1:0;
 hd_ellipse(p,x,113,8,2,HD_SHADOW);
 hd_line(p,x-2,103,x-2+a/2,108-ay,HD_STONE_DARK);
 hd_line(p,x-2+a/2,108-ay,x-3+a,112-ay,HD_INK);
 hd_line(p,x+1,103,x+1+b/2,108-by,HD_ROAD_COOL);
 hd_line(p,x+1+b/2,108-by,x+1+b,112-by,HD_INK);
 hd_rect(p,x-5+a,112-ay,4,1,HD_INK);
 hd_rect(p,x-1+b,112-by,4,1,HD_INK);
 hd_rect(p,x-4,95,8,10,HD_STONE_DARK);
 hd_line(p,x-4,96,x-4,103,HD_ROAD_LIGHT);
 hd_line(p,x+2,97,x+3-b/2,101,HD_ROAD_COOL);
 hd_line(p,x+3-b/2,101,x+3-b,104,HD_STONE);
 hd_pixel(p,x+3-b,104,HD_SKIN);
 hd_rect(p,x-2,92,5,4,HD_SKIN);
 hd_ellipse(p,x-1,91,3,4,HD_HAIR);
 hd_rect(p,x-4,90,4,4,HD_SKIN);
 hd_pixel(p,x-4,91,HD_INK);
 hd_line(p,x-2,96,x+2,103,HD_COPPER);
 hd_rect(p,x+1,100,4,5,HD_BARK);
}
