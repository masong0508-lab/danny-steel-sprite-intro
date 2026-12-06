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
/* Foot travel follows the body's actual pixel distance, not a separate
   animation timer. During each four-pixel stance the contact shoe stays
   on one world pixel. The opposite foot swings forward with a small lift. */
typedef struct {
 int x,foot,direction;
 unsigned phase,style;
} HdCinemaWalkPose;
typedef struct { int x,y; } HdCinemaWalkFoot;
static inline int hd_cinema_passer_x(unsigned t){return 252-(int)((t/5u)%265u);}
static inline HdCinemaWalkPose hd_cinema_walk_pose(unsigned t,unsigned style){
 unsigned distance=style?((t/4u)%265u+94u)%265u:(t/5u)%265u;
 return (HdCinemaWalkPose){style?-12+(int)distance:252-(int)distance,
                           style?105:113,style?1:-1,distance&7u,!!style};
}
static inline int hd_cinema_walk_lift(unsigned phase){
 phase&=7u;
 return phase==6u?2:phase>=5u?1:0;
}
static inline HdCinemaWalkFoot hd_cinema_walk_foot(HdCinemaWalkPose pose,unsigned leg){
 unsigned phase=(pose.phase+(leg?4u:0u))&7u;
 int forward=phase<=4u?2-(int)phase:(int)phase-6;
 return (HdCinemaWalkFoot){pose.x+pose.direction*forward,
                          pose.foot-1-hd_cinema_walk_lift(phase)};
}
static inline int hd_walk_visible(HdCinemaWalkPose pose){
 return pose.x>=-9&&pose.x<=248;
}
static void hd_cinema_walk_draw(uint8_t *p,HdCinemaWalkPose pose){
 if(!hd_walk_visible(pose))return;
 int x=pose.x,foot=pose.foot,d=pose.direction;
 int bob=(pose.phase==2u||pose.phase==6u)?1:0;
 int hip=foot-10-bob;
 unsigned coat=pose.style?HD_LEAF_DARK:HD_STONE_DARK;
 unsigned cuff=pose.style?HD_LEAF:HD_ROAD_COOL;
 unsigned highlight=pose.style?HD_COPPER:HD_ROAD_LIGHT;
 hd_ellipse(p,x,foot,8,2,HD_SHADOW);
 for(unsigned leg=0;leg<2u;leg++){
  HdCinemaWalkFoot shoe=hd_cinema_walk_foot(pose,leg);
  int hx=x+(leg?1:-1),ky=(hip+shoe.y)/2;
  int kx=(hx+shoe.x)/2+d;
  hd_line(p,hx,hip,kx,ky,leg?HD_STONE_DARK:HD_ROAD_COOL);
  hd_line(p,kx,ky,shoe.x,shoe.y,HD_INK);
  hd_rect(p,shoe.x+(d<0?-2:0),shoe.y,3,1,HD_INK);
 }
 /* Mirrored shoulders and head; a moving cuff, satchel or rain scarf
    makes the two commuters distinguishable without adding sprite data. */
 hd_rect(p,x-4,foot-18-bob,8,10,coat);
 hd_line(p,x-4,foot-17-bob,x-4,foot-10-bob,highlight);
 HdCinemaWalkFoot swing=hd_cinema_walk_foot(pose,1u);
 int hand=x+(swing.x-x)/2-d,elbow=(x+hand)/2;
 hd_line(p,x-d,foot-16-bob,elbow,foot-13-bob,cuff);
 hd_line(p,elbow,foot-13-bob,hand,foot-10-bob,cuff);
 hd_pixel(p,hand,foot-10-bob,HD_SKIN);
 hd_rect(p,x-2,foot-21-bob,5,4,HD_SKIN);
 hd_ellipse(p,x-d,foot-22-bob,3,4,HD_HAIR);
 hd_rect(p,x+(d<0?-4:1),foot-23-bob,4,4,HD_SKIN);
 hd_pixel(p,x+d*4,foot-22-bob,HD_INK);
 if(pose.style){
  hd_rect(p,x-3,foot-19-bob,7,2,HD_RED_SHADE);
  hd_line(p,x-d*2,foot-17-bob,x-d*4,foot-14-bob,HD_RED);
 }else{
  hd_line(p,x+d*2,foot-17-bob,x-d*2,foot-10-bob,HD_COPPER);
  hd_rect(p,x+(d<0?1:-4),foot-13-bob,4,5,HD_BARK);
 }
}
static void hd_cinema_passer_draw(uint8_t *p,unsigned t){
 hd_cinema_walk_draw(p,hd_cinema_walk_pose(t,0u));
}
static inline void hd_cinema_crowd_draw(uint8_t *p,unsigned t){
 /* The farther pedestrian is painted first. Both remain behind the
    bistro table and the principal actors. Each resets fully offscreen. */
 hd_cinema_walk_draw(p,hd_cinema_walk_pose(t,1u));
 hd_cinema_passer_draw(p,t);
}
