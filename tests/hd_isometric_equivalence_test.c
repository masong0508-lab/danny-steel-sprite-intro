/* Include the real painter so exact screen coordinates, including those
   between quarter-tile positions, can reach its private building function. */
#define HD_ISO_STAMP_TEST 1
#include "../src/hd_isometric.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void reference_isometric_draw(uint8_t *,const Story *,unsigned);
void reference_building(uint8_t *,int,int,int,int,unsigned,char,int,int,int);

enum { GUARD = 64, SENTINEL = 0xa7 };
typedef struct {
 _Alignas(4) uint8_t before[GUARD],pixel[HD_BYTES],after[GUARD];
} GuardedFrame;
static GuardedFrame expected,actual;
static unsigned scenes,parcels;

static void reset_frames(void){
 memset(&expected,SENTINEL,sizeof expected);
 memset(&actual,SENTINEL,sizeof actual);
}
static void check_frames(const char *kind,int x,int y,unsigned facing,
                         unsigned phase,unsigned tick){
 for(unsigned i=0;i<GUARD;i++)
  assert(expected.before[i]==SENTINEL&&expected.after[i]==SENTINEL&&
         actual.before[i]==SENTINEL&&actual.after[i]==SENTINEL);
 if(memcmp(actual.pixel,expected.pixel,HD_BYTES)){
  for(unsigned i=0;i<HD_BYTES;i++)if(actual.pixel[i]!=expected.pixel[i]){
   fprintf(stderr,"%s seed %u at (%d,%d) facing %u phase %u tick %u: "
           "pixel (%u,%u) expected %u got %u\n",kind,story_world_seed(),x,y,
           facing,phase,tick,i%HD_W,i/HD_W,expected.pixel[i],actual.pixel[i]);
   exit(1);
  }
 }
}

static void walk_frames(Story *s,int x,int y,int previous_x,int previous_y){
 static const unsigned ticks[]={0,17,24,49,91,127,179};
 story_world_place(&x,&y);
 story_world_place(&previous_x,&previous_y);
 assert(!story_solid(x,y)&&!story_solid(previous_x,previous_y));
 assert(abs(x-previous_x)+abs(y-previous_y)==1);
 s->x=(uint8_t)x;s->y=(uint8_t)y;
 for(unsigned facing=0;facing<4;facing++)for(unsigned phase=0;phase<=4;phase++){
  s->prev_x=(uint8_t)(phase?previous_x:x);s->prev_y=(uint8_t)(phase?previous_y:y);
  s->facing=(uint8_t)facing;s->anim=(uint8_t)phase;
  unsigned tick=ticks[(story_world_seed()+phase+facing+x+y)%7u];
  Story original;
  memcpy(&original,s,sizeof original);
  reset_frames();
  reference_isometric_draw(expected.pixel,s,tick);
  assert(!memcmp(s,&original,sizeof original));
  hd_isometric_draw(actual.pixel,s,tick);
  assert(!memcmp(s,&original,sizeof original));
  check_frames("scene",x,y,facing,phase,tick);
  scenes++;
 }
}

/* Independently require visible pixels on the one-pixel-inside cases and
   a completely untouched canvas on the fully clipped cases. */
static void parcel(int wx,int wy,int sx,int sy,int depth,int painted){
 reset_frames();
 char type=story_tile(wx,wy);
 assert(type=='#'||type=='A');
 reference_building(expected.pixel,sx,sy,wx,wy,0,type,120,88,depth);
 building(actual.pixel,sx,sy,wx,wy,0,type,120,88,depth);
 check_frames("building",sx,sy,0,0,0);
 unsigned i=0;
 while(i<HD_BYTES&&expected.pixel[i]==SENTINEL)i++;
 if((i<HD_BYTES)!=painted){
  fprintf(stderr,"Invalid building fixture world (%d,%d), screen (%d,%d), depth %d\n",
          wx,wy,sx,sy,depth);
  exit(1);
 }
 parcels++;
}

static void boundary_cases(void){
 story_world_set(0);
 /* (29,4) has two exposed faces and a 52-pixel roof with a chimney;
    Potheads at (21,11) has a 27-pixel roof and an exposed sign face. */
 for(int shop=0;shop<=1;shop++){
  int wx=shop?21:29,wy=shop?11:4;
  int left=shop?-84:-32,below=shop?27+173:52+164;
  for(int delta=-1;delta<=1;delta++){
   parcel(wx,wy,left+delta,80,999,delta==1);
   /* At the right edge only the ordinary fixture has an exposed front. */
   parcel(wx,wy,240+delta,80,999,delta==-1&&!shop);
   parcel(wx,wy,104,-16+delta,999,delta==1);
   parcel(wx,wy,104,below+delta,999,delta==-1);
  }
 }
 /* One shadow column remains while the entire base is off the left. */
 parcel(21,11,-83,80,999,1);
 assert(expected.pixel[(80-27-12)*HD_W]==HD_SHADOW);
 /* The actor cuts the roof at both camera positions. The shifted sign
    clears the actor and retains its pier, while the central sign hides. */
 parcel(21,11,110,80,0,1);
 assert(expected.pixel[86*HD_W+142]==HD_SHADOW);
 assert(expected.pixel[40*HD_W+145]==HD_LEAF_DARK);
 parcel(21,11,90,80,0,1);
 assert(expected.pixel[40*HD_W+125]==SENTINEL);
 assert(expected.pixel[86*HD_W+122]==SENTINEL);
 /* A hidden sign can also belong to a fully standing roof. */
 parcel(21,11,60,80,0,1);
 assert(expected.pixel[40*HD_W+95]==SENTINEL);
}

/* Independently paint the old background at every destination
   alignment, including guarded odd-address host callers. */
static void verify_night_copy(void){
 static uint8_t want[HD_BYTES+136] __attribute__((aligned(4)));
 static uint8_t got[HD_BYTES+136] __attribute__((aligned(4)));
 for(unsigned offset=0;offset<4u;offset++){
  memset(want,SENTINEL,sizeof want);memset(got,SENTINEL,sizeof got);
  uint8_t *p=want+GUARD+offset;
  hd_rect(p,0,0,HD_W,34,HD_ROAD_COOL);
  hd_rect(p,0,34,HD_W,50,HD_STONE_DARK);
  hd_rect(p,0,84,HD_W,42,HD_ROAD);
  hd_rect(p,0,126,HD_W,34,HD_ROAD_COOL);
  for(int i=-1;i<13;i++){
   int x=i*22-8,h=8+(i*i*7+11)%19;
   hd_rect(p,x,32-h,22,h,HD_STONE_DARK);
   hd_rect(p,x+2,32-h-2,18,2,HD_ROAD_COOL);
   for(int w=5;w<19;w+=7)hd_rect(p,x+w,32-h+5,2,3,HD_GLASS);
  }
  night(got+GUARD+offset);
  assert(!memcmp(want,got,sizeof want));
 }
 puts("Isometric night: 153600 exact backdrop bytes at four alignments, guards intact");
}
/* Compare every baked tuple and mask, with no assumption about which
   face is visible. Include clipping and unaligned destination origins. */
static void verify_building_stamps(void){
 static const unsigned heights[]={27,32,36,40,42,44,46,52};
 static const int positions[][2]={{104,80},{-31,80},{-3,80},{232,80},
                                  {104,-3},{104,194},{103,71},{-40,80}};
 unsigned count=0,tuples=0;
 for(unsigned hi=0;hi<sizeof heights/sizeof heights[0];hi++)
  for(unsigned v=0;v<8u;v++)for(unsigned roof=20;roof<=25;roof++){
   unsigned h=heights[hi];
   if(!hd_building_index(h,v,roof))continue;
   ++tuples;
   for(unsigned mask=0;mask<8u;mask++)
    for(unsigned i=0;i<sizeof positions/sizeof positions[0];i++){
     int x=positions[i][0],y=positions[i][1];
     reset_frames();
     building_surface_live(expected.pixel,x,y,h,v,roof,mask&1u,mask&2u,mask&4u);
     assert(hd_building_stamp(actual.pixel,x,y,h,v,roof,mask));
     check_frames("baked building",x,y,mask,h,roof);count++;
    }
  }
 assert(tuples==35u&&count==2240u);
 /* Check the whole canonical map and the existing one-cell margins. */
 for(int y=-1;y<=STORY_H;y++)for(int x=-1;x<=STORY_W;x++)
  for(unsigned kind=0;kind<2u;kind++){
   HdDistrict d=hd_district_source(x,y,kind?'A':'#');
   unsigned roof=d.civic?24u:d.shops?25u:d.waterfront?22u:20u;
   assert(hd_building_index(d.height,d.variant,roof));
   if(roof==20u)assert(hd_building_index(d.height,d.variant,21u));
  }
 printf("Baked buildings: %u exact guarded surfaces, %u district tuples\\n",count,tuples);
}
/* Exact replay across wet/dry phases, changed story foreground,
   movement, map changes, and a battle-owned buffer. */
static void verify_ground_replay(void){
 const unsigned ticks[]={0u,1u,17u,18u,19u,35u,36u,180u,UINT32_MAX,0u};
 const int sites[][2]={{20,11},{1,1},{18,13},{26,5},{26,7}};
 unsigned cases=0;
 for(unsigned seed=0;seed<STORY_WORLD_LAYOUTS;seed+=37u){
  Story s;story_new_seeded(&s,0,seed);
  story_tick(&s,2u);story_tick(&s,0u);
  for(unsigned site=0;site<sizeof sites/sizeof sites[0];site++){
   int x=sites[site][0],y=sites[site][1];story_world_place(&x,&y);
   assert(!story_solid(x,y));
   s.x=s.prev_x=(uint8_t)x;s.y=s.prev_y=(uint8_t)y;s.anim=0;
   hd_environment_cache.valid=HD_ENV_EMPTY;
   for(unsigned k=0;k<sizeof ticks/sizeof ticks[0];k++){
    s.facing=(uint8_t)(k&3u);
    s.flags=(uint8_t)((k&1u)?STORY_FULL:0u);
    s.rescue_stage=(uint8_t)((k&1u)?STORY_RESCUE_MISSING:STORY_RESCUE_NONE);
    Story original=s;
    reset_frames();reference_isometric_draw(expected.pixel,&s,ticks[k]);
    hd_isometric_draw(actual.pixel,&s,ticks[k]);
    check_frames("ground replay",x,y,s.facing,0,ticks[k]);
    assert(!memcmp(&original,&s,sizeof s));
    assert(hd_environment_cache.valid==HD_ENV_ISOMETRIC);
    /* First three ticks share the exact terrain phase. After a draw,
       the buffer is still terrain only, never the finished scene. */
    if(k<3u)assert(hd_environment_cache.sky_key==0u||
                  hd_environment_cache.sky_key==UINT32_MAX);
    cases++;
   }
   /* A battle snapshot is not owned by the overhead renderer. */
   memset(hd_environment_cache.pixels,0x5a,HD_BYTES);
   hd_environment_cache.valid=HD_ENV_BATTLE;
   reset_frames();reference_isometric_draw(expected.pixel,&s,19u);
   hd_isometric_draw(actual.pixel,&s,19u);
   check_frames("battle-owned cache",x,y,s.facing,0,19u);
   assert(hd_environment_cache.valid==HD_ENV_BATTLE);
   for(unsigned i=0;i<HD_BYTES/4u;i++)
    assert(hd_environment_cache.pixels[i]==0x5a5a5a5au);
   cases++;
   hd_environment_cache.valid=HD_ENV_EMPTY;
  }
 }
 story_world_set(0);hd_environment_cache.valid=HD_ENV_EMPTY;
 printf("Isometric terrain replay: %u guarded live-state and owner checks\\n",cases);
}
int main(void){
 verify_night_copy();
 verify_ground_replay();
 verify_building_stamps();
 boundary_cases();
 for(unsigned seed=0;seed<STORY_WORLD_LAYOUTS;seed++){
  Story s;
  story_new_seeded(&s,0,seed);
  story_tick(&s,2u);story_tick(&s,0u); /* dismiss opening with B */
  assert(!s.dialogue);
  /* On each reflected layout the rightmost shadow column and the highest
     painted sign row must survive even when neither facade reaches screen. */
  int shop_x=21,shop_y=11;
  story_world_place(&shop_x,&shop_y);
  parcel(shop_x,shop_y,-83,80,999,1);
  parcel(shop_x,shop_y,104,199,999,1);
  walk_frames(&s,20,11,19,11); /* transformed Potheads storefront */
  walk_frames(&s,1,1,1,2);     /* reflected core corners */
  walk_frames(&s,26,5,25,5);   /* north block and taller roofs */
  walk_frames(&s,26,7,25,7);   /* storefront sign enters at the left edge */
  walk_frames(&s,34,8,33,8);   /* enter the height-aware town painter */
  walk_frames(&s,33,8,34,8);   /* landscape during the return gait */
  walk_frames(&s,40,7,39,7);   /* city facades meet the rural mesh */
 }
 printf("%u seeded scenes and %u building fixtures matched all %u pixels; "
        "frame guards and Story preserved\n",scenes,parcels,HD_BYTES);
 return 0;
}
