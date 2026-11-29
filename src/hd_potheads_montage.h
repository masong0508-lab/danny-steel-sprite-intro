#pragma once
#include "hd_montage_cars.h"
#include "hd_montage_trace.h"
#include "hd_render_copy.h"
/* Nine static source-guided pavement plates; cars are independent
   moving sprites. Mask covers their actual top-of-frame road lanes. */
#define POT_TRAFFIC_PAN_FRAMES ((CINE_OPEN_TRAFFIC_TICKS+9u)/10u)
#define POT_TRAFFIC_MASK_Y 0u
#define POT_TRAFFIC_MASK_ROWS 50u
#define POT_TRAFFIC_MASK_BYTES (POT_TRAFFIC_MASK_ROWS*HD_W)
#define POT_TRAFFIC_PLATE_BYTES (135u*HD_W)
#define POT_TRAFFIC_BANK_BYTES (POT_TRAFFIC_PAN_FRAMES*(POT_TRAFFIC_PLATE_BYTES+POT_TRAFFIC_MASK_BYTES))
#define POT_TRAFFIC_BANK_LIMIT 409600u
_Static_assert(POT_TRAFFIC_BANK_BYTES<=POT_TRAFFIC_BANK_LIMIT,"traffic plate ROM budget");

/* General polygon painter for the simplified source contours. All
   long paths are clipped to the film; no extra framebuffer. The
   camera path is baked and the street plates are generated offline. */
static void montage_trace_poly(uint8_t *p,const PotPoint *v,unsigned n,unsigned ink){
 if(n<3u||n>32u)return;
 int lo=135,hi=-1;
 for(unsigned i=0;i<n;i++){if(v[i].y<lo)lo=v[i].y;if(v[i].y>hi)hi=v[i].y;}
 if(lo<0)lo=0;
 if(hi>134)hi=134;
 for(int y=lo;y<=hi;y++){
  int hits[32];unsigned used=0;
  for(unsigned i=0;i<n;i++){
   PotPoint a=v[i],b=v[(i+1u)%n];
   if(a.y>b.y){PotPoint z=a;a=b;b=z;}
   if(y<a.y||y>=b.y)continue;
   int x=a.x+(b.x-a.x)*(2*(y-a.y)+1)/(2*(b.y-a.y));
   unsigned k=used;while(k&&hits[k-1u]>x){hits[k]=hits[k-1u];k--;}
   hits[k]=x;used++;
  }
  for(unsigned i=0;i+1u<used;i+=2u)hd_rect(p,hits[i],y,hits[i+1u]-hits[i]+1,1,ink);
 }
}
static inline int montage_mix(int a,int b,unsigned n,unsigned d){
 return a+((b-a)*(int)n+(b>=a?(int)d/2:-(int)d/2))/(int)d;
}
static MontageKey montage_camera(unsigned t){
 unsigned i=0,n=sizeof montage_walk_keys/sizeof montage_walk_keys[0];
 while(i+1u<n&&t>(unsigned)montage_walk_keys[i+1u].tick)i++;
 MontageKey a=montage_walk_keys[i];
 if(i+1u==n)return a;
 MontageKey b=montage_walk_keys[i+1u];
 unsigned d=(unsigned)(b.tick-a.tick),k=t-(unsigned)a.tick;
 return (MontageKey){(int)t,montage_mix(a.x,b.x,k,d),montage_mix(a.y,b.y,k,d),montage_mix(a.scale,b.scale,k,d)};
}
static inline PotPoint montage_project(MontageKey k,int x,int y){
 return (PotPoint){k.x+pot_set_round((x-125)*k.scale,256),
                   k.y+pot_set_round((y-40)*k.scale,256)};
}
static void montage_actor_trace(uint8_t *p,MontageKey k){
 const uint8_t *a=montage_actor_paths;
 while(*a){
  unsigned n=*a++,ink=*a++;
  PotPoint q[32];if(n>32u)return;
  for(unsigned i=0;i<n;i++){
   int x=*a++,y=*a++;
   q[i]=montage_project(k,x,y);
  }
  montage_trace_poly(p,q,n,ink);
 }
 /* Fine headphone cable and garment seam are on the same camera plane. */
 const PotPoint cable[]={{150,66},{156,78},{165,92},{174,110},{182,129},{184,135}};
 for(unsigned i=1;i<sizeof cable/sizeof cable[0];i++){
  PotPoint a=montage_project(k,cable[i-1u].x,cable[i-1u].y),
           b=montage_project(k,cable[i].x,cable[i].y);
  hd_line(p,a.x,a.y,b.x,b.y,54u);
 }
}
static inline PotPoint montage_board_uv(const PotPoint q[4],int u,int v){
 /* Affine rectangle, intentionally camera-cropped. Rotate the print
    180 degrees to match the inverted lettering in the reference. */
 return (PotPoint){q[2].x+pot_set_round((q[3].x-q[2].x)*u,64)+pot_set_round((q[1].x-q[2].x)*v,26),
                   q[2].y+pot_set_round((q[3].y-q[2].y)*u,64)+pot_set_round((q[1].y-q[2].y)*v,26)};
}
static void montage_board_trace(uint8_t *p,MontageKey k,unsigned tick){
 int dip=tick<91u?0:montage_mix(0,13,tick-91u>29u?29u:tick-91u,29u);
 const PotPoint ref[4]={{-14,142},{246,22},{305,155},{45,275}};
 PotPoint q[4];for(unsigned i=0;i<4u;i++)q[i]=montage_project(k,ref[i].x,ref[i].y+dip);
 pot_shape(p,q,4u,57u);
 PotPoint rim[4]={q[0],q[1],montage_project(k,249,28+dip),montage_project(k,-11,148+dip)};
 pot_shape(p,rim,4u,20u);
 /* A matte cardboard crease and edge highlight, not a flat arrow card. */
 for(unsigned t=0;t<3u;t++){
  int u=14+(int)t*18;
  PotPoint a=montage_board_uv(q,u,0),b=montage_board_uv(q,u,26);
  hd_line(p,a.x,a.y,b.x,b.y,37u);
  a=montage_board_uv(q,u+1,0);b=montage_board_uv(q,u+1,26);
  hd_line(p,a.x,a.y,b.x,b.y,38u);
 }
 for(int v=0;v<26;v++)for(int u=0;u<64;){
  char c=pot_sign_art[v][u];
  if(c!='X'&&c!='g'){u++;continue;}
  int end=u+1;while(end<64&&pot_sign_art[v][end]==c)end++;
  PotPoint tex[4]={montage_board_uv(q,u,v),montage_board_uv(q,end,v),
                   montage_board_uv(q,end,v+1),montage_board_uv(q,u,v+1)};
  pot_shape(p,tex,4u,c=='X'?56u:51u);u=end;
 }
}
static void montage_daylight(uint8_t *p,MontageKey k,unsigned tick){
 /* Low-angle street horizon and naturally backlit sky from 3791.
    Architectural signs are anonymized, and no real location is copied. */
 hd_rect(p,0,0,240,135,1u);
 hd_rect(p,0,38,240,97,26u);
 hd_rect(p,0,56,240,79,2u);
 int horizon=76+(k.y-40)/2,drift=(k.x-125)/4;
 hd_rect(p,0,horizon,240,135-horizon,34u);
 PotPoint roof[4]={{-15-drift,horizon+2},{93-drift,horizon-3},{98-drift,horizon+25},{-15-drift,horizon+29}};
 pot_shape(p,roof,4u,37u);
 hd_rect(p,9-drift,horizon+1,77,9,38u);
 hd_rect(p,14-drift,horizon+12,28,22,39u);
 hd_rect(p,45-drift,horizon+12,31,22,34u);
 hd_rect(p,49-drift,horizon+14,23,17,47u);
 hd_rect(p,11-drift,horizon+9,68,2,39u);
 hd_rect(p,0,horizon+34,240,135-horizon-34,33u);
 for(int i=0;i<3;i++){
  int x=3+i*26-drift;
  PotPoint car[6]={{x,horizon+31},{x+5,horizon+25},{x+17,horizon+24},{x+23,horizon+30},{x+25,horizon+38},{x,horizon+38}};
  pot_shape(p,car,6u,i==1?37u:29u);
  hd_rect(p,x+6,horizon+28,11,3,47u);
  hd_rect(p,x+3,horizon+35,4,4,56u);hd_rect(p,x+19,horizon+35,4,4,56u);
 }
 hd_line(p,26-drift,horizon-9,26-drift,horizon+22,39u);
 hd_line(p,25-drift,horizon-9,21-drift,horizon-11,39u);
 hd_line(p,54-drift,horizon-8,54-drift,horizon+4,39u);
 hd_line(p,88-drift,horizon-8,98-drift,horizon-5,39u);
 /* Utility wire and backlit, mostly clear sky. Sun emerges beside the
    hood with the camera movement and sign dip; no painted cartoon sun. */
 hd_line(p,162-drift,-8,199-drift,47,34u);
 int sx=k.x-(tick<100u?montage_mix(3,46,tick,100u):montage_mix(46,63,tick-100u,31u));
 int sy=45;
 hd_ellipse(p,sx,sy,49,42,26u);
 hd_ellipse(p,sx,sy,34,30,15u);
 if(tick>=76u)hd_ellipse(p,sx,sy,18+(int)(tick-76u)/5,16+(int)(tick-76u)/6,20u);
}
static inline void pot_montage_walk(uint8_t *p,unsigned tick){
 if(tick>=CINE_OPEN_SUN_TICKS)tick=CINE_OPEN_SUN_TICKS-1u;
 MontageKey k=montage_camera(tick);
 montage_daylight(p,k,tick);
 montage_board_trace(p,k,tick);
 montage_actor_trace(p,k);
 /* Backlighting from the reference's final frames, with one motivated
    flash. Keep the subtitle strip intact, no repeating strobe. */
 if(tick>=112u){
  int f=(int)(tick-112u),sx=k.x-58;
  hd_ellipse(p,sx,44,18+f*2,15+f*2,15u);
  hd_ellipse(p,sx,44,10+f,9+f,20u);
  if(tick>=124u){
   hd_ellipse(p,sx,44,45+(int)(tick-124u)*12,40+(int)(tick-124u)*8,20u);
  }
  if(tick>=130u)hd_rect(p,0,0,240,135,20u);
 }
 hd_rect(p,0,135,240,25,HD_INK);
}
static inline unsigned montage_shadow_ink(unsigned ink){
 switch(ink){
 case 20u:case HD_PAPER:return HD_STONE_LIT;
 case HD_STONE_LIT:case 57u:return HD_STONE;
 case HD_GLASS_LIT:return HD_GLASS;
 case HD_STONE:case HD_PLASTER_LIT:case HD_PLASTER:return HD_ROAD_COOL;
 case HD_RED:return HD_RED_SHADE;
 default:return ink;
 }
}
static inline unsigned montage_shadow_at(unsigned pixel){
 return pixel==21u||pixel==29u||pixel==HD_SHADOW;
}
static inline void montage_car(uint8_t *p,const uint8_t *art,int x,int y,unsigned small,const uint8_t *mask){
 int w=small?MONTAGE_CAR_W/2:MONTAGE_CAR_W,h=small?MONTAGE_CAR_H/2:MONTAGE_CAR_H;
 int l=x<0?-x:0,r=x+w>240?240-x:w;if(l>=r)return;
 for(int row=0;row<h;row++){
  int sy=y+row;if(sy<0||sy>=135)continue;
  const uint8_t *src=art+(small?row*2:row)*MONTAGE_CAR_W+(small?l*2:l);
  uint8_t *out=p+sy*HD_W+x+l;
  const uint8_t *m=mask&&sy<(int)(POT_TRAFFIC_MASK_Y+POT_TRAFFIC_MASK_ROWS)?
    mask+(sy-(int)POT_TRAFFIC_MASK_Y)*HD_W+x+l:0;
  unsigned step=small?2u:1u;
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
static inline int montage_traffic_x(unsigned tick,unsigned car){
 static const unsigned phase[3]={12u,44u,76u};
 return montage_car_x(tick,phase[car],96u,MONTAGE_CAR_W);
}
static void montage_traffic_back(uint8_t *p,int pan){
 unsigned n=(unsigned)pan;
 /* The actual downward-tilted asphalt-to-concrete composition.
    Ground plane covers nearly the entire source frame, not shopfronts. */
 hd_rect(p,0,0,240,135,43u);
 int c0=montage_mix(60,55,n,8),c1=montage_mix(60,59,n,8),c2=montage_mix(62,73,n,8),c3=montage_mix(67,88,n,8);
 PotPoint sidewalk[6]={{0,c0},{80,c1},{160,c2},{240,c3},{240,135},{0,135}};
 pot_shape(p,sidewalk,6u,57u);
 PotPoint kerb[8]={{0,c0-4},{80,c1-4},{160,c2-4},{240,c3-4},{240,c3+1},{160,c2+1},{80,c1+1},{0,c0+1}};
 pot_shape(p,kerb,8u,21u);
 for(int i=0;i<3;i++){
  PotPoint a=sidewalk[i],b=sidewalk[i+1];
  hd_line(p,a.x,a.y+2,b.x,b.y+2,20u);
  hd_line(p,a.x,a.y+4,b.x,b.y+4,38u);
 }
 /* Fine, stable native texture: irregular stone/road clusters, tied
    to world position and not to the animation frame. */
 uint32_t rng=0x3788u;
 for(unsigned i=0;i<720u;i++){
  rng=rng*1664525u+1013904223u;
  int x=(int)((rng>>16)%240u)-pan*2;
  rng=rng*1664525u+1013904223u;int y=(int)((rng>>16)%135u);
  if(x>=0&&x<240){
   unsigned base=p[y*240+x];
   if(base==43u||base==57u)hd_pixel(p,x,y,base==43u?((rng&1u)?37u:5u):((rng&1u)?38u:10u));
  }
 }
 int a=montage_mix(104,43,n,8),b=montage_mix(164,105,n,8);
 hd_line(p,a,c1+4,b,134,39u);hd_line(p,a+1,c1+5,b+1,134,20u);
 hd_line(p,195-pan*3,84,239-pan*3,115,38u);
 hd_ellipse(p,30-pan*2,37,5,2,37u);
 hd_ellipse(p,210-pan*2,112,5,2,43u);
 /* Actual long body and broad tilted board shadow, with real leg gap. */
 PotPoint shadow[31];
 for(unsigned i=0;i<31u;i++)shadow[i]=(PotPoint){
  montage_mix(montage_shadow_keys[0][i][0],montage_shadow_keys[1][i][0],n,8),
  montage_mix(montage_shadow_keys[0][i][1],montage_shadow_keys[1][i][1],n,8)};
 montage_trace_poly(p,shadow,31u,21u);
 /* The thin utility/roadside pole shadows cross the kerb and asphalt
    at the measured diagonal rather than a generic striped road. */
 int px=montage_mix(183,136,n,8),qx=montage_mix(239,175,n,8);
 PotPoint pole[4]={{px,0},{px+3,0},{qx+6,135},{qx,135}};
 pot_shape(p,pole,4u,21u);
 PotPoint farpole[4]={{px+31,0},{px+34,0},{240,67+pan*2},{240,61+pan*2}};
 pot_shape(p,farpole,4u,21u);
 /* Far edge traffic/road horizon occupies only the upper strip. */
 hd_rect(p,0,0,240,2,37u);
}
static inline void montage_traffic_foreground(uint8_t *p,int pan){
 /* The source is a cast shadow; there is no separate foreground person
    to occlude passing cars. Keep interface for the plate generator. */
 (void)p;(void)pan;
}
static inline void montage_traffic_cars(uint8_t *p,unsigned tick,const uint8_t *mask){
 /* Source-relative travel: the dominant silver rear three-quarter
    sedan and smaller background vehicles stay separated across the
    same procedural period, wrapping wholly outside the frame. */
 int x=montage_traffic_x(tick,0u);
 int y=-8+(x+MONTAGE_CAR_W+2)/16;
 montage_car(p,montage_sedan_rear,x,y,0u,mask);
 x=montage_traffic_x(tick,1u);
 montage_car(p,montage_sedan_side,x,-5+(x+MONTAGE_CAR_W+2)/22,1u,mask);
 x=montage_traffic_x(tick,2u);
 montage_car(p,montage_white_suv,x,-7+(x+MONTAGE_CAR_W+2)/24,1u,mask);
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
