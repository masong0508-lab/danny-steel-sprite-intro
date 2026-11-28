#pragma once
#include "hd_montage_cars.h"
#include "hd_render_copy.h"
/* Nine immutable street/actor plates; cars remain separately animated.
   One byte per relevant pixel encodes cast shadow and foreground occlusion. */
#define POT_TRAFFIC_PAN_FRAMES ((CINE_OPEN_TRAFFIC_TICKS+9u)/10u)
#define POT_TRAFFIC_MASK_Y 60u
#define POT_TRAFFIC_MASK_ROWS 50u
#define POT_TRAFFIC_MASK_BYTES (POT_TRAFFIC_MASK_ROWS*HD_W)
#define POT_TRAFFIC_PLATE_BYTES (135u*HD_W)
#define POT_TRAFFIC_BANK_BYTES (POT_TRAFFIC_PAN_FRAMES*(POT_TRAFFIC_PLATE_BYTES+POT_TRAFFIC_MASK_BYTES))
#define POT_TRAFFIC_BANK_LIMIT 409600u
_Static_assert(POT_TRAFFIC_BANK_BYTES<=POT_TRAFFIC_BANK_LIMIT,"traffic plate ROM budget");
/* 3791 provides hood, glasses, strap, sign and sunlight; full walking
   poses are authored, not claimed to be traced from a close-up. */
static inline int montage_ease(unsigned n,unsigned d){
 if(n>=d)return 256;
 unsigned f=n*256u/d;return (int)((f*f*(768u-2u*f)+32768u)>>16);
}
static inline void montage_poly(uint8_t *p,int x,int y,const PotPoint *shape,unsigned n,unsigned ink){
 PotPoint q[8];if(n>8u)return;
 for(unsigned i=0;i<n;i++)q[i]=(PotPoint){shape[i].x+x,shape[i].y+y};
 pot_shape(p,q,n,ink);
}
static inline void montage_street(uint8_t *p,int pan,int silhouette){
 hd_rect(p,0,0,240,135,26u);
 hd_rect(p,0,0,240,22,1u);hd_rect(p,0,22,240,26,26u);
 hd_ellipse(p,37-pan/3,13,33,3,HD_GLASS_LIT);
 hd_ellipse(p,114-pan/3,31,29,2,HD_GLASS_LIT);
 hd_ellipse(p,214-pan/3,8,27,2,HD_GLASS_LIT);
 for(int i=-1;i<6;i++){
  int x=i*48-pan,h=17+(i*i*7+17)%20,roof=62-h;
  hd_rect(p,x,roof,45,h+9,HD_STONE_DARK);
  unsigned wall=(i&1)?HD_PLASTER:HD_STONE;
  hd_rect(p,x+2,roof+3,41,h+4,wall);
  hd_rect(p,x+39,roof+3,4,h+4,HD_STONE_DARK);
  hd_rect(p,x,roof,45,3,HD_ROAD_COOL);
  hd_rect(p,x+1,roof+3,42,1,HD_STONE_LIT);
  hd_rect(p,x+4,roof+8,35,3,HD_STONE_DARK);
  hd_rect(p,x+5,roof+8,33,1,HD_PLASTER_LIT);
  for(int w=6;w<37;w+=12){
   int wh=h>24?9:5;
   hd_rect(p,x+w,roof+14,9,wh,HD_GLASS);
   hd_rect(p,x+w,roof+14,8,1,HD_REFLECT);
   hd_rect(p,x+w+4,roof+15,1,wh-1,HD_STONE_DARK);
   hd_rect(p,x+w-1,roof+14+wh,11,1,HD_STONE_LIT);
  }
  hd_rect(p,x+4,64,38,3,HD_BRICK_DARK);
  if(i&1){hd_rect(p,x+22,roof-5,5,5,HD_BRICK_DARK);
          hd_rect(p,x+21,roof-5,7,1,HD_STONE_LIT);}
 }
 /* Poles and the low utility line follow the actual street pan. */
 hd_line(p,18-pan,17,219-pan,22,HD_ROAD_COOL);
 hd_rect(p,19-pan,13,2,65,HD_STONE_DARK);
 hd_rect(p,218-pan,18,2,60,HD_STONE_DARK);
 hd_rect(p,15-pan,17,11,1,HD_STONE_DARK);
 hd_rect(p,214-pan,22,11,1,HD_STONE_DARK);
 hd_rect(p,0,70,240,10,HD_STONE);
 hd_rect(p,0,80,240,31,HD_ROAD_LIGHT);
 hd_rect(p,0,81,240,1,HD_STONE);
 hd_rect(p,0,109,240,1,HD_ROAD_COOL);
 hd_rect(p,0,110,240,2,HD_STONE_DARK);
 hd_rect(p,0,112,240,23,HD_PLASTER);
 hd_rect(p,0,112,240,2,HD_STONE_LIT);
 for(int i=-1;i<6;i++){
  int x=i*52-pan;
  hd_rect(p,x,95,25,1,HD_MORTAR);
  hd_line(p,x,114,x-16,134,HD_STONE);
 }
 if(silhouette){
  const PotPoint pole[4]={{0,79},{9,79},{79,135},{69,135}};
  montage_poly(p,153-pan,0,pole,4u,HD_ROAD_COOL);
  const PotPoint shade[4]={{0,0},{25,0},{59,56},{36,56}};
  montage_poly(p,70-pan,79,shade,4u,HD_ROAD_COOL);
 }
}
static inline void montage_hood(uint8_t *p,int x,int y,int turn,int dark){
 const PotPoint hood[8]={{-17,3},{-13,-12},{-3,-20},{9,-14},{16,-4},{19,16},{9,25},{-15,19}};
 montage_poly(p,x,y,hood,8u,dark?HD_ROAD:HD_GOLD);
 const PotPoint rim[6]={{-16,3},{-12,-11},{-3,-18},{-7,-6},{-12,7},{-10,18}};
 montage_poly(p,x,y,rim,6u,dark?HD_COPPER:HD_LAMP);
 /* Profile turns toward camera; the visible far cheek and lens
    gradually expand rather than translating a fixed front-facing mask. */
 int narrow=turn>2?turn-2:0;
 PotPoint face[7]={{-8+narrow,-6},{6,-8},{12,-1},{12,8},{7,15},{-2+narrow/2,15},{-9+narrow,7}};
 montage_poly(p,x+turn/2,y,face,7u,dark?HD_INK:HD_SKIN);
 PotPoint glasses[6]={{-10+narrow,-4},{8,-6},{13,-3},{12,3},{3,6},{-9+narrow,3}};
 montage_poly(p,x+turn/2,y,glasses,6u,HD_INK);
 hd_line(p,x-7+narrow+turn/2,y-3,x+7+turn/2,y-5,dark?HD_STONE_DARK:HD_REFLECT);
 PotPoint beard[5]={{-7+narrow,6},{0,9},{11,6},{7,15},{-2+narrow/2,15}};
 montage_poly(p,x+turn/2,y,beard,5u,dark?HD_ROAD:HD_HAIR);
 if(!dark)hd_pixel(p,x+10+turn/2,y+5,HD_SKIN_LIT);
 hd_rect(p,x+12,y-1,3,8,HD_INK);
 if(!dark)hd_pixel(p,x+13,y+1,HD_ROAD_COOL);
}
static inline void montage_figure(uint8_t *p,int x,int foot,unsigned gait,int turn,int dark,int dip){
 int stride=dark?5:0,bob=0,lift_l=0,lift_r=0;
 if(!dark){
  unsigned ph=gait&31u;
  stride=ph<8u?(int)ph:ph<24u?16-(int)ph:(int)ph-32;
  unsigned arc=(ph&15u)<8u?(ph&7u):15u-(ph&15u);
  bob=(int)arc/4;
  if(ph<16u)lift_l=(int)arc/2;
  else lift_r=(int)arc/2;
 }
 int shoulder=foot-70+bob,hip=foot-39+bob,head=foot-92+bob;
 unsigned base=dark?HD_INK:HD_ROAD,lit=dark?HD_ROAD_COOL:HD_STONE_DARK;
 hd_ellipse(p,x,foot,17,2,HD_SHADOW);
 pot_jointed(p,(PotPoint){x-5,hip},(PotPoint){x-7-stride/2,foot-19-lift_l},
              (PotPoint){x-8-stride,foot-4-lift_l},12,10,6,base,lit,HD_ROAD,3u);
 pot_jointed(p,(PotPoint){x+4,hip},(PotPoint){x+6+stride/2,foot-20-lift_r},
              (PotPoint){x+8+stride,foot-4-lift_r},13,10,7,base,lit,HD_ROAD,3u);
 hd_rect(p,x-12-stride,foot-4-lift_l,12,4,HD_INK);
 hd_rect(p,x+5+stride,foot-4-lift_r,12,4,HD_INK);
 hd_rect(p,x-11-stride,foot-1-lift_l,10,1,HD_STONE_DARK);
 hd_rect(p,x+6+stride,foot-1-lift_r,10,1,HD_STONE_DARK);
 const PotPoint body[7]={{-12,-1},{11,-3},{16,8},{13,27},{7,37},{-13,32},{-16,11}};
 montage_poly(p,x,shoulder,body,7u,dark?HD_INK:HD_GOLD);
 const PotPoint cloth[6]={{-10,1},{-2,-1},{5,10},{5,31},{-7,32},{-13,20}};
 montage_poly(p,x,shoulder,cloth,6u,dark?HD_ROAD:HD_LAMP);
 pot_jointed(p,(PotPoint){x-11,shoulder+4},(PotPoint){x-20-stride/2,shoulder+21},
              (PotPoint){x-11-stride,shoulder+31},12,9,6,base,lit,HD_ROAD,3u);
 pot_jointed(p,(PotPoint){x+10,shoulder+6},(PotPoint){x+21,shoulder+16+dip/2},
              (PotPoint){x+28,shoulder+6+dip},11,8,5,base,lit,HD_ROAD,3u);
 hd_ellipse(p,x+28,shoulder+6+dip,3,3,dark?HD_INK:HD_SKIN);
 hd_line(p,x-7,shoulder+1,x+10,hip,HD_INK);hd_line(p,x-5,shoulder+1,x+12,hip,HD_INK);
 hd_rect(p,x+5,hip-5,13,12,HD_INK);hd_rect(p,x+7,hip-4,9,2,HD_ROAD_COOL);
 montage_hood(p,x,head,turn,dark);
}
static inline void montage_board(uint8_t *p,int grip,int y,int dip,int dark){
 /* In daylight the board fully hides the solar disc before the flick.
    Shadow pose keeps a slightly lower, shoulder-level edge. */
 int raise=dark?0:10;
 PotPoint q[4]={{grip-15,y-30-raise},{grip+76,y-42-raise+dip/3},{grip+82,y-12+dip/3},{grip-11,y+2}};
 PotPoint tip[3]={q[1],{grip+97,y-25-raise/2+dip/3},q[2]};
 pot_shape(p,q,4u,dark?HD_ROAD:HD_PAPER);pot_shape(p,tip,3u,dark?HD_INK:HD_PLASTER_LIT);
 pot_shape_edge(p,q,4u,dark?HD_INK:HD_STONE_DARK);
 if(!dark){
  pot_sign_print(p,q,2u);
  hd_line(p,q[1].x,q[1].y,q[2].x,q[2].y,HD_STONE_LIT);
 }else hd_line(p,q[0].x,q[0].y,q[1].x,q[1].y,HD_STONE_DARK);
}
static inline void pot_montage_walk(uint8_t *p,unsigned tick){
 if(tick>=CINE_OPEN_SUN_TICKS)tick=CINE_OPEN_SUN_TICKS-1u;
 int pan=(int)(tick/4u),x=72+(int)(tick/8u),foot=130;
 int dip=tick<82u?0:33*montage_ease(tick-82u,36u)/256;
 int turn=10-8*montage_ease(tick,92u)/256;
 montage_street(p,pan,0);
 hd_ellipse(p,170,26,18,15,HD_PLASTER_LIT);hd_ellipse(p,170,26,10,9,HD_PAPER);hd_ellipse(p,170,26,5,5,20u);
 int bob=(int)((tick&15u)<8u?(tick&7u):15u-(tick&15u))/4;
 montage_board(p,x+28,foot-64+bob+dip,dip,0);
 montage_figure(p,x,foot,tick,turn,0,dip);
 if(tick>=118u){
  int spread=(int)(tick-118u);
  hd_ellipse(p,170,26,22+spread*7,18+spread*5,HD_PAPER);
  hd_ellipse(p,170,26,12+spread*3,11+spread*2,20u);
  if(tick>=130u)hd_rect(p,0,0,240,135,20u);
 }
 hd_rect(p,0,135,240,25,HD_INK);
}
static inline unsigned montage_shadow_ink(unsigned ink){
 switch(ink){
 case HD_PAPER:return HD_STONE;
 case HD_STONE_LIT:return HD_STONE_DARK;
 case HD_GLASS_LIT:return HD_GLASS;
 case HD_STONE:case HD_PLASTER_LIT:case HD_PLASTER:return HD_ROAD_COOL;
 case HD_RED:return HD_RED_SHADE;
 default:return ink;
 }
}
static inline unsigned montage_shadow_at(unsigned pixel){
 return pixel==HD_SHADOW||pixel==HD_ROAD_COOL;
}
static inline void montage_car(uint8_t *p,const uint8_t *art,int x,int y,unsigned small,const uint8_t *mask){
 int w=small?MONTAGE_CAR_W/2:MONTAGE_CAR_W,h=small?MONTAGE_CAR_H/2:MONTAGE_CAR_H;
 int l=x<0?-x:0,r=x+w>240?240-x:w;if(l>=r)return;
 for(int row=0;row<h;row++){
  int sy=y+row;if(sy<0||sy>=135)continue;
  const uint8_t *src=art+(small?row*2:row)*MONTAGE_CAR_W+(small?l*2:l);
  uint8_t *out=p+sy*HD_W+x+l;
  const uint8_t *m=mask?mask+(sy-(int)POT_TRAFFIC_MASK_Y)*HD_W+x+l:0;
  unsigned step=small?2u:1u;
  /* Cached per-pixel flags reproduce the complete original sign,
     torso and utility shadows AND foreground occlusion, not a strip. */
  if(m){
   for(int col=l;col<r;col++,out++,m++,src+=step){
    unsigned ink=*src,flags=*m;
    if(ink&&!(flags&2u))*out=(uint8_t)((flags&1u)?montage_shadow_ink(ink):ink);
   }
  }else{
   for(int col=l;col<r;col++,out++,src+=step)
    if(*src)*out=(uint8_t)(montage_shadow_at(*out)?montage_shadow_ink(*src):*src);
  }
 }
}
static inline int montage_car_x(unsigned tick,unsigned phase,unsigned period,unsigned width){
 return -(int)width-2+(int)(((tick+phase)%period)*(240u+2u*width+4u)/period);
}
static inline void montage_traffic_back(uint8_t *p,int pan){
 int x=62-pan/2;
 montage_street(p,pan,1);
 const PotPoint signshadow[5]={{-25,-25},{20,-30},{57,-15},{31,-6},{-13,-10}};
 const PotPoint torsoshadow[6]={{-5,-13},{14,-11},{24,10},{13,30},{-1,34},{-8,10}};
 const PotPoint legshadow[6]={{-1,20},{16,20},{3,57},{-7,57},{1,31},{-18,57}};
 montage_poly(p,x+33,96,signshadow,5u,HD_SHADOW);montage_poly(p,x+33,96,torsoshadow,6u,HD_SHADOW);
 montage_poly(p,x+33,96,legshadow,6u,HD_SHADOW);
}
static inline void montage_traffic_foreground(uint8_t *p,int pan){
 int x=62-pan/2;
 montage_board(p,x+28,66,0,1);montage_figure(p,x,130,0u,4,1,0);
}
static inline void montage_traffic_cars(uint8_t *p,unsigned tick,const uint8_t *mask){
 /* Shared far-lane period and separated offsets prevent overlaps.
    Near lane begins below far-lane sprites. This makes independently
    moving cars and the shadow lookup exact and repeatable. */
 montage_car(p,montage_white_suv,montage_car_x(tick,34u,101u,34u),65,1u,mask);
 montage_car(p,montage_sedan_side,montage_car_x(tick,78u,101u,34u),65,1u,mask);
 montage_car(p,montage_sedan_rear,montage_car_x(tick,22u,92u,68u),80,0u,mask);
}
static inline void pot_montage_traffic_reference(uint8_t *p,unsigned tick){
 int pan=(int)(tick/10u);
 montage_traffic_back(p,pan);montage_traffic_cars(p,tick,0);
 montage_traffic_foreground(p,pan);hd_rect(p,0,135,240,25,HD_INK);
}
static inline void pot_montage_traffic_from_cache(uint8_t *p,unsigned tick,const uint8_t *bank){
 unsigned pan=tick/10u;
 const uint8_t *mask=bank+POT_TRAFFIC_PAN_FRAMES*POT_TRAFFIC_PLATE_BYTES+pan*POT_TRAFFIC_MASK_BYTES;
 hd_render_copy(p,bank+pan*POT_TRAFFIC_PLATE_BYTES,POT_TRAFFIC_PLATE_BYTES);
 montage_traffic_cars(p,tick,mask);hd_rect(p,0,135,240,25,HD_INK);
}
static inline void pot_montage_traffic(uint8_t *p,unsigned tick){
 if(tick>=CINE_OPEN_TRAFFIC_TICKS)tick=CINE_OPEN_TRAFFIC_TICKS-1u;
#if defined(DANNY_OPENING_CACHE) && defined(__arm__) && !defined(HOST_TEST)
 extern const uint8_t pot_traffic_cache_bytes[];
 pot_montage_traffic_from_cache(p,tick,pot_traffic_cache_bytes);
#else
 pot_montage_traffic_reference(p,tick);
#endif
}
static inline void pot_montage_draw(uint8_t *p,unsigned tick){
 if(tick<CINE_OPEN_SUN_TICKS){
#if defined(DANNY_OPENING_CACHE) && defined(__arm__) && !defined(HOST_TEST)
  extern const uint32_t pot_montage_cache_words[];
  if(pot_picture_unpack(p,pot_montage_cache_words,tick/2u,POT_MONTAGE_FRAMES,POT_MONTAGE_LIMIT))return;
#endif
  pot_montage_walk(p,tick);
 }else pot_montage_traffic(p,tick-CINE_OPEN_SUN_TICKS);
}
