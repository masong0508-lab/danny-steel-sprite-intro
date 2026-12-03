#include "hd_canvas.h"
#include "hd_battle_location.h"
#include "hd_battle_cache.h"
#include "story_brawl.h"
#include "hd_poly3d.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
unsigned hd_debug_battle_room_builds(void);
unsigned hd_debug_battle_room_hits(void);
int hd_debug_battle_backdrop(uint8_t *,const Story *,unsigned);
void hd_debug_battle_city(uint8_t *,const Story *,const HdBattleLocation *,unsigned);
HdBattleWall hd_debug_city_wall(unsigned x);
unsigned hd_debug_battle_patch_bytes(unsigned pose);
static struct {uint8_t pre[32],p[HD_BYTES],post[32];} frame;
static uint8_t original[HD_BYTES];
static uint8_t views[HD_BATTLE_VIEWS][HD_BYTES];
static void guards(void){
 for(unsigned i=0;i<32u;i++)assert(frame.pre[i]==0xa5&&frame.post[i]==0xa5);
 for(unsigned i=0;i<HD_BYTES;i++)assert(frame.p[i]<64u);
}
static const int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
static const int ax[]={3,17,18},ay[]={7,7,12};
static void place(Story *s,unsigned rival,unsigned dir){
 int x=ax[rival],y=ay[rival];story_world_place(&x,&y);
 s->x=(uint8_t)(x-dx[dir]);s->y=(uint8_t)(y-dy[dir]);
 s->prev_x=s->x;s->prev_y=s->y;s->facing=(dir+2u)&3u;
 s->cult_enemy=(uint8_t)rival;s->battle=BATTLE_DODGE;
 s->dialogue=0;s->cinema=CINE_NONE;s->battle_focus=4;
 story_brawl_reset_round(s);
}
static void kicks(void){
 for(unsigned which=0;which<4u;which++){
  Story s={0};s.battle=BATTLE_DODGE;s.battle_focus=4;s.battle_lane=1;
  s.battle_range=(uint8_t)(which==1u);s.battle_timer=(uint8_t)(which==3u?14u:0u);
  if(which==2u)s.battle_lane=0;
  assert(!story_brawl_step(&s,512u));
  assert(story_brawl_is_kick(&s)&&story_brawl_attack_ticks(&s)==18u);
  for(unsigned i=0;i<8u;i++)assert(!story_brawl_step(&s,0));
  assert(s.battle_damage==(which==0u));
  for(unsigned i=0;i<10u;i++)assert(!story_brawl_step(&s,0));
  assert(!s.battle_punch&&s.battle_damage==(which==0u));
 }
 assert(brawl_kick_reaches(20,162)&&!brawl_punch_reaches(20,162));
}
static void stance(Story *s,unsigned pose){
 /* Intermediate shoulder stops occur halfway through a real sidestep. */
 static const uint8_t lane[]={0,0,1,2,2},clock[]={0,0x14,0,0x14,0};
 s->battle_lane=lane[pose];s->anim=clock[pose];
 assert(hd_battle_camera_side(story_brawl_x(s))==88+8*(int)pose);
}
static unsigned checked_walls,changed_views;
#if !defined(DANNY_STREET_CACHE)
static unsigned largest_patch;
#endif
static void occluders(const uint8_t *scene,int screen_x,int depth){
 memset(frame.p,0xf3,HD_BYTES);
 hd_battle_occlude(frame.p,screen_x,depth);
 for(unsigned x=0;x<HD_W;x++){
  HdBattleWall wall=hd_debug_city_wall(x);
  int near=wall.depth<depth&&(int)x>=screen_x-80&&(int)x<=screen_x+80;
  for(unsigned y=0;y<HD_H;y++){
   unsigned i=y*HD_W+x;
   int covered=near&&y>=wall.top&&y<wall.bottom;
   assert(frame.p[i]==(covered?scene[i]:0xf3));
   if(covered)checked_walls++;
  }
 }
}
static void camera_views(Story *s,const HdBattleLocation *anchor,unsigned seed){
 static const unsigned route[]={2,0,4,1,3,4,2,1,0,3,2};
 unsigned b=hd_debug_battle_room_builds();
#if !defined(DANNY_STREET_CACHE)
 unsigned h=hd_debug_battle_room_hits();
#endif
 hd_battle_environment_release();
 unsigned light=seed*17u+79u;
 for(unsigned i=0;i<sizeof route/sizeof route[0];i++){
  unsigned pose=route[i];
  stance(s,pose);
  /* All five views keep one lighting phase while the live weather advances. */
  assert(hd_debug_battle_backdrop(frame.p,s,light+i));
  if(i<HD_BATTLE_VIEWS){
   HdBattleLocation at=*anchor;
   int side=88+8*(int)pose-HD_BATTLE_SIDE;
   at.x+=at.rx*side;at.y+=at.ry*side;
   assert(at.x/256==s->x&&at.y/256==s->y);
   hd_debug_battle_city(views[pose],s,&at,light);
   assert(!memcmp(frame.p,views[pose],HD_BYTES));
   if(pose!=HD_BATTLE_CENTER){
#if !defined(DANNY_STREET_CACHE)
    unsigned bytes=hd_debug_battle_patch_bytes(pose);
    assert(bytes>0&&bytes<=HD_BATTLE_PATCH_WORDS*4u);
    if(bytes>largest_patch)largest_patch=bytes;
#endif
    if(memcmp(views[pose],views[HD_BATTLE_CENTER],HD_BYTES))changed_views++;
   }
   /* Compare the compact replay to every native raw city column. Check
      roofs, pavement, narrow ray edges, foreground and background depths. */
   if(seed%63u==0){
    occluders(views[pose],120,368);
    occluders(views[pose],55,232);
    occluders(views[pose],190,267);
   }
  }else assert(!memcmp(frame.p,views[pose],HD_BYTES));
 }
#if defined(DANNY_STREET_CACHE)
 assert(hd_debug_battle_room_builds()==b);
#else
 assert(hd_debug_battle_room_builds()==b+HD_BATTLE_VIEWS);
 assert(hd_debug_battle_room_hits()==h+6u);
#endif
}
static void street_corner(void){
 /* A tight Old Quarter sidewalk, with the boundary wall on Danny's
    shoulder. Current campaign rival parcels have a wider clear apron. */
 story_world_set(0);
 Story s={0};s.x=1;s.y=1;s.facing=2;s.cult_enemy=0;s.battle=BATTLE_DODGE;
 story_brawl_reset_round(&s);
 HdBattleLocation at=hd_battle_origin(&s,s.facing,0),unused;
 assert(!story_solid(s.x,s.y)&&!hd_battle_location(&s,&unused));
 hd_battle_environment_release();
 assert(hd_debug_battle_backdrop(frame.p,&s,100u));
 hd_debug_battle_city(original,&s,&at,100u);
 assert(!memcmp(original,frame.p,HD_BYTES));
 /* Exercise both sides of the actual ray threshold, including equality. */
 int depth=(int)hd_debug_city_wall(120).depth;
 assert(depth>0&&depth<368);
 occluders(original,120,depth);
 occluders(original,120,depth+1);
 occluders(original,235,368);
 occluders(original,-10,232);
 /* The town floor cache and wall keys have been leased by the duel.
    Switching back to either scene must yield the same clean image. */
 hd_battle_environment_release();
 hd_first_person_draw(views[0],&s,100u);
 assert(hd_battle_environment(frame.p,&s,100u));
 hd_first_person_draw(frame.p,&s,100u);
 assert(!memcmp(views[0],frame.p,HD_BYTES));
}
int main(void){
 unsigned places=0;
 for(unsigned seed=0;seed<STORY_WORLD_LAYOUTS;seed++){
  story_world_set(seed);
  for(unsigned rival=0;rival<3u;rival++){
   unsigned found=0;
   for(unsigned dir=0;dir<4u;dir++){
    Story s={0};place(&s,rival,dir);if(story_solid(s.x,s.y))continue;
    s.art_steps=(uint8_t)(seed%5u);s.song_steps=(uint8_t)((seed/3u)%5u);
    s.project_style=(uint8_t)((seed&4u?STORY_STYLE_ART_WARM:0)|(seed&8u?STORY_STYLE_SONG_SOFT:0));
    s.rescue_stage=seed&16u?STORY_RESCUE_MISSING:STORY_RESCUE_NONE;
    s.flags=seed&32u?STORY_ALL:0;
    HdBattleLocation at;assert(hd_battle_location(&s,&at));
    assert(at.facing==dir&&at.rival=="PVQ"[rival]);
    assert(at.x/256==s.x&&at.y/256==s.y);
    assert(story_tile(s.x+at.fx,s.y+at.fy)==at.rival);
    Hd3Camera c=hd3_street_camera();Hd3 v=hd3_view(c,(Hd3){0,0,275});
    Hd3Screen q;assert(v.x==-104&&v.z==368&&hd3_project_view(c,v,&q));
    assert(q.x==120-104*160/368&&q.y==75+13500/368);
    camera_views(&s,&at,seed);
    found++;places++;
   }
   assert(found>0);
  }
 }
 street_corner();
 assert(checked_walls&&changed_views==places*(HD_BATTLE_VIEWS-1u));
 kicks();
 unsigned rebuilt=0,replayed=0;
 for(unsigned seed=0;seed<STORY_WORLD_LAYOUTS;seed+=63u){
  story_world_set(seed);
  for(unsigned rival=0;rival<3u;rival++){
   Story s={0};unsigned dir=0;
   do{assert(dir<4u);place(&s,rival,dir++);}while(story_solid(s.x,s.y));
   hd_battle_environment_release();
   unsigned b=hd_debug_battle_room_builds(),h=hd_debug_battle_room_hits();
   memset(&frame,0xa5,sizeof frame);
   assert(hd_battle_environment(frame.p,&s,100u));guards();
   memcpy(original,frame.p,HD_BYTES);
   for(unsigned t=0;t<60u;t++){
    memset(frame.p,0xa5,HD_BYTES);
    assert(hd_battle_environment(frame.p,&s,100u));
    assert(!memcmp(original,frame.p,HD_BYTES));guards();
   }
   unsigned cold=hd_debug_battle_room_builds()-b;
#if defined(DANNY_STREET_CACHE)
   assert(cold==0u);
#else
   assert(cold==1u);
#endif
   assert(hd_debug_battle_room_hits()==h+60u);
   rebuilt+=cold;replayed+=60u;
   for(unsigned phase=0;phase<30u;phase++){
    s.battle_timer=(uint8_t)phase;
    s.battle_punch=(uint8_t)(STORY_BRAWL_KICK_FLAG|((phase%18u)+1u));
    Story before=s;hd_battle_draw(frame.p,&s,phase);guards();
    assert(!memcmp(&s,&before,sizeof s));
   }
   hd_battle_environment_release();
   memset(frame.p,0xa5,HD_BYTES);hd_first_person_draw(frame.p,&s,100u);guards();
  }
 }
 printf("Street battle: %u real seeded adjacent cameras; %u builds and %u exact room replays; kick contact/misses and guarded poses passed\n",places,rebuilt,replayed);
 printf("Parallax: %u exact city poses, %u changed off-centre views, %u foreground pixels depth-checked\n",
        places*HD_BATTLE_VIEWS,changed_views,checked_walls);
#if !defined(DANNY_STREET_CACHE)
 printf("Fallback: largest reversible patch %u bytes\n",largest_patch);
#endif
 return 0;
}
