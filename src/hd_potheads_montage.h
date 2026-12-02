#pragma once
#include "hd_montage_trace.h"
#include "hd_render_copy.h"
/* General polygon painter for the simplified source contours. All
   long paths are clipped to the film; no extra framebuffer. The
   camera path is baked and the street plates are generated offline. */
enum { MONTAGE_CAST_SHADOW=64 };
static unsigned montage_ground_shade(unsigned material,int edge){
 switch(material){
  case HD_PLASTER:return edge?HD_STONE_DARK:HD_ROAD;
  case HD_STONE:return edge?HD_ROAD_COOL:HD_WET;
  case HD_CHALK:return edge?HD_STONE:HD_ROAD_COOL;
  case HD_STONE_LIT:return edge?HD_MORTAR:HD_ROAD_LIGHT;
  case HD_PAPER:case HD_PLASTER_LIT:return edge?HD_STONE_LIT:HD_MORTAR;
  case HD_STONE_DARK:return edge?HD_ROAD:HD_SHADOW;
  default:return material;
 }
}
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
  for(unsigned i=0;i+1u<used;i+=2u){
   int left=hits[i],right=hits[i+1u];
   if(ink!=MONTAGE_CAST_SHADOW){hd_rect(p,left,y,right-left+1,1,ink);continue;}
   int first=left<0?0:left,last=right>=HD_W?HD_W-1:right;
   for(int x=first;x<=last;x++){
    uint8_t *pixel=&p[y*HD_W+x];
    *pixel=(uint8_t)montage_ground_shade(*pixel,y<106&&(x==left||x==right));
   }
  }
 }
}
static inline int montage_mix(int a,int b,unsigned n,unsigned d){
 return a+((b-a)*(int)n+(b>=a?(int)d/2:-(int)d/2))/(int)d;
}
static MontageKey montage_track(const MontageKey *keys,unsigned n,unsigned t){
 unsigned i=0;
 if(t<=(unsigned)keys[0].tick)return keys[0];
 while(i+1u<n&&t>(unsigned)keys[i+1u].tick)i++;
 MontageKey a=keys[i];
 if(i+1u==n)return a;
 MontageKey b=keys[i+1u];
 unsigned d=(unsigned)(b.tick-a.tick),k=t-(unsigned)a.tick;
 return (MontageKey){(int)t,montage_mix(a.x,b.x,k,d),montage_mix(a.y,b.y,k,d),
                     montage_mix(a.a,b.a,k,d),montage_mix(a.b,b.b,k,d)};
}
static MontageKey montage_camera(unsigned t){
 return montage_track(montage_walk_keys,sizeof montage_walk_keys/sizeof montage_walk_keys[0],t);
}
static inline PotPoint montage_project(MontageKey k,int x,int y){
 return (PotPoint){k.x+pot_set_round((x-125)*k.a-(y-40)*k.b,256),
                   k.y+pot_set_round((x-125)*k.b+(y-40)*k.a,256)};
}
/* The camera is registered to picture 70. The early side view is an
   authored matching pose: each landmark travels to its corresponding
   point on that reference as Danny turns, independently of the zoom. */
static unsigned montage_profile_weight(unsigned frame){
 if(frame<=21u)return 256u;
 if(frame>=70u)return 0u;
 unsigned t=(frame-21u)*256u/49u;
 return 256u-(t*t*(768u-2u*t)+32768u)/65536u;
}
static PotPoint montage_profile_point(unsigned path,unsigned i,int x,int y){
 static const PotPoint opening[]={{108,27},{110,21},{116,17},{133,18},{145,25},{151,33},{154,46},{151,63},{144,74},{133,79},{112,76},{99,64},{96,46}};
 static const PotPoint cheek[]={{105,27},{110,23},{115,21},{128,20},{139,24},{146,31},{149,39},{150,50},{149,60},{144,69},{136,76},{125,79},{113,78},{106,74},{100,68},{98,62},{94,53},{99,41},{100,33}};
 static const PotPoint nose[]={{102,39},{102,44},{98,52},{89,51},{90,48}};
 static const PotPoint nostril[]={{92,48},{97,49},{96,51},{91,50}};
 static const PotPoint rims[]={{98,29},{99,25},{101,24},{105,25},{118,25},{129,27},{132,30},{129,38},{121,42},{111,42},{105,39},{103,34},{102,39},{100,41},{97,40},{96,35}};
 static const PotPoint near_lens[]={{105,28},{116,27},{128,29},{127,36},{120,40},{109,40},{104,35}};
 static const PotPoint far_lens[]={{98,28},{100,26},{102,27},{102,34},{100,38},{98,38},{97,34}};
 static const PotPoint far_reflection[]={{99,27},{100,26},{102,27},{101,29},{98,30}};
 static const PotPoint near_reflection[]={{105,28},{118,27},{126,29},{124,31},{106,30}};
 switch(path){
  case 17:return opening[i];case 18:return cheek[i];
  case 29:return nose[i];case 30:return nostril[i];case 31:return rims[i];
  case 32:return far_lens[i];case 33:return near_lens[i];
  case 34:return far_reflection[i];case 35:return near_reflection[i];
 }
 if(path>=19u&&path<=28u){
  /* Foreshorten the far cheek. Give the mouth and chin a different
     depth from the glasses as the near cheek comes into view. */
  int u=x<129?99+pot_set_round((x-104)*10,25):109+pot_set_round((x-129)*34,22);
  if(path==27u||path==28u)u-=7;
  return (PotPoint){u,y-1};
 }
 if(path==36u||path==37u)return (PotPoint){x-2,y-2};
 if(y<95&&path>=7u){
  int weight=95-y;
  x+=pot_set_round((125-x)*weight,310);
  y-=pot_set_round(weight,27);
 }
 return (PotPoint){x,y};
}
static PotPoint montage_turn_point(MontageKey k,PotPoint profile,PotPoint front,unsigned weight){
 return montage_project(k,montage_mix(front.x,profile.x,weight,256u),
                          montage_mix(front.y,profile.y,weight,256u));
}
static void montage_turn_detail(uint8_t *p,MontageKey k,const PotPoint *profile,
                                const PotPoint *front,unsigned n,unsigned weight,unsigned ink){
 PotPoint q[12];for(unsigned j=0;j<n;j++)q[j]=montage_turn_point(k,profile[j],front[j],weight);
 montage_trace_poly(p,q,n,ink);
}
static void montage_actor_trace(uint8_t *p,MontageKey k,unsigned frame){
 const uint8_t *a=montage_actor_paths;
 unsigned weight=montage_profile_weight(frame);
 for(unsigned path=0;*a;path++){
  unsigned n=*a++,ink=*a++;
  PotPoint q[32];if(n>32u)return;
  for(unsigned i=0;i<n;i++){
   int x=*a++,y=*a++;
   q[i]=montage_turn_point(k,montage_profile_point(path,i,x,y),(PotPoint){x,y},weight);
  }
  montage_trace_poly(p,q,n,ink);
  if(path==18u){
   /* The connected cheek plane separates skin from the hood lining. */
   const PotPoint profile[]={{102,38},{121,34},{141,39},{139,51},{128,62},{112,63},{101,55},{98,49}};
   const PotPoint front[]={{109,37},{127,35},{145,41},{145,51},{137,57},{118,58},{111,54},{107,46}};
   montage_turn_detail(p,k,profile,front,8u,weight,22u);
  }
  if(path==35u){
   const PotPoint profile[]={{127,28},{148,34},{150,39},{145,38},{128,32}};
   const PotPoint front[]={{145,30},{151,38},{151,42},{148,40},{145,34}};
   montage_turn_detail(p,k,profile,front,5u,weight,HD_INK);
  }
 }
 const PotPoint cable[]={{150,66},{156,78},{165,92},{174,110},{182,129},{184,135}};
 PotPoint last={0,0};
 for(unsigned i=0;i<sizeof cable/sizeof cable[0];i++){
  PotPoint v=cable[i],side={v.x-(i==0u?2:i==1u?4:i==2u?3:0),v.y-(i==0u?2:0)};
  PotPoint next=montage_turn_point(k,side,v,weight);
  if(i)hd_line(p,last.x,last.y,next.x,next.y,54u);
  last=next;
 }
}
static inline PotPoint montage_board_uv(const PotPoint q[4],int u,int v){
 /* Affine rectangle, intentionally camera-cropped. Rotate the print
    180 degrees to match the inverted lettering in the reference. */
 return (PotPoint){q[2].x+pot_set_round((q[3].x-q[2].x)*u,64)+pot_set_round((q[1].x-q[2].x)*v,26),
                   q[2].y+pot_set_round((q[3].y-q[2].y)*u,64)+pot_set_round((q[1].y-q[2].y)*v,26)};
}
static void montage_board_trace(uint8_t *p,unsigned tick){
 MontageKey k=montage_track(montage_board_keys,sizeof montage_board_keys/sizeof montage_board_keys[0],tick);
 /* Virtual corners extend the measured rim behind Danny and beyond the
    original crop; the whole texture remains on one rigid card plane. */
 const PotPoint ref[4]={{-14,119},{246,19},{297,151},{37,251}};
 PotPoint q[4];for(unsigned i=0;i<4u;i++)q[i]=montage_project(k,ref[i].x,ref[i].y);
 const PotPoint material[4]={{-150,171},{600,-117},{702,147},{-48,435}};
 PotPoint face[4];for(unsigned i=0;i<4u;i++)face[i]=montage_project(k,material[i].x,material[i].y);
 pot_shape(p,face,4u,57u);
 PotPoint rim[4]={face[0],face[1],montage_project(k,601,-114),montage_project(k,-149,174)};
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
 hd_rect(p,0,0,240,135,26u);
 hd_rect(p,0,0,240,38,1u);
 hd_rect(p,0,85,240,50,2u);
 /* The first camera crop contains only sky behind the board. The
    parking-lot horizon enters later as the camera pulls back. */
 unsigned f=tick/2u;
 int horizon=f<20u?155:f<42u?montage_mix(126,91,f-20u,22u):
             f<70u?montage_mix(91,77,f-42u,28u):77;
 int drift=f<20u?0:(k.x-125)/4;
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
 if(f>=73u){
  /* Viewed over the top cardboard rim. At first even the bright core is
     under its opaque edge. The pullback opens a slit before the flash. */
  int sx=montage_mix(100,82,f-73u,16u),sy=montage_mix(84,73,f-73u,16u);
  hd_line(p,sx-9,sy+2,sx+8,sy-2,15u);
  hd_ellipse(p,sx,sy,5,4,15u);
  hd_ellipse(p,sx,sy,3,2,20u);
 }
}
static void montage_early_costume(uint8_t *p,unsigned frame){
 /* Only these cropped yellow edges are observed before the face enters.
    Do not extrapolate an unseen head from the later portrait. */
 static const uint8_t left[8]={100,93,84,74,66,55,43,31};
 static const uint8_t foot[8]={29,34,40,45,51,59,67,75};
 PotPoint hem[3]={{0,left[frame]},{foot[frame],134},{0,134}};
 montage_trace_poly(p,hem,3u,HD_GOLD);
 PotPoint lit[3]={{0,left[frame]+3},{foot[frame]-4,134},{0,134}};
 montage_trace_poly(p,lit,3u,HD_LAMP);
 hd_line(p,0,left[frame],foot[frame],134,18u);
}
static void montage_backlight(uint8_t *p,unsigned frame){
 if(frame<78u)return;
 /* Quantized veiling glare changes material values, never their
    contours. Four restrained native palette ramps preserve dark lenses
    and beard against the hood without a checkerboard over the face. */
 static const uint8_t lift[5][64]={
  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63},
  {32,1,2,4,36,5,6,7,36,5,10,11,52,13,14,15,16,17,18,21,20,33,22,23,40,25,26,27,28,36,30,31,39,8,36,32,37,5,38,8,40,23,42,43,44,35,46,25,48,1,42,12,52,53,14,55,0,38,58,41,60,61,14,63},
  {39,2,2,36,9,57,10,61,9,5,10,53,11,13,23,15,22,1,7,39,20,8,44,31,8,49,26,27,10,37,44,22,8,36,37,39,37,5,38,8,8,43,22,6,10,24,46,37,2,1,42,52,11,13,14,55,34,38,16,41,60,61,14,18},
  {8,2,2,37,5,57,10,61,5,57,10,53,11,13,43,15,60,1,7,8,20,36,44,31,8,1,26,38,10,5,44,44,8,37,5,8,5,57,38,37,43,31,60,6,10,39,61,37,2,48,22,36,11,13,43,55,34,38,16,43,61,55,43,7},
  {8,2,2,5,57,38,10,55,5,38,55,13,53,55,31,15,60,2,61,9,20,9,10,6,9,48,2,38,10,5,10,10,9,5,5,36,57,57,55,5,43,6,60,10,55,8,55,27,2,2,22,37,53,13,43,15,34,38,60,31,61,55,31,7}
 };
 /* Lens veiling light lifts the whole image once the sun clears the
    hood. It must not paint concentric discs or a stipple over the face. */
 unsigned level=frame<81u?frame-77u:frame>=87u?4u:3u;
 for(unsigned i=0;i<135u*HD_W;i++)p[i]=lift[level][p[i]];

}
static inline void pot_montage_walk(uint8_t *p,unsigned tick){
 if(tick>=CINE_OPEN_SUN_TICKS)tick=CINE_OPEN_SUN_TICKS-1u;
 tick&=~1u; /* Each source picture occupies two video ticks. */
 MontageKey k=montage_camera(tick);
 unsigned frame=tick/2u;
 montage_daylight(p,k,tick);
 montage_board_trace(p,tick);
 if(frame<8u)montage_early_costume(p,frame);
 else montage_actor_trace(p,k,frame);
 /* Backlighting from the reference's final frames, with one motivated
    flash. Keep the subtitle strip intact, no repeating strobe. */
 montage_backlight(p,frame);
 if(tick>=CINE_OPEN_SUN_TICKS-2u)hd_rect(p,0,0,240,135,20u);
 hd_rect(p,0,135,240,25,HD_INK);
}
#include "hd_montage_traffic.h"
static inline void pot_montage_draw(uint8_t *p,unsigned tick){
 if(tick<CINE_OPEN_SUN_TICKS){
#if defined(DANNY_OPENING_CACHE) && defined(__arm__) && !defined(HOST_TEST)
  extern const uint32_t pot_montage_cache_words[];
  extern const uint8_t pot_montage_cache_end[];
  unsigned bytes=(unsigned)((uintptr_t)pot_montage_cache_end-(uintptr_t)pot_montage_cache_words);
  if(pot_picture_unpack(p,pot_montage_cache_words,bytes,tick/2u,POT_MONTAGE_FRAMES,POT_MONTAGE_LIMIT))return;
#endif
  pot_montage_walk(p,tick);
 }else pot_montage_traffic(p,tick-CINE_OPEN_SUN_TICKS);
}
