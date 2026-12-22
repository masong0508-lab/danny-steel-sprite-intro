#include "hd_canvas.h"
#include "hd_world_atlas.h"
#include "hd_facade_art.h"
#include "hd_scene_geometry.h"
#include "hd_project_props.h"
#include "hd_road_material_rom.inc"
#include "hd_road_columns.inc"
#include "hd_ray_trace.h"
#include "hd_wall_shades.h"
#include "hd_floor_runs.inc"
#include "hd_floor_short_span.h"
#include "hd_floor_visibility.h"
#include "hd_skyline_rom.h"
#include "hd_extra_floor_atlas.h"
#include "hd_floor_material.inc"
#include "hd_projection.h"
#include "hd_world_mesh.h"
#include "hd_battle_location.h"
#include "story_brawl.h"
#include "hd_stone_rain.h"
#include "hd_floor_static.h"
#include "hd_background_cache.h"
#include "hd_floor_revisit.h"
#include "hd_street_bank.h"
#include "city_furniture.h"
#include "hd_landscape.h"
#include "hd_land_ray_table.h"
#include <string.h>
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
#include "gba.h"
/* Debug-build-only counters. Normal release builds allocate NONE of these.
   TM3 is reserved for PSG music; this probe temporarily uses TM0/TM1. */
volatile uint32_t gba_profile_frames;
/* Guard the short publication window, not the entire render. A host
   sampling mid-draw otherwise risks reading a mixture of generations. */
volatile uint32_t gba_profile_publishing;
static uint32_t gba_profile_wallshade_pending;
volatile uint32_t gba_profile_sky_cycles;
volatile uint32_t gba_profile_wall_cycles;
volatile uint32_t gba_profile_wallshade_cycles;
volatile uint32_t gba_profile_floor_cycles;
volatile uint32_t gba_profile_billboard_cycles;
volatile uint32_t gba_profile_weather_cycles;
volatile uint32_t gba_profile_total_cycles;
static void gba_profile_begin(void){
 R16(0x04000102)=0u;R16(0x04000106)=0u;
 R16(0x04000100)=0u;R16(0x04000104)=0u;
 R16(0x04000106)=0x0084u; /* TM1 cascade from TM0 overflow */
 R16(0x04000102)=0x0080u; /* TM0 full-rate CPU clock */
}
static uint32_t gba_profile_clock(void){
 uint16_t hi,low;
 do {
  hi=R16(0x04000104);
  low=R16(0x04000100);
 }while(hi!=R16(0x04000104));
 __asm__ volatile("" ::: "memory");
 return ((uint32_t)hi<<16)|low;
}
#endif

/* A full 240-column perspective renderer for the actual same 24x18
   collision map. All steps and ray offsets are fixed-point, cardinal facing
   exactly matches story_tick(). There is no second depth framebuffer:
   the 240 x uint16 z strip is a small persistent work array.
   Consecutive columns with the SAME original quantized direction share
   ray and wall shading work; every native column and depth entry remains. */
static uint16_t wall_depth[HD_W];
/* Sparse native-column depth/texture cache, not another framebuffer. */
static uint8_t wall_type[HD_W],wall_u[HD_W],wall_tx[HD_W],wall_ty[HD_W],wall_top[HD_W];
/* A tall facade's top can sit above row 0 when Danny stands near it
   (never above row -71). Keep one byte per column in IWRAM by storing
   the top row plus this bias. */
#define WALL_TOP_BIAS 80
static inline int wall_top_at(unsigned x){return (int)wall_top[x]-WALL_TOP_BIAS;}
/* Fixed cartridge-town wall shade memo: only 45 sampled ray directions,
   at most 150 vertical palette entries per ray (6,750 EWRAM bytes).
   This is NOT another framebuffer and never caches moving sky or rain. */
enum { WALL_RAYS=45, WALL_SHADE_ROWS=150 };
_Static_assert((int)WALL_RAYS==(int)HD_FLOOR_RAYS,"floor visibility ray count");
static uint8_t wall_face[WALL_RAYS];
static uint8_t wall_shade_cache[WALL_RAYS][WALL_SHADE_ROWS]
 __attribute__((section(".ewram"),aligned(4)));
static int wall_cache_valid,wall_cam_x,wall_cam_y,wall_cam_fx,wall_cam_fy;
#if !defined(__arm__)
static int legacy_scenery,reference_restore,reference_floor,reference_ray,reference_shades;
static unsigned debug_background_hits,debug_floor_replays,debug_sky_refreshes,debug_wet_memos;
unsigned hd_debug_background_hits(void){return debug_background_hits;}
unsigned hd_debug_floor_replays(void){return debug_floor_replays;}
unsigned hd_debug_sky_refreshes(void){return debug_sky_refreshes;}
unsigned hd_debug_wet_memos(void){return debug_wet_memos;}
void hd_debug_invalidate_wall_cache(void){
 wall_cache_valid=0;hd_environment_cache.valid=hd_environment_cache.checked=0;hd_floor_revisit_reset();
}
/* Shipped art remains a host-only baseline; do not weaken the existing
   3,456 golden-frame regression to bless unrelated rendering changes. */
void hd_debug_legacy_scenery(int enabled){legacy_scenery=!!enabled;wall_cache_valid=0;}
void hd_debug_reference_restore(int enabled){reference_restore=!!enabled;}
void hd_debug_reference_floor(int enabled){reference_floor=!!enabled;}
void hd_debug_reference_ray(int enabled){reference_ray=!!enabled;wall_cache_valid=0;}
void hd_debug_reference_shades(int enabled){reference_shades=!!enabled;wall_cache_valid=0;}
#else
#define legacy_scenery 0
#define reference_restore 0
#endif
/* Ends of the exact original ((x-120)*3)/16 ray-direction runs. */
static const uint8_t ray_end[45]={
 3,9,14,19,25,30,35,41,46,51,57,62,67,73,78,83,89,94,99,105,110,115,
 126,131,136,142,147,152,158,163,168,174,179,184,190,195,200,206,211,216,
 222,227,232,238,240
};
static int abs_i(int a){return a<0?-a:a;}
static HD_CANVAS_CODE inline unsigned texel(unsigned x,unsigned y){
 uint32_t v=(x+31u)*1664525u+(y+79u)*1013904223u;
 v^=v>>13;v*=2246822519u;return (unsigned)(v^(v>>11));
}
static void dirs(const Story *s,int *fx,int *fy,int *rx,int *ry){
 switch(s->facing&3u){
  case 0:*fx=1;*fy=0;*rx=0;*ry=1;break;
  case 1:*fx=0;*fy=1;*rx=-1;*ry=0;break;
  case 2:*fx=-1;*fy=0;*rx=0;*ry=-1;break;
  default:*fx=0;*fy=-1;*rx=1;*ry=0;break;
 }
}
#if !defined(__arm__)
static void set_sky_reference(uint8_t *p,unsigned tick,int facing,int cx,int cy){
 /* Floor and walls jointly cover EVERY column in rows 80..139.
    Never prefill their opaque region: 14,400 dead stores per frame.
    Retain the historical full clear on the host comparison path. */
 hd_rect(p,0,0,HD_W,24,19);
 hd_rect(p,0,24,HD_W,30,17);
 hd_rect(p,0,54,HD_W,20,HD_GLASS);
#if !defined(__arm__)
 if(reference_floor){
  hd_rect(p,0,74,HD_W,10,HD_GLASS_LIT);
  hd_rect(p,0,84,HD_W,18,HD_ROAD_COOL);
  hd_rect(p,0,102,HD_W,23,HD_ROAD_LIGHT);
  hd_rect(p,0,125,HD_W,35,HD_ROAD);
 }else
#endif
 {
  hd_rect(p,0,74,HD_W,6,HD_GLASS_LIT);
  hd_rect(p,0,140,HD_W,20,HD_ROAD);
 }
 /* Layered, place-bound horizon. Neither buildings nor cloud positions
    randomly change when the shot cuts to a dialogue panel. */
 int pan=(facing*71+(cx+cy)/96)%53;
 unsigned light_phase=(tick/180u)%5u;
 for(int i=-2;i<19;i++){
  int x=i*23-pan;
  if(x+25<0||x-2>=HD_W)continue;
  const uint8_t *material=hd_skyline_material[i+2];
  int ht=material[0];
  hd_rect(p,x,79-ht,23,ht,HD_STONE_DARK);
  hd_rect(p,x+3,79-ht-2,18,2,HD_ROAD);
  /* Sloped overlapping roofs add believable street silhouettes. */
  hd_line(p,x-2,79-ht,x+10,73-ht,HD_STONE_DARK);
  hd_line(p,x+10,73-ht,x+25,79-ht,HD_STONE_DARK);
  hd_line(p,x+1,79-ht,x+21,79-ht,HD_STONE);
  if((i&3)==0){
   hd_rect(p,x+14,69-ht,3,10,HD_ROAD_COOL);
   hd_rect(p,x+13,68-ht,6,2,HD_STONE_DARK);
  }
  for(unsigned col=0;col<3u;col++){
   unsigned bits=material[col+1u],mask=bits&15u;
   unsigned ink=light_phase==(bits>>4)?HD_LAMP:HD_GLASS;
   int xx=x+3+(int)col*7;
   for(int h=7;mask;h+=9,mask>>=1)
    if(mask&1u)hd_rect(p,xx,79-ht+h,2,3,ink);
  }
 }
 for(int k=0;k<4;k++){
  int x=(k*73+35-(int)(tick/42u)%40)-23;
  int y=17+(k&1)*8;
  hd_line(p,x,y,x+32,y,HD_STONE_DARK);
  hd_line(p,x+6,y-2,x+24,y-2,HD_STONE_DARK);
 }
 /* A flat-toned, quiet horizon instead of procedural neon sky. */
 hd_line(p,0,79,239,79,HD_STONE);
}
#endif
static void set_sky(uint8_t *p,unsigned tick,int facing,int cx,int cy){
#if !defined(__arm__)
 if(reference_floor){set_sky_reference(p,tick,facing,cx,cy);return;}
#endif
 hd_rect(p,0,0,HD_W,24,19);
 hd_rect(p,0,24,HD_W,8,17);
 hd_rect(p,0,140,HD_W,20,HD_ROAD);
 int pan=(facing*71+(cx+cy)/96)%53;
 hd_skyline_draw(p,pan,(tick/180u)%5u);
 /* Only the clouds are drawn procedurally. They remain above the
    skyline band, with the same original time and movement. */
 int drift=(int)(tick/42u)%40;
 for(int k=0;k<4;k++){
  int x=k*73+12-drift,y=17+(k&1)*8;
  hd_line(p,x,y,x+32,y,HD_STONE_DARK);
  hd_line(p,x+6,y-2,x+24,y-2,HD_STONE_DARK);
 }
}
/* 400 ROM bytes replace the repeating 17-column road dither modulo. */
static const uint8_t hd_floor_dither17[HD_W+HD_H] = {
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,
 0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,
 0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,
 0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,
 0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
 0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,
 0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,
 0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,
 0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,
 0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
 0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,
 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,
 0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,
 0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,
 0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,
 0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,
 0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,
 0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0
};
/* One aligned cartridge-ROM word holds all 16 two-bit shades for
   one material Y row. Load once when the projected row changes, then
   extract a category directly from the scalar without unpacking a
   16-byte array or reading separate ROM bytes per floor pixel. */
typedef uint32_t RoadShadeWord __attribute__((may_alias));
static HD_CANVAS_CODE inline unsigned read_packed_road_row(
 unsigned road_tile,unsigned material_y){
 const uint8_t *data=hd_road_material_2bits+road_tile*64u+material_y*4u;
 return *(const RoadShadeWord *)(const void *)data;
}
static HD_CANVAS_CODE inline unsigned road_shade_color(
 int wx,int wy,int x,int y,unsigned category){
 int fx=wx&255,fy=wy&255;
 if((fx<5||fy<5)&&(wx+wy)%3==0)return HD_ROAD_COOL;
 if(category==0u)return HD_REFLECT;
 if(category==1u)return HD_ROAD_LIGHT;
 return hd_floor_dither17[x+y]?HD_ROAD_COOL:HD_ROAD;
}
/* Original 24x18 material banks remain untouched. The new avenues use
   four exact repeating asphalt and foliage textures, not an out-of-range
   index or an expensive per-pixel hash. */
#if !defined(__arm__)
/* Keep the independent original lookup for golden-image and material tests.
   The historical host-only core map is deliberately different at gateways. */
static inline unsigned city_road_id(int tx,int ty){
 story_world_source(&tx,&ty);
 if((unsigned)tx<STORY_CORE_W&&(unsigned)ty<STORY_CORE_H)
  return hd_road_tile_index[(unsigned)ty*24u+(unsigned)tx];
 return hd_road_tile_index[24u+1u+((unsigned)(tx+3*ty)&3u)];
}
static inline unsigned city_soft_x(int tx,int ty){
 unsigned n=(unsigned)(tx+ty*3)&3u;
 return n<2u?4u+n:16u+n;
}
static inline unsigned city_soft_id(int tx,int ty,char tile){
 story_world_source(&tx,&ty);
 if(story_city_extension(tx,ty)&&(tile=='T'||tile=='g'||tile=='~'))
  return hd_soft_floor_id((int)city_soft_x(tx,ty),2);
 return hd_soft_floor_id(tx,ty);
}
static inline unsigned city_landmark_id(int tx,int ty){
 story_world_source(&tx,&ty);return hd_landmark_floor_id(tx,ty);
}
static unsigned city_floor_material_reference(int tx,int ty){
 char tile=story_tile(tx,ty);
 if(tile=='.')return city_road_id(tx,ty);
 unsigned landmark=city_landmark_id(tx,ty);
 if(landmark!=255u)return 256u+landmark;
 unsigned soft=city_soft_id(tx,ty,tile);
 if(soft!=255u)return (tile=='~'?768u:512u)+soft;
 return tile=='#'||tile=='A'?1024u:1280u;
}
#endif
static inline unsigned city_floor_material(int tx,int ty){
#if !defined(__arm__)
 if(story_debug_core_map_active())return city_floor_material_reference(tx,ty);
#endif
 return hd_floor_material_rom[story_world_material_index(tx,ty)];
}
#if !defined(__arm__)
int hd_debug_floor_material_equal(int tx,int ty){
 return city_floor_material(tx,ty)==city_floor_material_reference(tx,ty);
}
#endif
#if !defined(__arm__)
unsigned hd_debug_packed_road_column_category(int tx,int ty,unsigned cx,unsigned cy){
 if((unsigned)tx>=24u||(unsigned)ty>=18u||cx>=16u||cy>=16u)return 255u;
 unsigned id=hd_road_tile_index[(unsigned)ty*24u+(unsigned)tx];
 if(id==255u)return 255u;
 return (hd_road_columns[id*16u+cx]>>(cy*2u))&3u;
}
unsigned hd_debug_packed_road_row_category(int tx,int ty,unsigned cx,unsigned cy){
 if((unsigned)tx>=24u||(unsigned)ty>=18u||cx>=16u||cy>=16u)return 255u;
 unsigned id=hd_road_tile_index[(unsigned)ty*24u+(unsigned)tx];
 if(id==255u)return 255u;
 unsigned word=read_packed_road_row(id,cy);
 return (word>>(cx*2u))&3u;
}
#endif
#if !defined(__arm__)
unsigned hd_debug_road_rom_category(int tx,int ty,unsigned cx,unsigned cy){
 if((unsigned)tx>=24u||(unsigned)ty>=18u||cx>=16u||cy>=16u)return 255u;
 unsigned id=hd_road_tile_index[ty*24+tx];
 if(id==255u)return 255u;
 unsigned byte=hd_road_material_2bits[id*64u+cy*4u+(cx>>2)];
 return (byte>>((cx&3u)*2u))&3u;
}
#endif
#if !defined(__arm__)
static inline unsigned floor_ink(char t,int wx,int wy,int x,int y,unsigned tick){
 int fx=wx&255,fy=wy&255;
 int original_x=wx,original_y=wy,tx=wx>>8,ty=wy>>8;
 story_world_source(&tx,&ty);
 wx=tx*256+fx;wy=ty*256+fy;
 if(story_city_extension(tx,ty)&&(t=='T'||t=='g'||t=='~')){
  wx=(int)city_soft_x(tx,ty)*256+fx;
  wy=2*256+fy;
 }
 if(t=='~'){
  if(((fy+((int)tick*2))&63)<4)return HD_GLASS_LIT;
  return (texel((unsigned)wx>>5,(unsigned)wy>>5)&3u)==0u?HD_REFLECT:HD_GLASS;
 }
 if(t==','||t=='='){
  if(fx<8||fy<7)return HD_MORTAR;
  if(fx>244||fy>244)return HD_STONE_DARK;
  if(((fx>>5)^(fy>>6))&1)return HD_STONE_LIT;
  return HD_STONE;
 }
 if(t=='g'||t=='T'){
  if((texel((unsigned)(wx>>5),(unsigned)(wy>>5))&3u)==0u)return HD_LEAF;
  return HD_LEAF_DARK;
 }
 if(t=='#'||t=='A')return HD_BRICK_DARK;
 unsigned n=texel((unsigned)(wx>>4),(unsigned)(wy>>4));
 if((fx<5||fy<5)&&(original_x+original_y)%3==0)return HD_ROAD_COOL;
 if((n&31u)==0u)return HD_REFLECT;
 if((n&7u)==1u)return HD_ROAD_LIGHT;
 return (x+y)%17==0?HD_ROAD_COOL:HD_ROAD;
}
#endif
/* Keep the measured pixel loops in ARM/IWRAM. noinline prevents the
   Thumb entry point from absorbing them back into cartridge code. */
#if !defined(__arm__)
static void floor_render_reference(uint8_t *p,const Story *s,int cx,int cy,
                         int fx,int fy,int rx,int ry,unsigned tick){
 (void)s;
 /* One projection calculation per scanline, and half-rate horizontal
    sampling in the far distance only. Near pavement uses each GBA pixel. */
 for(int y=80;y<140;y++){
  int dist=hd_ground_depth(y,75,13500,2304);
  int side_unit=dist*3*256/480;
  int step=y<98?2:1;
  /* Existing wall bottom is 79 + floor(10400/(depth+60)).
     Thus y is covered exactly when depth <= 10400/(y-78)-60.
     At these floor rows the original 3..150 height clamp cannot alter
     that test. Reuse the depth strip instead of an extra coverage buffer. */
  int wall_limit=10400/(y-78)-60;
  int last_tx=-99,last_ty=-99;
  char tile='.';
  unsigned road_tile=0u,packed_row=0u;
  unsigned material_row=16u; /* Sentinel invalidates the packed word. */
  int begin=0;
  for(unsigned ray=0;ray<sizeof ray_end;ray++){
   int end=ray_end[ray];
   /* cast_walls gives every column in this original direction run
      the same hit and depth. Test coverage once, not per hidden pixel. */
   if(!wall_type[begin]||wall_depth[begin]>wall_limit){
    for(int x=begin&~(step-1);x<end;x+=step){
     int side=((x-120)*side_unit)>>8;
     int wx=cx+fx*dist+rx*side,wy=cy+fy*dist+ry*side;
     int tx=wx>>8,ty=wy>>8;
     if(tx!=last_tx||ty!=last_ty){
      last_tx=tx;last_ty=ty;tile=story_tile(tx,ty);
      if(tile=='.'){
       road_tile=city_road_id(tx,ty);
       material_row=16u;
      }
     }
     unsigned ink;
     if(tile=='.'){
      unsigned cy=((unsigned)wy>>4)&15u;
      if(cy!=material_row){
       packed_row=read_packed_road_row(road_tile,cy);
       material_row=cy;
      }
      unsigned cx=((unsigned)wx>>4)&15u;
      unsigned category=(packed_row>>(cx*2u))&3u;
      ink=road_shade_color(wx,wy,x,y,category);
     }else ink=floor_ink(tile,wx,wy,x,y,tick);
     /* An odd run edge may split a far sample. Keep its original
        even sample x, then paint only this run's visible member(s). */
     if(x>=begin)p[y*HD_W+x]=(uint8_t)ink;
     if(step==2&&x+1<end)p[y*HD_W+x+1]=(uint8_t)ink;
    }
   }
   begin=end;
  }
 }
}
#endif
/* Fixed 60-row geometry removes three software divisions per row.
   The table is exactly the previous projection and wall-bottom rule. */
typedef struct {uint16_t distance,side;int16_t wall_limit;} FloorProjection;
static const FloorProjection floor_projection[60]={
 {2304,3686,5140},
 {2250,3600,3406},
 {1928,3084,2540},
 {1687,2699,2020},
 {1500,2400,1673},
 {1350,2160,1425},
 {1227,1963,1240},
 {1125,1800,1095},
 {1038,1660,980},
 {964,1542,885},
 {900,1440,806},
 {843,1348,740},
 {794,1270,682},
 {750,1200,633},
 {710,1136,590},
 {675,1080,551},
 {642,1027,517},
 {613,980,487},
 {586,937,460},
 {562,899,435},
 {540,864,412},
 {519,830,392},
 {500,800,373},
 {482,771,356},
 {465,744,340},
 {450,720,325},
 {435,696,311},
 {421,673,298},
 {409,654,286},
 {397,635,275},
 {385,616,265},
 {375,600,255},
 {364,582,245},
 {355,568,237},
 {346,553,228},
 {337,539,221},
 {329,526,213},
 {321,513,206},
 {313,500,200},
 {306,489,193},
 {300,480,187},
 {293,468,181},
 {287,459,176},
 {281,449,171},
 {275,440,166},
 {270,432,161},
 {264,422,156},
 {259,414,152},
 {254,406,148},
 {250,400,143},
 {245,392,140},
 {241,385,136},
 {236,377,132},
 {232,371,129},
 {228,364,125},
 {225,360,122},
 {221,353,119},
 {217,347,116},
 {214,342,113},
 {210,336,110},
};
/* While a wet exploration view is memoized, water samples are painted as
   64+64*light+phase markers. water_glints_paint() resolves them each
   frame into the same lit or unlit ink the live painter would choose. */
static unsigned floor_water_encode;
static HD_CANVAS_CODE __attribute__((noinline)) void floor_render(uint8_t *p,const Story *s,int cx,int cy,
                         int fx,int fy,int rx,int ry,unsigned tick){
#if !defined(__arm__)
 if(reference_floor){floor_render_reference(p,s,cx,cy,fx,fy,rx,ry,tick);return;}
#endif
 (void)s;
 /* A cardinal camera has exactly ONE varying world coordinate per
    scanline. Keep it in Q8, advancing by addition. Negative directions
    add 255 before negation to preserve the original arithmetic shift. */
 int along_x=rx!=0,sign=along_x?rx:ry;
#if !defined(HD_BUILD_STREET_BANK)
 const unsigned encode=floor_water_encode;
#endif
 HdFloorVisibility visibility={.next_depth=UINT16_MAX};
 for(int y=80;y<140;y++){
  const FloorProjection *pr=&floor_projection[y-80];
  int dist=pr->distance,unit=pr->side,limit=pr->wall_limit;
  /* Limits decrease monotonically down the frame. Only the greatest
     still-hidden depth can trigger a change in the visible intervals. */
  if((unsigned)limit<visibility.next_depth)
   hd_floor_visibility_update(&visibility,wall_type,wall_depth,ray_end,(unsigned)limit);
  if(!visibility.count)continue;
  int fixed=along_x?cy+fy*dist:cx+fx*dist;
  int origin=along_x?cx+fx*dist:cy+fy*dist;
  int ft=fixed>>8;
  unsigned sub=((unsigned)fixed>>4)&15u;
  int step=y<98?2:1,signed_unit=sign*unit,dq=signed_unit*step;
  /* The run boundaries repeat every 16 world units. A real camera is
     quarter-tile aligned; arbitrary external origins keep the exact
     existing single-sample path. */
  const uint8_t *runs=((origin&15)||(fixed&255)<5)?0:hd_floor_run_next[sign<0][y-80];
  const uint8_t *dither=hd_floor_dither_skip[step-1];
  uint8_t *row=p+y*HD_W;
  for(unsigned span=0;span<visibility.count;span+=2){
   int visible_begin=visibility.bounds[span],visible_end=visibility.bounds[span+1];
   unsigned edges=hd_floor_save_edges(row,visible_begin,visible_end,step);
   int x=visible_begin&~(step-1);
   int end=(visible_end+step-1)&~(step-1);
   int q=hd_ground_sample_q(origin,sign,x,unit);
   while(x<end){
    int tv=q>>16,tx=along_x?tv:ft,ty=along_x?ft:tv;
    unsigned material=city_floor_material(tx,ty),kind=material>>8,id=material&255u;
    if(kind<2u){
     /* Immutable class and atlas ID now arrive in one descriptor.
        Original seeded placement, texture and sample parity are retained. */
     unsigned word;
     if(!kind)
      word=along_x?read_packed_road_row(id,sub):hd_road_columns[id*16u+sub];
     else word=hd_landmark_floor_word(id,along_x,sub);
     do{
      int v=q>>8;
      unsigned cell=((unsigned)v>>4)&15u;
      unsigned category=(word>>(cell*2u))&3u;
      /* Road texel color stays constant within a run, except the
         17-pixel dither and the narrow original tile seams. Batch
         short spans directly and long spans via the aligned painter.
         Row-invariant seam rejection is above the ray loop. Odd
         visibility edges are restored once after the aligned span. */
      if(runs&&cell){
       int next=runs[x];
       if(next>end)next=end;
       if(next-x>=2){
        unsigned ink=category==0u?HD_REFLECT:category==1u?HD_ROAD_LIGHT:HD_ROAD;
        if(next-x<5)hd_floor_short_span(row,x,next,(uint8_t)ink);
        else hd_rect(row,x,0,next-x,1,ink);
        if(category>=2u){
         int mark=x+dither[x+y];
         for(;mark<next;mark+=17*step)
          hd_floor_sample_store(row,mark,step,HD_ROAD_COOL);
        }
        q+=signed_unit*(next-x);x=next;
        continue;
       }
      }
      unsigned ink=road_shade_color(v,fixed,x,y,category);
      hd_floor_sample_store(row,x,step,ink);
      x+=step;q+=dq;
     }while(x<end&&(q>>16)==tv);
    }else{
     if(kind<4u){
      unsigned word=hd_soft_floor_word(id,along_x,((unsigned)fixed>>5)&7u);
      /* Only the original four-pixel moving water glint depends on
         time. The underlying material hash is already in cartridge ROM. */
      do{
       int v=q>>8;
       unsigned light=(word>>(((unsigned)v>>5)&7u))&1u;
       unsigned ink;
       if(kind==3u){
        int wy=along_x?fixed:v;
#if defined(HD_BUILD_STREET_BANK)
       ink=64u+64u*light+((unsigned)wy&63u);
#else
       ink=encode?64u+64u*light+((unsigned)wy&63u):
           ((wy+((int)tick*2))&63)<4?HD_GLASS_LIT:light?HD_REFLECT:HD_GLASS;
#endif
       }else ink=light?HD_LEAF:HD_LEAF_DARK;
       hd_floor_sample_store(row,x,step,ink);
       x+=step;q+=dq;
      }while(x<end&&(q>>16)==tv);
     }else{
      /* Solid brick and flagstone use whole-tile projected spans.
         The scalar path remains available for off-grid camera origins. */
      int next=hd_floor_static_tile(row,x,end,q,dq,y,origin,fixed,along_x,kind);
      q+=signed_unit*(next-x);x=next;
     }
    }
   }
   hd_floor_restore_edges(row,visible_begin,visible_end,step,edges);
  }
 }
}
/* Width is constant for a ray, while each row has a palette shade. EWRAM
   supports aligned halfword stores: pack two identical pixels into one
   write instead of performing one byte store + loop branch per column.
   Odd heads and tails remain byte-exact; no VRAM access or extra buffers. */
typedef uint16_t WallHalf __attribute__((may_alias));
static HD_CANVAS_CODE inline void wall_store_span(volatile uint8_t *row,
               unsigned head,unsigned pairs,unsigned tail,uint8_t ink){
 if(head)*row++=ink;
 volatile WallHalf *half=(volatile WallHalf *)(void *)row;
 uint16_t fill=(uint16_t)((unsigned)ink*257u);
 for(unsigned k=0;k<pairs;k++)half[k]=fill;
 if(tail)((volatile uint8_t *)(void *)half)[pairs*2u]=ink;
}
#if !defined(__arm__)
void hd_debug_wall_store_span(uint8_t *canvas,int x,int y,int width,uint8_t ink){
 volatile uint8_t *row=canvas+y*HD_W+x;
 unsigned head=(unsigned)((uintptr_t)row&1u);
 unsigned pairs=((unsigned)width-head)>>1u;
 unsigned tail=((unsigned)width-head)&1u;
 wall_store_span(row,head,pairs,tail,ink);
}
#endif
#if !defined(__arm__)
static void wall_column_reference(uint8_t *p,int x,int width,int top,int bottom,char type,
                        int u,int forward,int tx,int ty,unsigned face,uint8_t *save_ink){
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 uint32_t wallshade_start=gba_profile_clock();
#endif
 int height=bottom-top;
 int tree=type=='T';
 unsigned base=tree?HD_LEAF_DARK:type=='A'?HD_BRICK:HD_BRICK_DARK;
 if(forward>1200)base=tree?HD_LEAF_DARK:HD_STONE_DARK;
 const uint8_t *surface=(!tree&&!legacy_scenery)?hd_facade_at(tx,ty,type,face):0;
 unsigned column=(unsigned)u>>4;
 /* The authored side lighting stays visible in the distance, without
    turning the far windows and roof trim into bright noise. */
 static const uint8_t distant[32]={
  HD_ROAD,HD_ROAD,HD_ROAD_COOL,HD_WET,HD_MORTAR,HD_STONE,
  HD_STONE,HD_STONE_DARK,HD_BRICK_DARK,HD_BRICK_DARK,HD_BRICK,
  HD_STONE,HD_PLASTER,HD_SHADOW,HD_GOLD,HD_GLASS,HD_GLASS,
  HD_ROAD_COOL,HD_BARK,HD_LEAF_DARK,HD_LEAF_DARK,HD_LEAF,
  HD_BARK,HD_PLASTER,HD_INK,HD_STONE_LIT,HD_RED_SHADE,HD_RED_SHADE,
  HD_SKIN,HD_SKIN,HD_HAIR,HD_COPPER
 };
 /* The older painter performed a software integer division for EVERY
    wall pixel. ARM7TDMI has no hardware divider. Quotient/remainder
    DDA produces precisely floor((y-top)*256/height) per scanline, but
    pays for the division only twice per wall column. */
 int v=0,major=256/height,minor=256%height,error=0;
 /* HD_W is even, so these alignment and span counts are constant
    across every screen row in this wall ray. */
 unsigned head=(unsigned)((uintptr_t)(p+x)&1u);
 unsigned pairs=((unsigned)width-head)>>1u;
 unsigned tail=((unsigned)width-head)&1u;
 for(int y=top;y<bottom;y++){
  if(y>=140)break;
  unsigned c=base;
  if(tree){
   if(v>178 && u>91 && u<162)c=HD_BARK;
   else if((texel((unsigned)(u>>3),(unsigned)(v>>3))&3u)==0u)
    c=HD_LEAF_LIT;
   else c=HD_LEAF;
  }else if(surface){
   /* Native 16x40 atlas. The same exact facing and district appears in
      overhead and street views. No newly decoded texture or framebuffer. */
   c=surface[((unsigned)v*40u>>8)*16u+column];
   if(forward>1200)c=distant[c-32u];
  }
#if !defined(__arm__)
  else{
   /* Facade windows fixed to wall texture coordinates, not screen x.
      Floor breaks, mortar and stone relief persist as camera moves. */
   int window=u>=53&&u<=202&&v>=57&&v<=163;
   int door=u>=101&&u<=160&&v>=165;
   if(v<15)c=HD_PLASTER_LIT;
   else if(v<22 || v>238)c=HD_STONE_DARK;
   else if((v&31)<3)c=HD_BRICK_DARK;
   else if((u&31)<3)c=HD_BRICK_LIT;
   else if(door){
    if(u<106||u>155)c=HD_COPPER;
    else if(v<170)c=HD_STONE_DARK;
    else if(u>129&&u<133)c=HD_BRICK_DARK;
    else c=((tx+ty)&1)?HD_BARK:HD_BRICK_DARK;
    if(u>=143&&u<=147&&v>=204&&v<=208)c=HD_LAMP;
   }else if(window){
    if(u<60||u>196||v<65||v>154)c=HD_COPPER;
    else if(u>=124&&u<=132)c=HD_BRICK_DARK;
    else if(v>=102&&v<=109)c=HD_BRICK_DARK;
    else if(v<92&&u>140&&u<153)c=HD_LAMP;
    else if((u&31)<2)c=HD_COPPER;
    else c=((tx+ty)&1)?HD_GLASS_LIT:HD_GLASS;
   }else if((texel((unsigned)(u>>4)+(unsigned)(tx+40),
                         (unsigned)(v>>4)+(unsigned)(ty+40))&7u)==0u)
    c=HD_BRICK_LIT;
  }
#endif
  if(!surface&&v>225&&(u&15)==1)c=HD_STONE;
  /* Same Potheads shop, same town coordinate in both cameras. This is
     environmental branding, not the future handheld/dancing sign. */
  if(!tree && story_world_potheads(tx,ty)){
   int signage=hd_potheads_wall_ink(u,v);
   if(signage>=0)c=(unsigned)signage;
  }
  /* These native spans are at most 11 bytes. Keep the short stores
     here: GCC otherwise replaces them with a ROM memset per scanline. */
  if(y>=0){
   volatile uint8_t *out=p+y*HD_W+x;
   wall_store_span(out,head,pairs,tail,(uint8_t)c);
   if(save_ink)save_ink[y-top]=(uint8_t)c;
  }
  v+=major;
  error+=minor;
  if(error>=height){v++;error-=height;}
 }
 if(top>18 && top<140)hd_rect(p,x,top,width,1,tree?HD_LEAF_LIT:HD_STONE_LIT);
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 gba_profile_wallshade_pending+=gba_profile_clock()-wallshade_start;
#endif
}
#endif
static HD_CANVAS_CODE void wall_column(uint8_t *p,int x,int width,int top,int bottom,char type,
                        int u,int forward,int tx,int ty,unsigned face,uint8_t *save_ink){
#if !defined(__arm__)
 if(legacy_scenery||reference_shades){
  wall_column_reference(p,x,width,top,bottom,type,u,forward,tx,ty,face,save_ink);return;
 }
#endif
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 uint32_t wallshade_start=gba_profile_clock();
#endif
 const uint8_t *strip=hd_wall_strip(type,tx,ty,face,(unsigned)u,forward>1200);
 const uint8_t *v=hd_wall_v_samples((unsigned)(bottom-top));
 unsigned head=(unsigned)((uintptr_t)(p+x)&1u);
 unsigned pairs=((unsigned)width-head)>>1u,tail=((unsigned)width-head)&1u;
 int count=bottom-top,first=top<0?-top:0;
 if(bottom>140)count=140-top;
 uint8_t *row=p+(top+first)*HD_W+x;
 for(int i=first;i<count;i++,row+=HD_W){
  uint8_t ink=strip[v[i]];
  wall_store_span(row,head,pairs,tail,ink);
  if(save_ink)save_ink[i]=ink;
 }
 if(top>18&&top<140)hd_rect(p,x,top,width,1,type=='T'?HD_LEAF_LIT:HD_STONE_LIT);
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 gba_profile_wallshade_pending+=gba_profile_clock()-wallshade_start;
#endif
}
/* Warm-camera path reads only the exact indexed shades computed by the
   original wall shader on the first draw at this pose. The same row-span
   writer and cap-edge rule keep all 240 native columns pixel-identical. */
static HD_CANVAS_CODE void wall_cached_column(uint8_t *p,int x,int width,
                              int top,int bottom,char type,const uint8_t *shades){
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 uint32_t wallshade_start=gba_profile_clock();
#endif
 unsigned head=(unsigned)((uintptr_t)(p+x)&1u);
 unsigned pairs=((unsigned)width-head)>>1u;
 unsigned tail=((unsigned)width-head)&1u;
 for(int y=top<0?0:top;y<bottom;y++){
  if((unsigned)y>=140u)break;
  wall_store_span(p+y*HD_W+x,head,pairs,tail,shades[y-top]);
 }
 if(top>18 && top<140)
  hd_rect(p,x,top,width,1,type=='T'?HD_LEAF_LIT:HD_STONE_LIT);
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 gba_profile_wallshade_pending+=gba_profile_clock()-wallshade_start;
#endif
}
/* 72 bytes replace the height division in cold rays, warm rays,
   and restored occluding columns. Depth 2272 shares the last bucket
   with 2300: both project to exactly four half-height pixels. */
static const uint8_t wall_half_height[72]={
 75,75,75,66,55,47,41,36,32,29,27,25,23,21,20,19,18,17,
 16,15,14,14,13,13,12,12,11,11,10,10,10,9,9,9,9,8,
 8,8,8,7,7,7,7,7,7,6,6,6,6,6,6,6,6,5,
 5,5,5,5,5,5,5,5,5,5,4,4,4,4,4,4,4,4,
};
/* Raise only the skyline-facing edge; the floor intersection remains
   byte-for-byte identical. Use an existing valid height sample from the
   ROM scale table, bounded to the original 150-row wall shade cache.
   A tall facade keeps its height as Danny walks up to it: its roof
   leaves the top of the screen instead of the wall being squashed
   back to fit, which made near buildings sink and pop. */
static inline int city_wall_top(int tx,int ty,char type,unsigned bucket,int bottom){
 unsigned scaled=bucket;
 if(!legacy_scenery&&type!='T'&&story_city_extension(tx,ty)){
  unsigned height=hd_district(tx,ty,type).height;
  scaled=height>=44u?bucket*2u/3u:bucket*4u/5u;
 }
 return bottom-2*(int)wall_half_height[scaled];
}
static HD_CANVAS_CODE __attribute__((noinline)) void cast_walls(uint8_t *p,int cx,int cy,int fx,int fy,int rx,int ry){
 int warm=wall_cache_valid&&wall_cam_x==cx&&wall_cam_y==cy&&
          wall_cam_fx==fx&&wall_cam_fy==fy;
 if(warm){
  /* Cache contains BOTH geometry and shade data for this exact pose.
     Do not traverse the map or recompute UVs on a stationary frame. */
  int x=0;
  for(unsigned slot=0;slot<WALL_RAYS;slot++){
   int end=ray_end[slot];
   if(wall_type[x]){
    int half=wall_half_height[wall_depth[x]>>5];
    wall_cached_column(p,x,end-x,wall_top_at((unsigned)x),79+half,(char)wall_type[x],wall_shade_cache[slot]);
   }
   x=end;
  }
  return;
 }
 unsigned slot=0;
 for(int x=0;x<HD_W;){
  /* Exact, immutable original ray directions and column boundaries. */
  int side=(int)slot-22;
  int end=ray_end[slot];
  int dx=fx*32+rx*side,dy=fy*32+ry*side;
  HdRayHit sample;
#if !defined(__arm__)
  if(reference_ray)hd_ray_reference(cx,cy,dx,dy,&sample);
  else
#endif
  hd_ray_trace(cx,cy,dx,dy,&sample);
  int wx=sample.wx,wy=sample.wy,tx=sample.tx,ty=sample.ty;
  int hit_from_x=sample.from_x,hit_from_y=sample.from_y;
  int hit_dist=sample.depth;
  char hit=sample.type;
  for(int col=x;col<end;col++){
   wall_depth[col]=(uint16_t)hit_dist;
   wall_type[col]=(uint8_t)hit;
  }
  if(!hit){x=end;slot++;continue;}
  int half=wall_half_height[(unsigned)hit_dist>>5];
  int bottom=79+half,top=city_wall_top(tx,ty,hit,(unsigned)hit_dist>>5,bottom);
  unsigned face=abs_i(dx)>abs_i(dy)?1u:0u;
  int u=face?wy&255:wx&255;
  if(!legacy_scenery){
   HdWallSample sample=hd_wall_sample(wx,wy,dx,dy,tx,ty,hit_from_x,hit_from_y);
   face=sample.face;u=(int)sample.u;
  }
  if(slot<WALL_RAYS)wall_face[slot]=(uint8_t)face;
  for(int col=x;col<end;col++){
   wall_u[col]=(uint8_t)u;
   wall_tx[col]=(uint8_t)tx;
   wall_ty[col]=(uint8_t)ty;
   wall_top[col]=(uint8_t)(top+WALL_TOP_BIAS);
  }
  wall_column(p,x,end-x,top,bottom,hit,u,hit_dist,tx,ty,face,
              wall_shade_cache[slot]);
  x=end;slot++;
 }
 wall_cache_valid=slot==WALL_RAYS;
 wall_cam_x=cx;wall_cam_y=cy;wall_cam_fx=fx;wall_cam_fy=fy;
}
static void actor(uint8_t *p,int sx,int ground,int h,char kind,unsigned tick,const Story *s,unsigned facing){
 if(h<8)return;
 if(!legacy_scenery&&hd_world_mesh_draw(p,sx,ground,h,kind,facing))return;
 if(kind=='j'){
  int w=h/9+2;
  hd_ellipse(p,sx,ground,w+2,2,HD_WET);
  hd_rect(p,sx-1,ground-h,3,h,HD_INK);
  hd_rect(p,sx-w,ground-h,w*2+1,2,HD_COPPER);
  hd_rect(p,sx-w+1,ground-h+2,w*2-1,h/9+2,HD_LAMP);
  return;
 }
 if(kind=='i'){
  int tall=h/2+3,w=tall/3+3;
  hd_ellipse(p,sx,ground,w,2,HD_SHADOW);
  hd_rect(p,sx-1,ground-tall,3,tall,HD_BARK);
  hd_rect(p,sx-w,ground-tall-w,w*2+1,w+2,HD_STONE_DARK);
  hd_rect(p,sx-w+1,ground-tall-w+1,w*2-1,w,HD_PLASTER);
  hd_line(p,sx-w+2,ground-tall,sx,ground-tall-w+2,HD_COPPER);
  hd_line(p,sx,ground-tall-w+2,sx+w-2,ground-tall,HD_COPPER);
  return;
 }
 if(kind=='u'){
  int w=h/4+2,seat=ground-h/6;
  hd_ellipse(p,sx,ground,w+1,2,HD_SHADOW);
  hd_rect(p,sx-w,seat-h/8,w*2,h/8+1,HD_BARK);
  hd_rect(p,sx-w,seat,w*2,2,HD_COPPER);
  hd_rect(p,sx-w+2,seat+2,2,ground-seat,HD_INK);
  hd_rect(p,sx+w-3,seat+2,2,ground-seat,HD_INK);
  return;
 }
 if(!legacy_scenery&&(kind=='R'||kind=='M')){
  int w=h*4/11;if(w<5)w=5;
  if(kind=='R')hd_project_easel(p,sx,ground,w,h*3/4,s->art_steps,
                               !!(s->project_style&STORY_STYLE_ART_WARM));
  else hd_project_desk(p,sx,ground,w,h*3/4,s->song_steps,
                       !!(s->project_style&STORY_STYLE_SONG_SOFT));
  return;
 }
 /* World-grounded people use the same authored 4-direction sprites in
    both views. The old rectangles stay only for physical shop markers. */
 if(kind=='F'||kind=='C'||kind=='P'||kind=='V'||kind=='Q'||kind=='W'){
  unsigned role=kind=='F'?1u:kind=='C'?2u:kind=='P'?3u:
                kind=='V'?4u:kind=='Q'?5u:6u;
  hd_world_person_projected(p,sx,ground,h,role,1u,0u);
  return;
 }
 int w=h*4/11;if(w<5)w=5;
 unsigned coat=kind=='F'?HD_GLASS:kind=='C'?HD_GLASS_LIT:
   kind=='P'?HD_COPPER:kind=='V'?HD_BRICK:kind=='Q'?HD_RED_SHADE:
   kind=='W'?HD_LEAF:kind=='B'?HD_RED:kind=='M'?HD_BRICK_LIT:
   kind=='R'?HD_COPPER:kind=='K'?HD_PLASTER:HD_STONE;
 hd_ellipse(p,sx,ground+1,w/2+2,2,HD_SHADOW);
 if(kind=='B'){
  hd_rect(p,sx-w,ground-h/2,w*2,h/3,HD_RED_SHADE);
  hd_rect(p,sx-w+2,ground-h/2+2,w*2-4,h/4,HD_RED);
  hd_rect(p,sx-w+3,ground-h/2+3,w-3,h/6,HD_GLASS);
  hd_rect(p,sx+2,ground-h/2+3,w-4,h/6,HD_GLASS_LIT);
  hd_ellipse(p,sx-w/2,ground-h/7,3,3,HD_INK);
  hd_ellipse(p,sx+w/2,ground-h/7,3,3,HD_INK);
 }else if(kind=='L'||kind=='K'||kind=='R'||kind=='M'||kind=='S'||kind=='H'){
  /* Physical shopfront/letter/terminal silhouette, with legible signage
     on approach instead of a floating seven-pixel quest marker. */
  hd_rect(p,sx-w/2,ground-h,w,h,HD_INK);
  hd_rect(p,sx-w/2+2,ground-h+2,w-4,h-4,coat);
  hd_rect(p,sx-w/2+3,ground-h+4,w-6,3,HD_PAPER);
  if(h>=45){
   const char *title=kind=='K'?"CLINIC":kind=='R'?"ART":
                     kind=='M'?"MUSIC":kind=='S'?"DATA":
                     kind=='H'?"HOME":"LETTER";
   hd_text(p,sx-w/2+3,ground-h+9,title,HD_INK,1,0);
  }
 }else{
  int head=h/4;if(head<4)head=4;
  hd_rect(p,sx-w/4,ground-h+1,head,head+1,HD_SKIN);
  hd_rect(p,sx-w/4,ground-h+1,head,head/3+1,HD_HAIR);
  hd_rect(p,sx-w/2,ground-h+head,w,h/2,coat);
  hd_rect(p,sx-w/2+1,ground-h+head+2,2,h/3,HD_STONE_DARK);
  hd_rect(p,sx+w/2-3,ground-h+head+2,2,h/3,HD_STONE_DARK);
  hd_rect(p,sx-w/4,ground-h/4,3,h/4,HD_INK);
  hd_rect(p,sx+w/8,ground-h/4,3,h/4,HD_INK);
  if(h>25){
   int bob=(int)(tick/27u&1u);
   hd_pixel(p,sx-2,ground-h+head/2+bob,HD_INK);
   hd_pixel(p,sx+2,ground-h+head/2+bob,HD_INK);
   hd_line(p,sx,ground-h+head+1,sx,ground-h/2,HD_COPPER);
  }
  if(kind=='F'&&h>30){
   hd_rect(p,sx-w/4-2,ground-h+1,2,head+8,HD_HAIR);
   hd_rect(p,sx+w/4+2,ground-h+1,2,head+9,HD_HAIR);
  }
 }
}
typedef HdBattleBillboard SceneBillboard;
/* Exactly the interactive/nonwall actors in story.c's 24x18 map, in the
   original row-major order. Kept in cartridge ROM, not a dynamic pool.
   The old painter rescanned all 432 tiles for these 13 static entries on
   every first-person frame. Host map/anchor tests keep the list honest. */
typedef struct {
 uint8_t x,y,kind;
} SceneAnchor;
static const SceneAnchor scene_anchors[]={
 {7,2,'H'},
 {4,5,'L'},{16,5,'K'},{19,5,'B'},
 {14,6,'R'},
 {3,7,'P'},{11,7,'C'},{17,7,'V'},{19,7,'M'},{21,7,'S'},
 {6,11,'W'},{8,11,'F'},{18,12,'Q'}
};
#if !defined(__arm__)
/* Host-only guard: refuse a stale ROM anchor table after any map edit. */
int hd_first_person_anchor_map_valid(void){
 unsigned count=0;
 for(int y=0;y<STORY_H;y++)for(int x=0;x<STORY_W;x++){
  char kind=story_tile(x,y);
  if(kind!='F'&&kind!='C'&&kind!='B'&&kind!='L'&&kind!='P'&&
     kind!='V'&&kind!='Q'&&kind!='S'&&kind!='W'&&kind!='H'&&
     kind!='R'&&kind!='M'&&kind!='K')continue;
  if(count>=sizeof scene_anchors/sizeof scene_anchors[0])return 0;
  int sx=x,sy=y;story_world_source(&sx,&sy);
  unsigned found=0;
  for(unsigned i=0;i<sizeof scene_anchors/sizeof scene_anchors[0];i++){
   const SceneAnchor *a=&scene_anchors[i];
   if((int)a->x==sx&&(int)a->y==sy&&(char)a->kind==kind)found++;
  }
  if(found!=1u)return 0;
  count++;
 }
 return count==sizeof scene_anchors/sizeof scene_anchors[0];
}
#endif
#define MAX_VISIBLE_BILLBOARDS 24u
static SceneBillboard visible[MAX_VISIBLE_BILLBOARDS];
/* Restore occluding wall columns AFTER a sprite is drawn.
   This preserves hidden-surface order without a 240x160 sprite buffer. */
static void restore_occluding_wall(uint8_t *p,int sx,int h,int depth){
 int radius=hd_billboard_radius(h);
 int left=sx-radius,right=sx+radius+1;
 if(left<0)left=0;
 if(right>HD_W)right=HD_W;
 /* Restore the SAME shaded wall already drawn for this camera, clipped
    to the billboard's extent. Each ray's equal columns are one span;
    never redo texture math just because a person crossed a facade. */
 for(int x=left;x<right;){
  unsigned slot=(unsigned)(((x-120)*3)/16+22);
  int end=wall_cache_valid&&!reference_restore&&slot<WALL_RAYS?ray_end[slot]:x+1;
  if(end>right)end=right;
  if(wall_type[x]&&wall_depth[x]<depth){
   int half=wall_half_height[wall_depth[x]>>5];
   int top=wall_top_at((unsigned)x),bottom=79+half;
   if(wall_cache_valid&&!reference_restore&&slot<WALL_RAYS)
    wall_cached_column(p,x,end-x,top,bottom,(char)wall_type[x],wall_shade_cache[slot]);
   else
    wall_column(p,x,1,top,bottom,(char)wall_type[x],wall_u[x],
                wall_depth[x],legacy_scenery?wall_tx[x]:(int)(int8_t)wall_tx[x],
                legacy_scenery?wall_ty[x]:(int)(int8_t)wall_ty[x],
                slot<WALL_RAYS?wall_face[slot]:(unsigned)(wall_cam_fx!=0),0);
  }
  x=end;
 }
}
static void draw_billboard(uint8_t *p,const SceneBillboard *item,unsigned tick,
                           const Story *s,unsigned facing){
  if(item->kind=='F' && hd_mara_absent(s)){
   int x=item->sx,y=item->ground,h=item->height;
   int w=h*4/11;if(w<5)w=5;
   int top=y-h/3;
   hd_ellipse(p,x,y+1,w/2+2,2,HD_SHADOW);
   hd_rect(p,x-w/2,top,w,h/7+2,HD_BARK);
   hd_rect(p,x-w/2,top,w,1,HD_COPPER);
   hd_rect(p,x-w/2+1,top+2,2,y-top-2,HD_BARK);
   hd_rect(p,x+w/2-2,top+2,2,y-top-2,HD_BARK);
   hd_rect(p,x,top-h/10,w/3+1,h/10+1,HD_INK);
   hd_pixel(p,x+1,top-h/10,HD_GOLD);
  }else actor(p,item->sx,item->ground,item->height,(char)item->kind,tick,s,facing);
}
static unsigned render_billboards(uint8_t *p,int cx,int cy,
                              int fx,int fy,int rx,int ry,unsigned tick,const Story *s,char hidden){
 unsigned count=0;
 unsigned original=(unsigned)(sizeof scene_anchors/sizeof scene_anchors[0]);
 unsigned extras=legacy_scenery?0u:(unsigned)(sizeof city_furniture/sizeof city_furniture[0]);
 for(unsigned i=0;i<original+extras;i++){
  int x,y;char kind;
  if(i<original){
   const SceneAnchor *a=&scene_anchors[i];x=a->x;y=a->y;kind=(char)a->kind;
  }else{
   const CityFurniture *a=&city_furniture[i-original];x=a->x;y=a->y;kind=(char)a->kind;
  }
  if(kind==hidden)continue;
  if(kind=='i'&&!story_city_tour_visible(s))continue;
  story_world_place(&x,&y);
  int dx=x*256+128-cx,dy=y*256+128-cy;
  int forward=dx*fx+dy*fy,side=dx*rx+dy*ry;
  if(forward<85||forward>2200||abs_i(side)>forward*4/3)continue;
  int sx=120+side*160/forward;
  int height=24000/(forward+70);
  if(height>115)height=115;
  if(height<8)height=8;
  if(legacy_scenery){
   if(sx<0||sx>=240||forward>wall_depth[sx])continue;
  }else if(!hd_billboard_visible(sx,height,forward,wall_depth,wall_type,HD_W))continue;
  if(count>=MAX_VISIBLE_BILLBOARDS)continue;
  SceneBillboard item={(int16_t)sx,(int16_t)(80+height/2),
                       (int16_t)height,(int16_t)forward,(uint8_t)kind};
  unsigned j=count++;
  while(j>0u && visible[j-1u].depth<item.depth){
   visible[j]=visible[j-1u];j--;
  }
  visible[j]=item;
 }
 unsigned facing=fx>0?0u:fy>0?1u:fx<0?2u:3u;
 for(unsigned i=0;i<count;i++){
  const SceneBillboard *item=&visible[i];
  draw_billboard(p,item,tick,s,facing);
  restore_occluding_wall(p,item->sx,item->height,item->depth);
 }
 return count;
}
/* Conservative dry-view proof: inspect every tile intersected by each
   full projected floor row, even if a wall would hide that tile. A view
   with any possible moving water is never cached. No hot-loop state or
   water animation is altered. Computed only on the second equal pose. */
static int background_may_see_water(int cx,int cy,int fx,int fy,int rx,int ry){
 int along_x=rx!=0,sign=along_x?rx:ry;
 int previous_fixed=0;
 for(unsigned row=0;row<60u;row++){
  int d=floor_projection[row].distance,u=floor_projection[row].side;
  int fixed=(along_x?cy+fy*d:cx+fx*d)>>8;
  /* Cardinal projection keeps the lateral origin constant. Distance
     and side width decrease monotonically, so rows in the same fixed
     map tile can only visit a subset of the first row's lateral tiles.
     Skip those duplicate map lookups, including on wet views. */
  if(row&&fixed==previous_fixed)continue;
  previous_fixed=fixed;
  int origin=along_x?cx+fx*d:cy+fy*d;
  int a=(origin+sign*((-120*u)>>8))>>8;
  int b=(origin+sign*((119*u)>>8))>>8;
  int lo=a<b?a:b,hi=a>b?a:b;
  for(int v=lo;v<=hi;v++)
   if(story_tile(along_x?v:fixed,along_x?fixed:v)=='~')return 1;
 }
 return 0;
}
#if !defined(__arm__)
/* Independent pre-optimization scan. Keep it out of the cartridge. */
static int background_may_see_water_reference(int cx,int cy,int fx,int fy,int rx,int ry){
 int along_x=rx!=0,sign=along_x?rx:ry;
 for(unsigned row=0;row<60u;row++){
  int d=floor_projection[row].distance,u=floor_projection[row].side;
  int fixed=(along_x?cy+fy*d:cx+fx*d)>>8;
  int origin=along_x?cx+fx*d:cy+fy*d;
  int a=(origin+sign*((-120*u)>>8))>>8;
  int b=(origin+sign*((119*u)>>8))>>8;
  int lo=a<b?a:b,hi=a>b?a:b;
  for(int v=lo;v<=hi;v++)
   if(story_tile(along_x?v:fixed,along_x?fixed:v)=='~')return 1;
 }
 return 0;
}

int hd_debug_water_coverage_equal(int cx,int cy,unsigned facing){
 Story s={0};
 s.facing=facing&3u;
 int fx,fy,rx,ry;
 dirs(&s,&fx,&fy,&rx,&ry);
 return background_may_see_water(cx,cy,fx,fy,rx,ry)==
        background_may_see_water_reference(cx,cy,fx,fy,rx,ry);
}
#endif
/* Near-to-far heightfield projection: a 3-pixel column stops as soon
   as nearer terrain covers its lower pixels. Elevation determines eye
   height, silhouettes, and occlusion. The old city raycaster stays in
   place for its original area and the new outdoor path uses no full
   z-buffer or additional framebuffer. */
static void landscape_perspective(uint8_t *p,const Story *s,unsigned tick){
 hd_landscape_sky(p,s);
 HdSceneCamera cam=hd_scene_camera(s);
 int fx,fy,rx,ry;dirs(s,&fx,&fy,&rx,&ry);
 const StoryTerrainRow *mesh=story_terrain_mesh(s);
 int eye=story_mesh_height(mesh,cam.x,cam.y)+21;
 uint8_t ceiling[80],prior_height[80];memset(ceiling,HD_H,sizeof ceiling);
 memset(prior_height,(unsigned)(eye-21),sizeof prior_height);
 for(unsigned ray_step=0;ray_step<HD_LAND_RAY_STEPS;ray_step++){
  int dist=hd_land_distance[ray_step],scale=hd_land_scale[ray_step];
  const int16_t *sides=hd_land_side[ray_step];
  int wx0=cam.x+fx*dist,wy0=cam.y+fy*dist;
  for(unsigned col=0;col<80u;col++){
   int bottom=ceiling[col];if(bottom<=0)continue;
   int side=sides[col];
   int wx=wx0+rx*side,wy=wy0+ry*side,tx=wx>>8,ty=wy>>8;
   if((unsigned)tx>=STORY_W||(unsigned)ty>=STORY_H)continue;
   char tile=story_tile(tx,ty);
   int rural=tx>=STORY_CITY_W;
   int h=rural?story_mesh_height(mesh,wx,wy):0;
   /* The light follows actual rising/falling ground rather than a
      screen-space checkerboard pattern. */
   unsigned shade=h>(int)prior_height[col]+1;
   prior_height[col]=(uint8_t)h;
   unsigned ink=hd_land_ink(tile,h,shade);
   if(tile=='T'){
    int ox=(wx&255)-128,oy=(wy&255)-128;
    int radius=(ox<0?-ox:ox)+(oy<0?-oy:oy);
    if(radius<150){h+=(150-radius)*27/150;ink=shade?HD_LEAF_DARK:HD_LEAF_LIT;}
   }else if(!rural&&(tile=='#'||tile=='A')){
    h+=(int)hd_district(tx,ty,tile).height;
    ink=shade?HD_STONE_DARK:HD_BRICK_DARK;
   }else if(rural&&tile=='#'){
    ink=HD_STONE_DARK;
   }
   /* The marker only affects this small footprint; don't resolve the
      landmark (or debug-survey state) for every heightfield ray. */
   if((wx&255)>144&&(wx&255)<208&&(wy&255)>144&&(wy&255)<208&&
      hd_land_marker(s,tx,ty)){
    h+=12;ink=HD_COPPER;
   }
   if(tile=='~'&&((wy+(int)(tick&255u)*2)&127)<7)ink=HD_REFLECT;
   int top=76+((eye-h)*scale>>8);
   if(top<0)top=0;
   if(top>=bottom)continue;
   hd_rect(p,(int)col*3,top,3,bottom-top,ink);
   ceiling[col]=(uint8_t)top;
  }
 }
}
/* Real countryside elevations on the urban horizon, before nearer city
   walls are painted. This is sampled only on the eastern approach. */
/* Exact signed C truncation of (col*5+2-120)*(1024+512*k)/160.
   Rise is floor((height-21)*400/(1024+512*k)), height 21..255.
   Both tables are immutable ROM; edited terrain remains sampled live. */
static const int16_t city_horizon_side[48][11]={
 {-755,-1132,-1510,-1888,-2265,-2643,-3020,-3398,-3776,-4153,-4531},
 {-723,-1084,-1446,-1808,-2169,-2531,-2892,-3254,-3616,-3977,-4339},
 {-691,-1036,-1382,-1728,-2073,-2419,-2764,-3110,-3456,-3801,-4147},
 {-659,-988,-1318,-1648,-1977,-2307,-2636,-2966,-3296,-3625,-3955},
 {-627,-940,-1254,-1568,-1881,-2195,-2508,-2822,-3136,-3449,-3763},
 {-595,-892,-1190,-1488,-1785,-2083,-2380,-2678,-2976,-3273,-3571},
 {-563,-844,-1126,-1408,-1689,-1971,-2252,-2534,-2816,-3097,-3379},
 {-531,-796,-1062,-1328,-1593,-1859,-2124,-2390,-2656,-2921,-3187},
 {-499,-748,-998,-1248,-1497,-1747,-1996,-2246,-2496,-2745,-2995},
 {-467,-700,-934,-1168,-1401,-1635,-1868,-2102,-2336,-2569,-2803},
 {-435,-652,-870,-1088,-1305,-1523,-1740,-1958,-2176,-2393,-2611},
 {-403,-604,-806,-1008,-1209,-1411,-1612,-1814,-2016,-2217,-2419},
 {-371,-556,-742,-928,-1113,-1299,-1484,-1670,-1856,-2041,-2227},
 {-339,-508,-678,-848,-1017,-1187,-1356,-1526,-1696,-1865,-2035},
 {-307,-460,-614,-768,-921,-1075,-1228,-1382,-1536,-1689,-1843},
 {-275,-412,-550,-688,-825,-963,-1100,-1238,-1376,-1513,-1651},
 {-243,-364,-486,-608,-729,-851,-972,-1094,-1216,-1337,-1459},
 {-211,-316,-422,-528,-633,-739,-844,-950,-1056,-1161,-1267},
 {-179,-268,-358,-448,-537,-627,-716,-806,-896,-985,-1075},
 {-147,-220,-294,-368,-441,-515,-588,-662,-736,-809,-883},
 {-115,-172,-230,-288,-345,-403,-460,-518,-576,-633,-691},
 {-83,-124,-166,-208,-249,-291,-332,-374,-416,-457,-499},
 {-51,-76,-102,-128,-153,-179,-204,-230,-256,-281,-307},
 {-19,-28,-38,-48,-57,-67,-76,-86,-96,-105,-115},
 {12,19,25,32,38,44,51,57,64,70,76},
 {44,67,89,112,134,156,179,201,224,246,268},
 {76,115,153,192,230,268,307,345,384,422,460},
 {108,163,217,272,326,380,435,489,544,598,652},
 {140,211,281,352,422,492,563,633,704,774,844},
 {172,259,345,432,518,604,691,777,864,950,1036},
 {204,307,409,512,614,716,819,921,1024,1126,1228},
 {236,355,473,592,710,828,947,1065,1184,1302,1420},
 {268,403,537,672,806,940,1075,1209,1344,1478,1612},
 {300,451,601,752,902,1052,1203,1353,1504,1654,1804},
 {332,499,665,832,998,1164,1331,1497,1664,1830,1996},
 {364,547,729,912,1094,1276,1459,1641,1824,2006,2188},
 {396,595,793,992,1190,1388,1587,1785,1984,2182,2380},
 {428,643,857,1072,1286,1500,1715,1929,2144,2358,2572},
 {460,691,921,1152,1382,1612,1843,2073,2304,2534,2764},
 {492,739,985,1232,1478,1724,1971,2217,2464,2710,2956},
 {524,787,1049,1312,1574,1836,2099,2361,2624,2886,3148},
 {556,835,1113,1392,1670,1948,2227,2505,2784,3062,3340},
 {588,883,1177,1472,1766,2060,2355,2649,2944,3238,3532},
 {620,931,1241,1552,1862,2172,2483,2793,3104,3414,3724},
 {652,979,1305,1632,1958,2284,2611,2937,3264,3590,3916},
 {684,1027,1369,1712,2054,2396,2739,3081,3424,3766,4108},
 {716,1075,1433,1792,2150,2508,2867,3225,3584,3942,4300},
 {748,1123,1497,1872,2246,2620,2995,3369,3744,4118,4492},
};
static const uint8_t city_horizon_rise[11][235]={
 {
  0,0,0,1,1,1,2,2,3,3,3,4,4,5,5,5,6,6,7,7,7,8,8,8,9,
  9,10,10,10,11,11,12,12,12,13,13,14,14,14,15,15,16,16,16,17,17,17,18,18,19,
  19,19,20,20,21,21,21,22,22,23,23,23,24,24,25,25,25,26,26,26,27,27,28,28,28,
  29,29,30,30,30,31,31,32,32,32,33,33,33,34,34,35,35,35,36,36,37,37,37,38,38,
  39,39,39,40,40,41,41,41,42,42,42,43,43,44,44,44,45,45,46,46,46,47,47,48,48,
  48,49,49,50,50,50,51,51,51,52,52,53,53,53,54,54,55,55,55,56,56,57,57,57,58,
  58,58,59,59,60,60,60,61,61,62,62,62,63,63,64,64,64,65,65,66,66,66,67,67,67,
  68,68,69,69,69,70,70,71,71,71,72,72,73,73,73,74,74,75,75,75,76,76,76,77,77,
  78,78,78,79,79,80,80,80,81,81,82,82,82,83,83,83,84,84,85,85,85,86,86,87,87,
  87,88,88,89,89,89,90,90,91,91,
 },
 {
  0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,6,
  6,6,7,7,7,7,8,8,8,8,9,9,9,9,10,10,10,10,11,11,11,11,12,12,12,
  13,13,13,13,14,14,14,14,15,15,15,15,16,16,16,16,17,17,17,17,18,18,18,19,19,
  19,19,20,20,20,20,21,21,21,21,22,22,22,22,23,23,23,23,24,24,24,25,25,25,25,
  26,26,26,26,27,27,27,27,28,28,28,28,29,29,29,29,30,30,30,30,31,31,31,32,32,
  32,32,33,33,33,33,34,34,34,34,35,35,35,35,36,36,36,36,37,37,37,38,38,38,38,
  39,39,39,39,40,40,40,40,41,41,41,41,42,42,42,42,43,43,43,44,44,44,44,45,45,
  45,45,46,46,46,46,47,47,47,47,48,48,48,48,49,49,49,50,50,50,50,51,51,51,51,
  52,52,52,52,53,53,53,53,54,54,54,54,55,55,55,55,56,56,56,57,57,57,57,58,58,
  58,58,59,59,59,59,60,60,60,60,
 },
 {
  0,0,0,0,0,0,1,1,1,1,1,2,2,2,2,2,3,3,3,3,3,4,4,4,4,
  4,5,5,5,5,5,6,6,6,6,6,7,7,7,7,7,8,8,8,8,8,8,9,9,9,
  9,9,10,10,10,10,10,11,11,11,11,11,12,12,12,12,12,13,13,13,13,13,14,14,14,
  14,14,15,15,15,15,15,16,16,16,16,16,16,17,17,17,17,17,18,18,18,18,18,19,19,
  19,19,19,20,20,20,20,20,21,21,21,21,21,22,22,22,22,22,23,23,23,23,23,24,24,
  24,24,24,25,25,25,25,25,25,26,26,26,26,26,27,27,27,27,27,28,28,28,28,28,29,
  29,29,29,29,30,30,30,30,30,31,31,31,31,31,32,32,32,32,32,33,33,33,33,33,33,
  34,34,34,34,34,35,35,35,35,35,36,36,36,36,36,37,37,37,37,37,38,38,38,38,38,
  39,39,39,39,39,40,40,40,40,40,41,41,41,41,41,41,42,42,42,42,42,43,43,43,43,
  43,44,44,44,44,44,45,45,45,45,
 },
 {
  0,0,0,0,0,0,0,1,1,1,1,1,1,2,2,2,2,2,2,2,3,3,3,3,3,
  3,4,4,4,4,4,4,5,5,5,5,5,5,5,6,6,6,6,6,6,7,7,7,7,7,
  7,7,8,8,8,8,8,8,9,9,9,9,9,9,10,10,10,10,10,10,10,11,11,11,11,
  11,11,12,12,12,12,12,12,12,13,13,13,13,13,13,14,14,14,14,14,14,15,15,15,15,
  15,15,15,16,16,16,16,16,16,17,17,17,17,17,17,17,18,18,18,18,18,18,19,19,19,
  19,19,19,20,20,20,20,20,20,20,21,21,21,21,21,21,22,22,22,22,22,22,22,23,23,
  23,23,23,23,24,24,24,24,24,24,25,25,25,25,25,25,25,26,26,26,26,26,26,27,27,
  27,27,27,27,27,28,28,28,28,28,28,29,29,29,29,29,29,30,30,30,30,30,30,30,31,
  31,31,31,31,31,32,32,32,32,32,32,32,33,33,33,33,33,33,34,34,34,34,34,34,35,
  35,35,35,35,35,35,36,36,36,36,
 },
 {
  0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,3,
  3,3,3,3,3,3,4,4,4,4,4,4,4,4,5,5,5,5,5,5,5,5,6,6,6,
  6,6,6,6,7,7,7,7,7,7,7,7,8,8,8,8,8,8,8,8,9,9,9,9,9,
  9,9,10,10,10,10,10,10,10,10,11,11,11,11,11,11,11,11,12,12,12,12,12,12,12,
  13,13,13,13,13,13,13,13,14,14,14,14,14,14,14,14,15,15,15,15,15,15,15,16,16,
  16,16,16,16,16,16,17,17,17,17,17,17,17,17,18,18,18,18,18,18,18,19,19,19,19,
  19,19,19,19,20,20,20,20,20,20,20,20,21,21,21,21,21,21,21,22,22,22,22,22,22,
  22,22,23,23,23,23,23,23,23,23,24,24,24,24,24,24,24,25,25,25,25,25,25,25,25,
  26,26,26,26,26,26,26,26,27,27,27,27,27,27,27,27,28,28,28,28,28,28,28,29,29,
  29,29,29,29,29,29,30,30,30,30,
 },
 {
  0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,
  2,2,3,3,3,3,3,3,3,3,3,4,4,4,4,4,4,4,4,4,5,5,5,5,5,
  5,5,5,5,6,6,6,6,6,6,6,6,6,7,7,7,7,7,7,7,7,7,8,8,8,
  8,8,8,8,8,8,9,9,9,9,9,9,9,9,9,10,10,10,10,10,10,10,10,10,11,
  11,11,11,11,11,11,11,11,12,12,12,12,12,12,12,12,12,13,13,13,13,13,13,13,13,
  13,14,14,14,14,14,14,14,14,14,15,15,15,15,15,15,15,15,15,16,16,16,16,16,16,
  16,16,16,17,17,17,17,17,17,17,17,17,18,18,18,18,18,18,18,18,18,19,19,19,19,
  19,19,19,19,19,20,20,20,20,20,20,20,20,20,21,21,21,21,21,21,21,21,21,22,22,
  22,22,22,22,22,22,22,23,23,23,23,23,23,23,23,23,24,24,24,24,24,24,24,24,25,
  25,25,25,25,25,25,25,25,26,26,
 },
 {
  0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,2,2,2,2,
  2,2,2,2,2,2,3,3,3,3,3,3,3,3,3,3,4,4,4,4,4,4,4,4,4,
  4,4,5,5,5,5,5,5,5,5,5,5,6,6,6,6,6,6,6,6,6,6,7,7,7,
  7,7,7,7,7,7,7,8,8,8,8,8,8,8,8,8,8,8,9,9,9,9,9,9,9,
  9,9,9,10,10,10,10,10,10,10,10,10,10,11,11,11,11,11,11,11,11,11,11,12,12,
  12,12,12,12,12,12,12,12,12,13,13,13,13,13,13,13,13,13,13,14,14,14,14,14,14,
  14,14,14,14,15,15,15,15,15,15,15,15,15,15,16,16,16,16,16,16,16,16,16,16,16,
  17,17,17,17,17,17,17,17,17,17,18,18,18,18,18,18,18,18,18,18,19,19,19,19,19,
  19,19,19,19,19,20,20,20,20,20,20,20,20,20,20,20,21,21,21,21,21,21,21,21,21,
  21,22,22,22,22,22,22,22,22,22,
 },
 {
  0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,2,
  2,2,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,3,3,3,3,4,4,4,
  4,4,4,4,4,4,4,4,5,5,5,5,5,5,5,5,5,5,5,5,6,6,6,6,6,
  6,6,6,6,6,6,7,7,7,7,7,7,7,7,7,7,7,7,8,8,8,8,8,8,8,
  8,8,8,8,9,9,9,9,9,9,9,9,9,9,9,9,10,10,10,10,10,10,10,10,10,
  10,10,11,11,11,11,11,11,11,11,11,11,11,11,12,12,12,12,12,12,12,12,12,12,12,
  13,13,13,13,13,13,13,13,13,13,13,13,14,14,14,14,14,14,14,14,14,14,14,15,15,
  15,15,15,15,15,15,15,15,15,15,16,16,16,16,16,16,16,16,16,16,16,17,17,17,17,
  17,17,17,17,17,17,17,17,18,18,18,18,18,18,18,18,18,18,18,19,19,19,19,19,19,
  19,19,19,19,19,19,20,20,20,20,
 },
 {
  0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,
  1,2,2,2,2,2,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,3,3,3,
  3,3,4,4,4,4,4,4,4,4,4,4,4,4,5,5,5,5,5,5,5,5,5,5,5,
  5,5,6,6,6,6,6,6,6,6,6,6,6,6,6,7,7,7,7,7,7,7,7,7,7,
  7,7,7,8,8,8,8,8,8,8,8,8,8,8,8,8,9,9,9,9,9,9,9,9,9,
  9,9,9,10,10,10,10,10,10,10,10,10,10,10,10,10,11,11,11,11,11,11,11,11,11,
  11,11,11,11,12,12,12,12,12,12,12,12,12,12,12,12,12,13,13,13,13,13,13,13,13,
  13,13,13,13,13,14,14,14,14,14,14,14,14,14,14,14,14,15,15,15,15,15,15,15,15,
  15,15,15,15,15,16,16,16,16,16,16,16,16,16,16,16,16,16,17,17,17,17,17,17,17,
  17,17,17,17,17,17,18,18,18,18,
 },
 {
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,
  1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,
  3,3,3,3,3,3,3,4,4,4,4,4,4,4,4,4,4,4,4,4,4,5,5,5,5,
  5,5,5,5,5,5,5,5,5,5,6,6,6,6,6,6,6,6,6,6,6,6,6,6,7,
  7,7,7,7,7,7,7,7,7,7,7,7,7,8,8,8,8,8,8,8,8,8,8,8,8,
  8,8,9,9,9,9,9,9,9,9,9,9,9,9,9,9,10,10,10,10,10,10,10,10,10,
  10,10,10,10,10,11,11,11,11,11,11,11,11,11,11,11,11,11,11,12,12,12,12,12,12,
  12,12,12,12,12,12,12,12,12,13,13,13,13,13,13,13,13,13,13,13,13,13,13,14,14,
  14,14,14,14,14,14,14,14,14,14,14,14,15,15,15,15,15,15,15,15,15,15,15,15,15,
  15,16,16,16,16,16,16,16,16,16,
 },
 {
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,
  1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,3,3,3,
  3,3,3,3,3,3,3,3,3,3,3,3,4,4,4,4,4,4,4,4,4,4,4,4,4,
  4,4,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,6,6,6,6,6,6,6,
  6,6,6,6,6,6,6,6,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,8,8,
  8,8,8,8,8,8,8,8,8,8,8,8,8,8,9,9,9,9,9,9,9,9,9,9,9,
  9,9,9,9,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,11,11,11,11,11,11,
  11,11,11,11,11,11,11,11,11,11,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,
  13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,14,14,14,14,14,14,14,14,14,
  14,14,14,14,14,14,15,15,15,15,
 },
};
#if !defined(__arm__)
/* Independent arithmetic reference for every immutable table entry. */
int hd_city_horizon_tables_valid(void){
 for(int c=0;c<48;c++)for(int k=0;k<11;k++)
  if(city_horizon_side[c][k]!=(c*5+2-120)*(1024+512*k)/160)return 0;
 for(int k=0;k<11;k++)for(int h=0;h<235;h++)
  if(city_horizon_rise[k][h]!=h*400/(1024+512*k))return 0;
 return 1;
}
#endif
static void city_land_horizon(uint8_t *p,const Story *s,int cx,int cy,int fx,int fy,int rx,int ry){
 if(s->x<32u)return;
 const StoryTerrainRow *mesh=story_terrain_mesh(s);
 for(int col=0;col<48;col++){
  int top=79;
  const int16_t *sides=city_horizon_side[col];
  for(int k=0;k<11;k++){
   int dist=1024+512*k,side=sides[k];
   int wx=cx+fx*dist+rx*side,wy=cy+fy*dist+ry*side;
   if(!story_rural(wx>>8,wy>>8))continue;
   int h=story_mesh_height(mesh,wx,wy);
   if(h<=21)continue;
   int y=76-city_horizon_rise[k][h-21];
   if(y<top)top=y;
  }
  if(top<79){
   hd_rect(p,col*5,top,5,79-top,HD_LEAF_DARK);
   hd_rect(p,col*5,top,5,1,HD_STONE_LIT);
  }
 }
}
/* During a fight, the current backdrop and the four exploration floor
   snapshots have exclusive owners. Revoke their town keys on release. */
static const Story *battle_story;
void hd_battle_environment_release(void){
 if(hd_environment_cache.valid==2u){
  hd_environment_cache.valid=hd_environment_cache.checked=0;
  wall_cache_valid=0;
  hd_floor_revisit_reset();
  battle_story=0;
 }
}
#if !defined(__arm__)
static unsigned battle_room_builds,battle_room_hits;
unsigned hd_debug_battle_room_builds(void){return battle_room_builds;}
unsigned hd_debug_battle_room_hits(void){return battle_room_hits;}
#endif
static unsigned battle_city(uint8_t *p,const Story *s,const HdBattleLocation *at,
                            int cx,int cy,unsigned tick){
 wall_cache_valid=0;
 set_sky(p,tick,(int)hd_battle_heading(at),cx,cy);
 city_land_horizon(p,s,cx,cy,at->fx,at->fy,at->rx,at->ry);
 cast_walls(p,cx,cy,at->fx,at->fy,at->rx,at->ry);
 floor_render(p,s,cx,cy,at->fx,at->fy,at->rx,at->ry,tick);
 return render_billboards(p,cx,cy,at->fx,at->fy,at->rx,at->ry,tick,s,at->rival);
}
#if !defined(__arm__)
/* Raw city-camera oracle for the host. Bypass all fight pose/cache state. */
void hd_debug_battle_city(uint8_t *p,const Story *s,const HdBattleLocation *at,
                          unsigned tick){
 (void)battle_city(p,s,at,at->x,at->y,tick);
}
HdBattleWall hd_debug_city_wall(unsigned x){
 if(!wall_type[x])return (HdBattleWall){.depth=UINT16_MAX};
 unsigned bottom=79u+wall_half_height[wall_depth[x]>>5];
 return (HdBattleWall){wall_depth[x],(uint8_t)(wall_top_at(x)<0?0:wall_top_at(x)),(uint8_t)(bottom<140u?bottom:140u)};
}
unsigned hd_debug_battle_patch_bytes(unsigned pose){return 4u*floor_revisit.battle.words[pose];}
#endif
static void battle_paint_view(uint8_t *p,const Story *s,const HdBattleLocation *at,
                              unsigned pose){
 HdBattleViews *views=&floor_revisit.battle;
 HdBattleLocation camera=hd_battle_pose(*at,pose);
 unsigned count=battle_city(p,s,at,camera.x,camera.y,views->entry_tick);
 views->near[pose].kind=0;
 for(unsigned i=0;i<count;i++)
  if(visible[i].depth<HD_BATTLE_MAX_FIGHTER_DEPTH)views->near[pose]=visible[i];
 unsigned nearest=UINT16_MAX;
 for(unsigned i=0;i<WALL_RAYS;i++){
  unsigned x=i?ray_end[i-1u]:0u;
  HdBattleWall wall={.depth=UINT16_MAX};
  if(wall_type[x]){
   wall.depth=wall_depth[x];wall.top=(uint8_t)(wall_top_at(x)<0?0:wall_top_at(x));
   if(wall.depth<nearest)nearest=wall.depth;
   unsigned bottom=79u+wall_half_height[wall.depth>>5];
   wall.bottom=(uint8_t)(bottom<140u?bottom:140u);
  }
  views->walls[pose][i]=wall;
 }
 views->nearest_wall[pose]=(uint16_t)nearest;
#if !defined(__arm__)
 ++battle_room_builds;
#endif
}
#if defined(DANNY_STREET_CACHE)
static int street_bank_view(uint8_t *p,const Story *s,const HdBattleLocation *at,unsigned pose){
 if(!at->rival||s->x>=32u)return 0;
 unsigned index=hd_street_index(story_world_seed(),s->cult_enemy,at->facing,pose);
 if(!hd_street_bank[index])return 0;
 const uint32_t *view=street_data(hd_street_bank[index]);
 HdBattleViews *views=&floor_revisit.battle;
 HdBattleLocation camera=hd_battle_pose(*at,pose);
 set_sky(p,views->entry_tick,(int)hd_battle_heading(at),camera.x,camera.y);
 street_spans(p,street_data(view[0]));
 const uint32_t *water=street_data(view[1]);
 for(unsigned n=*water++;n;n--){
  uint32_t item=*water++;
  if((((item>>16)+views->entry_tick*2u)&63u)<4u)p[item&65535u]=HD_GLASS_LIT;
 }
 memcpy(views->walls[pose],street_data(view[2]),sizeof views->walls[pose]);
 views->nearest_wall[pose]=(uint16_t)view[3];
 views->near[pose].kind=0;
 unsigned count=view[4];view+=5;
 for(unsigned i=0;i<count;i++){
  const uint32_t *layer=street_data(view[i]);
  unsigned kind=layer[0];
  if(kind=='i'&&!story_city_tour_visible(s))continue;
  street_spans(p,street_data(layer[1+street_variant(s,kind)]));
 }
 return 1;
}
#endif
static int battle_environment(uint8_t *p,const Story *s,unsigned tick){
 HdBattleLocation at;
 if(s->cult_enemy==STORY_SPAR_PARTNER){hd_battle_environment_release();return 0;}
 /* Unplaced/legacy battle states still use their saved map location. */
 if(!hd_battle_location(s,&at))at=hd_battle_saved_origin(s);
 HdBattleViews *views=&floor_revisit.battle;
 unsigned key=(unsigned)s->cult_enemy|((unsigned)s->slot<<2)|
   ((unsigned)s->terrain_style<<3)|((unsigned)hd_mara_absent(s)<<11)|
   ((unsigned)story_city_tour_visible(s)<<12)|((unsigned)s->art_steps<<13)|
   ((unsigned)s->song_steps<<16)|((unsigned)s->project_style<<19);
 unsigned world=story_world_revision(),brush=story_brush_revision(s->slot);
 int fresh=hd_environment_cache.valid!=2u||views->x!=at.x||views->y!=at.y||
           views->fx!=at.fx||views->fy!=at.fy||hd_environment_cache.sky_key!=key||
           hd_environment_cache.checked!=world||hd_environment_cache.wet!=brush;
 unsigned pose=(unsigned)((hd_battle_camera_side(story_brawl_x(s))-HD_BATTLE_SIDE)/8+HD_BATTLE_CENTER);
 if(fresh){
  views->x=at.x;views->y=at.y;views->fx=at.fx;views->fy=at.fy;
  views->entry_tick=tick;
  memset(views->words,0,sizeof views->words);
  hd_environment_cache.sky_key=key;hd_environment_cache.checked=world;hd_environment_cache.wet=brush;
  hd_environment_cache.valid=2u;
 }
 battle_story=s;
#if defined(DANNY_STREET_CACHE)
 if(fresh||views->active!=pose){
  if(street_bank_view((uint8_t *)hd_environment_cache.pixels,s,&at,pose)){
   views->active=pose;
   return 1;
  }
 }
#endif
 if(fresh){
  battle_paint_view(p,s,&at,HD_BATTLE_CENTER);
  hd_background_copy(hd_environment_cache.pixels,p);
  views->active=HD_BATTLE_CENTER;
  /* Paint the four sidestep views while the bout cuts in. Each one is a
     whole city render, so leaving them to the first step stalled that
     step for two long frames. Views too different to pack still paint
     on demand below. */
  for(unsigned v=0;v<HD_BATTLE_VIEWS;v++){
   if(v==HD_BATTLE_CENTER)continue;
   battle_paint_view(p,s,&at,v);
   views->words[v]=hd_battle_pack(hd_battle_delta(views,v),
                                  hd_environment_cache.pixels,p,HD_BYTES/4u);
  }
 }
 if(pose!=views->active){
  if(views->active!=HD_BATTLE_CENTER){
   if(views->words[views->active])
    hd_battle_apply(hd_environment_cache.pixels,hd_battle_delta(views,views->active));
   else{
    /* A future denser art set can always recover the exact centre. */
    battle_paint_view(p,s,&at,HD_BATTLE_CENTER);
    hd_background_copy(hd_environment_cache.pixels,p);
   }
  }
  views->active=pose;
  if(pose!=HD_BATTLE_CENTER){
   uint32_t *patch=hd_battle_delta(views,pose);
   if(views->words[pose])hd_battle_apply(hd_environment_cache.pixels,patch);
   else{
    battle_paint_view(p,s,&at,pose);
    views->words[pose]=hd_battle_pack(patch,hd_environment_cache.pixels,p,HD_BYTES/4u);
    hd_background_copy(hd_environment_cache.pixels,p);
    return 1;
   }
  }
 }
#if !defined(__arm__)
 if(!fresh||pose!=HD_BATTLE_CENTER)++battle_room_hits;
#endif
 return 1;
}
/* Shared optical framing. The camera moves the picture upward by a
   fixed number of scanlines, including skyline, actors, and wall caps.
   The raw city snapshot is retained for subsequent depth restoration. */
static void battle_present(uint8_t *p,int hud){
 const uint8_t *raw=(const uint8_t *)hd_environment_cache.pixels;
 unsigned first=hud?20u:0u,last=hud?140u:HD_H-HD_BATTLE_CROP;
 hd_render_copy(p+first*HD_W,raw+(first+HD_BATTLE_CROP)*HD_W,(last-first)*HD_W);
 if(!hud)hd_rect(p,0,(int)last,HD_W,HD_H-(int)last,HD_ROAD);
}
int hd_battle_environment(uint8_t *p,const Story *s,unsigned tick){
 if(!battle_environment(p,s,tick))return 0;
 battle_present(p,0);hd_rain_draw(p,tick);
 return 1;
}
#if !defined(__arm__)
int hd_debug_battle_backdrop(uint8_t *p,const Story *s,unsigned tick){
 if(!battle_environment(p,s,tick))return 0;
 hd_background_copy(p,hd_environment_cache.pixels);
 return 1;
}
#endif
int hd_battle_stage(uint8_t *p,const Story *s,unsigned tick){
 if(!battle_environment(p,s,tick))return 0;
 battle_present(p,1);
 return 1;
}
/* Restore only solid wall pixels closer than this fighter. The native
   ray depths and variable roof/ground edges belong to its active pose.
   Joining adjacent equal-height spans avoids repainting each texture. */
static void battle_restore_walls(uint8_t *p,int left,int right,int depth){
 const HdBattleViews *views=&floor_revisit.battle;
 const HdBattleWall *walls=views->walls[views->active];
 const uint8_t *scene=(const uint8_t *)hd_environment_cache.pixels;
 for(unsigned ray=0;ray<WALL_RAYS;){
  int x=ray?ray_end[ray-1u]:0;
  HdBattleWall wall=walls[ray++];
  if(x>=right)break;
  if(wall.depth>=depth)continue;
  while(ray<WALL_RAYS&&walls[ray].depth<depth&&walls[ray].top==wall.top&&
        walls[ray].bottom==wall.bottom)ray++;
  int end=ray_end[ray-1u];
  if(x<left)x=left;
  if(end>right)end=right;
  if(x>=end)continue;
  for(int y=wall.top<HD_BATTLE_CROP?HD_BATTLE_CROP:wall.top;y<wall.bottom;y++){
   int offset=y*HD_W+x;
   memcpy(p+offset-HD_BATTLE_CROP*HD_W,scene+offset,(unsigned)(end-x));
  }
 }
}
void hd_battle_occlude(uint8_t *p,int screen_x,int depth){
 if(hd_environment_cache.valid!=2u)return;
 const HdBattleViews *views=&floor_revisit.battle;
 /* At the closest admissible depth every supported hand, foot and
    shadow fits this 160-pixel interval around the ground projection. */
 int left=screen_x-80,right=screen_x+81;
 if(left<0)left=0;
 if(right>HD_W)right=HD_W;
 if(views->nearest_wall[views->active]<depth)battle_restore_walls(p,left,right,depth);
 const SceneBillboard *item=&views->near[views->active];
 if(item->kind&&item->depth<depth){
  unsigned facing=views->fx>0?0u:views->fy>0?1u:views->fx<0?2u:3u;
  SceneBillboard shifted=*item;shifted.ground-=HD_BATTLE_CROP;
  draw_billboard(p,&shifted,views->entry_tick,battle_story,facing);
  int radius=hd_billboard_radius(item->height);
  battle_restore_walls(p,item->sx-radius,item->sx+radius+1,item->depth);
 }
}
void hd_battle_weather(uint8_t *p,unsigned tick){hd_rain_draw(p,tick);}
/* A wet street view used to repaint its whole floor every frame because
   four of every 64 water phases light up. The memo now keeps each water
   sample as a 64+64*light+phase marker (palette inks stay below 64), and
   each frame only resolves those markers inside the rows that hold them.
   The two 60-byte row bounds are the only new memory. */
static uint8_t water_row_lo[60] __attribute__((section(".ewram")));
static uint8_t water_row_hi[60] __attribute__((section(".ewram")));
typedef uint32_t WaterWord __attribute__((may_alias));
static void water_rows_find(const uint8_t *p){
 const WaterWord *word=(const WaterWord *)(const void *)(p+HD_FLOOR_TOP*HD_W);
 for(unsigned y=0;y<60u;y++,word+=HD_W/4){
  unsigned lo=0,hi=0;
  for(unsigned i=0;i<HD_W/4u;i++)if(word[i]&0xc0c0c0c0u){if(!hi)lo=i;hi=i+1u;}
  water_row_lo[y]=(uint8_t)lo;water_row_hi[y]=(uint8_t)hi;
 }
}
static void water_glints_paint(uint8_t *p,unsigned tick){
 const unsigned shift=2u*tick;
 uint8_t *row=p+HD_FLOOR_TOP*HD_W;
 for(unsigned y=0;y<60u;y++,row+=HD_W){
  WaterWord *word=(WaterWord *)(void *)row;
  for(unsigned i=water_row_lo[y];i<water_row_hi[y];i++){
   if(!(word[i]&0xc0c0c0c0u))continue;
   uint8_t *px=row+4u*i;
   for(unsigned k=0;k<4u;k++){
    unsigned c=px[k];
    if(c<64u)continue;
    px[k]=(uint8_t)(((c+shift)&63u)<4u?HD_GLASS_LIT:c>=128u?HD_REFLECT:HD_GLASS);
   }
  }
 }
}
void hd_first_person_draw(uint8_t *p,const Story *s,unsigned tick){
 hd_battle_environment_release();
 /* An overhead snapshot contains terrain only, never perspective walls.
    The wall shade cache itself remains valid for its original pose. */
 if(hd_environment_cache.valid==HD_ENV_ISOMETRIC)
  hd_environment_cache.valid=hd_environment_cache.checked=0;
 static unsigned prior_world;
 unsigned world=story_world_revision();
 if(prior_world!=world){
  wall_cache_valid=0;hd_environment_cache.valid=hd_environment_cache.checked=0;
  hd_floor_revisit_reset();prior_world=world;
 }
 if(story_rural(s->x,s->y)){landscape_perspective(p,s,tick);return;}
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 gba_profile_begin();
 gba_profile_wallshade_pending=0u;
 uint32_t profile_last=0u,profile_now=0u;
 uint32_t profile_sky,profile_walls,profile_wallshade,profile_floor,profile_billboards;
#endif
 int fx,fy,rx,ry;
 dirs(s,&fx,&fy,&rx,&ry);
 HdSceneCamera camera=hd_scene_camera(s);
 int camx=camera.x,camy=camera.y;
 int warm=wall_cache_valid&&wall_cam_x==camx&&wall_cam_y==camy&&
          wall_cam_fx==fx&&wall_cam_fy==fy;
 /* Terrain edits may change the distant hills while the city camera
    itself remains unchanged. Invalidate only the background memo. */
 static unsigned horizon_revision,horizon_style,horizon_slot=2u;
 unsigned revision=story_brush_revision(s->slot);
 if(horizon_revision!=revision||horizon_style!=s->terrain_style||horizon_slot!=s->slot){
  hd_environment_cache.valid=hd_environment_cache.checked=0;
  horizon_revision=revision;horizon_style=s->terrain_style;horizon_slot=s->slot;
 }
 int allow=1;
#if !defined(__arm__)
 allow=!(legacy_scenery||reference_restore||reference_floor||reference_ray||reference_shades);
#endif
 if(!warm||!allow)hd_environment_cache.valid=hd_environment_cache.checked=0;
 unsigned sky_key=hd_background_sky_key(tick);
 int cached=allow&&warm&&hd_environment_cache.valid;
 int reused=cached&&hd_environment_cache.sky_key==sky_key;
 if(reused){
  hd_background_copy(p,hd_environment_cache.pixels);
#if !defined(__arm__)
  debug_background_hits++;
#endif
 }else{
  set_sky(p,tick,s->facing,camx,camy);
  city_land_horizon(p,s,camx,camy,fx,fy,rx,ry);
 }
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 profile_now=gba_profile_clock();
 profile_sky=profile_now-profile_last;profile_last=profile_now;
#endif
 /* Walls use no destination reads. Paint them first so the floor can
    omit only pixels those same opaque columns already cover. */
 if(!reused)cast_walls(p,camx,camy,fx,fy,rx,ry);
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 profile_now=gba_profile_clock();
 profile_walls=profile_now-profile_last;profile_last=profile_now;
 profile_wallshade=gba_profile_wallshade_pending;
#endif
 if(!reused&&cached){
  /* The dry, exact-pose memo already contains every opaque floor/wall
     pixel in rows 80..139. Sky and distant-hill lighting cannot change
     this band. Refresh the surrounding rows after the normal sky/wall
     pass and retain the lower band without another floor paint. */
  const unsigned start=HD_FLOOR_TOP*HD_W,end=start+HD_FLOOR_BYTES;
  uint8_t *memo=(uint8_t *)hd_environment_cache.pixels;
  hd_render_copy(p+start,memo+start,HD_FLOOR_BYTES);
  hd_render_copy(memo,p,start);
  hd_render_copy(memo+end,p+end,HD_BYTES-end);
  hd_environment_cache.sky_key=sky_key;
#if !defined(__arm__)
  debug_sky_refreshes++;
#endif
 }else if(!reused){
  HdFloorKey key={camx,camy,(unsigned)s->facing&3u,1u};
  int slot=allow?hd_floor_revisit_find(&key):-1;
  if(slot>=0){
   /* Recompute wall depths and upper pixels for the current camera
      as usual, then restore the exact opaque lower region. This is
      independent of sky phase and live foreground object state. */
   hd_floor_revisit_restore(p,(unsigned)slot);
   hd_environment_cache.checked=1;hd_environment_cache.wet=0;
#if !defined(__arm__)
   debug_floor_replays++;
#endif
  }else{
   /* The second frame at one pose becomes the memo. When water may be
      in view, paint it as phase markers that each frame resolves. */
   if(allow&&warm&&!hd_environment_cache.checked){
    hd_environment_cache.wet=(unsigned)background_may_see_water(camx,camy,fx,fy,rx,ry);
    hd_environment_cache.checked=1;
   }
   floor_water_encode=allow&&warm&&hd_environment_cache.wet;
   floor_render(p,s,camx,camy,fx,fy,rx,ry,tick);
   if(floor_water_encode)water_rows_find(p);
   if(allow&&!warm&&hd_floor_revisit_admit(&key)){
    hd_environment_cache.wet=(unsigned)background_may_see_water(camx,camy,fx,fy,rx,ry);
    hd_environment_cache.checked=1;
    if(!hd_environment_cache.wet)hd_floor_revisit_store(p,&key);
   }
  }
  if(allow&&warm){
   hd_background_copy(hd_environment_cache.pixels,p);
   hd_environment_cache.sky_key=sky_key;hd_environment_cache.valid=1;
   if(floor_water_encode){
    floor_water_encode=0;
    water_glints_paint(p,tick);
#if !defined(__arm__)
    debug_wet_memos++;
#endif
   }
  }
 }
 /* Both memo paths restore the marked water band. */
 if(cached&&hd_environment_cache.wet)water_glints_paint(p,tick);
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 profile_now=gba_profile_clock();
 profile_floor=profile_now-profile_last;profile_last=profile_now;
#endif
 render_billboards(p,camx,camy,fx,fy,rx,ry,tick,s,0);
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 profile_now=gba_profile_clock();
 profile_billboards=profile_now-profile_last;profile_last=profile_now;
#endif
 /* Dynamic weather is always painted after the cached environment. */
#if !defined(__arm__)
 if(reference_floor||legacy_scenery){
  for(unsigned i=0;i<24u;i++){
   unsigned v=texel(i+31u,i*7u+41u);
   int x=(int)((v+tick*2u)%252u)-8;
   int y=20+(int)(((v>>9)+tick*3u)%116u);
   hd_line(p,x,y,x-2,y+4+(int)(i&3u),
           (i&3u)==0u?HD_STONE_LIT:HD_GLASS_LIT);
  }
 }else
#endif
 hd_rain_draw(p,tick);
#if defined(GBA_PROFILE_RENDER) && defined(__arm__)
 profile_now=gba_profile_clock();
 R16(0x04000102)=0u;R16(0x04000106)=0u;
 gba_profile_publishing=1u;
 gba_profile_sky_cycles=profile_sky;
 gba_profile_wall_cycles=profile_walls;
 /* Exclude the separate billboard occlusion restoration from walls. */
 gba_profile_wallshade_cycles=profile_wallshade;
 gba_profile_floor_cycles=profile_floor;
 gba_profile_billboard_cycles=profile_billboards;
 gba_profile_weather_cycles=profile_now-profile_last;
 gba_profile_total_cycles=profile_now;
 ++gba_profile_frames;
 gba_profile_publishing=0u;
#endif
}

