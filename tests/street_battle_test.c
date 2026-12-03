#include "hd_canvas.h"
#include "hd_battle_location.h"
#include "story_brawl.h"
#include "hd_poly3d.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
unsigned hd_debug_battle_room_builds(void);
unsigned hd_debug_battle_room_hits(void);
static struct {uint8_t pre[32],p[HD_BYTES],post[32];} frame;
static uint8_t original[HD_BYTES];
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
int main(void){
 unsigned places=0;
 for(unsigned seed=0;seed<STORY_WORLD_LAYOUTS;seed++){
  story_world_set(seed);
  for(unsigned rival=0;rival<3u;rival++){
   unsigned found=0;
   for(unsigned dir=0;dir<4u;dir++){
    Story s={0};place(&s,rival,dir);if(story_solid(s.x,s.y))continue;
    HdBattleLocation at;assert(hd_battle_location(&s,&at));
    assert(at.facing==dir&&at.rival=="PVQ"[rival]);
    assert(at.x/256==s.x&&at.y/256==s.y);
    assert(story_tile(s.x+at.fx,s.y+at.fy)==at.rival);
    Hd3Camera c=hd3_street_camera();Hd3 v=hd3_view(c,(Hd3){0,0,275});
    Hd3Screen q;assert(v.x==-104&&v.z==368&&hd3_project_view(c,v,&q));
    assert(q.x==120-104*160/368&&q.y==75+13500/368);
    found++;places++;
   }
   assert(found>0);
  }
 }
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
   assert(hd_debug_battle_room_builds()==b+1u&&hd_debug_battle_room_hits()==h+60u);
   rebuilt++;replayed+=60u;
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
 return 0;
}
