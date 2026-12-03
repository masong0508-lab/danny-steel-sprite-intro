#include "hd_canvas.h"
#include "story_brawl.h"
#include "hd_poly3d.h"
#include "hd_fighter_motion.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct {uint8_t pre[32],p[HD_BYTES],post[32];} shot;
static void render(const Story *s,unsigned t){
 Story before=*s;
 memset(&shot,0xa5,sizeof shot);
 hd_arena_draw(shot.p,s,t);
 for(unsigned i=0;i<32u;i++)assert(shot.pre[i]==0xa5&&shot.post[i]==0xa5);
 for(unsigned i=0;i<HD_BYTES;i++)assert(shot.p[i]>=32u&&shot.p[i]<64u);
 assert(!memcmp(&before,s,sizeof before));
}
static void projection(void){
 Hd3Camera c={0};Hd3Screen near,far;
 assert(hd3_project(c,(Hd3){32,0,128},&near));
 assert(hd3_project(c,(Hd3){32,0,256},&far));
 assert(near.x>far.x&&near.y>far.y);
 assert(!hd3_project(c,(Hd3){0,0,HD3_NEAR-1},&near));
 assert(!hd3_project(c,(Hd3){0,0,HD3_FAR+1},&near));
 for(int z=HD3_NEAR;z<=HD3_FAR;z++)
  assert(hd3_scale[z-HD3_NEAR]==HD3_FOCAL*4096/z);
 /* Independent scalar check of the town/arena shared floor math. */
 for(int y=80;y<140;y++){
  int d=13500/(y-75);if(d>2304)d=2304;
  assert(hd_ground_depth(y,75,13500,2304)==d);
  int unit=d*768/480;
  for(int sign=-1;sign<=1;sign+=2)for(int x=0;x<240;x++){
   int expected=sign*(((x-120)*unit)>>8)+64;
   assert((hd_ground_sample_q(64,sign,x,unit)>>8)==expected);
  }
 }
 /* Exercise primitives with clipped edges and rejected near-plane face. */
 memset(&shot,0xa5,sizeof shot);memset(shot.p,HD_ROAD,HD_BYTES);
 hd3_quad(shot.p,c,(Hd3){-400,0,100},(Hd3){400,0,100},(Hd3){400,80,100},(Hd3){-400,80,100},HD_GOLD);
 hd3_solid(shot.p,c,(Hd3){-110,0,100},(Hd3){-100,100,130},16,12,20,10,HD_RED,HD_RED_SHADE,HD_BRICK_LIT);
 for(unsigned i=0;i<32u;i++)assert(shot.pre[i]==0xa5&&shot.post[i]==0xa5);
}
static void hit_case(unsigned range,unsigned lane,unsigned timer,unsigned want,unsigned impact,unsigned rival){
 Story s;story_new(&s,0);
 s.dialogue=0;s.cinema=CINE_NONE;s.battle=BATTLE_DODGE;
 s.battle_focus=4;s.battle_choice=0;s.battle_lane=(uint8_t)lane;
 s.battle_range=(uint8_t)range;s.battle_timer=(uint8_t)timer;
 s.cult_enemy=(uint8_t)rival;
 s.battle_damage=s.battle_punch=s.battle_parry=s.battle_parry_cd=s.battle_guard=0;
 s.old_keys=0;
 story_tick(&s,2u);
 assert(s.battle_punch==STORY_BRAWL_PUNCH_TICKS);
 for(unsigned i=0;i<STORY_BRAWL_PUNCH_TICKS-STORY_BRAWL_CONTACT_TICK;i++)story_tick(&s,0u);
 assert(s.battle_damage==want);
 assert(brawl_impact_kind(s.battle_impact)==impact);
 for(unsigned i=0;i<3u;i++)story_tick(&s,0u);
 assert(s.battle_damage==want);
}
int main(void){
 /* Static body proportions feed a tilted neck prism. Check every build:
    a wrapped height previously put the tallest two heads below the floor. */
 for(unsigned i=0;i<sizeof fighter_builds/sizeof fighter_builds[0];i++){
  const FighterBuild *b=&fighter_builds[i];
  assert(b->hip>=30&&b->hip<=65&&b->chest>=b->hip+30&&b->chest<=b->hip+60);
  assert(b->head>=b->chest+24&&b->head<=b->chest+48&&b->head-23>=b->chest);
 }
 projection();
 /* A sidestep must traverse the intermediate positions, then settle. */
 { Story m={0};m.battle=BATTLE_DODGE;m.battle_focus=4;m.battle_lane=1;
   story_tick(&m,16u);assert(m.battle_lane==2&&story_brawl_x(&m)==0);
   for(int i=1;i<=8;i++){story_tick(&m,0);assert(story_brawl_x(&m)==44-44*(8-i)/8);render(&m,(unsigned)i);}
   assert(story_brawl_x(&m)==44);
 }
 /* A last-frame sidestep/retreat does not teleport the hit box. */
 {
  Story m={0};m.battle=BATTLE_DODGE;m.battle_focus=4;m.battle_lane=0;
  m.battle_timer=STORY_BATTLE_BEAT-1u;story_tick(&m,16u);
  assert(m.battle_lane==1&&story_brawl_x(&m)==-44&&m.battle_focus==3);
  assert(brawl_impact_kind(m.battle_impact)==BRAWL_HURT);
  for(unsigned i=0;i<8u;i++){render(&m,i);story_tick(&m,0u);}
  assert(!m.battle_impact&&story_brawl_x(&m)==0);
  m=(Story){0};m.battle=BATTLE_DODGE;m.battle_focus=4;m.battle_lane=0;
  m.battle_timer=STORY_BATTLE_BEAT-1u;story_tick(&m,128u);
  assert(m.battle_range==1&&story_brawl_z(&m)==174&&m.battle_focus==3);
  for(unsigned i=1;i<=6u;i++){
   story_tick(&m,0u);assert(story_brawl_z(&m)==139+35*(6-(int)i)/6);
   render(&m,i);
  }
  /* Coming into the struck area late cannot damage a distant pose. */
  m=(Story){0};m.battle=BATTLE_DODGE;m.battle_focus=4;m.battle_lane=1;
  m.battle_timer=STORY_BATTLE_BEAT-1u;story_tick(&m,32u);
  assert(m.battle_lane==0&&story_brawl_x(&m)==0&&m.battle_focus==4);
  /* Holding D-pad travels across both sidesteps without repeated taps. */
  m=(Story){0};m.battle=BATTLE_DODGE;m.battle_focus=4;m.battle_lane=0;
  for(unsigned i=0;i<=16u;i++)story_tick(&m,16u);
  assert(m.battle_lane==2&&story_brawl_x(&m)==44);
 }
 hit_case(0,1,0,1,BRAWL_HIT,0); /* centered and in reach */
 hit_case(1,1,0,0,0,0); /* out of reach */
 hit_case(0,0,0,0,0,0); /* sidestepped */
 hit_case(0,1,8,0,BRAWL_DEFLECT,0); /* jab into the high street guard */
 hit_case(0,1,15,1,BRAWL_HIT,0); /* jab over the low guard, formerly closed */
 hit_case(0,1,15,0,0,STORY_SPAR_PARTNER); /* closed sporting window */
 Story s;story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;
 s.battle=BATTLE_DODGE;s.battle_focus=4;s.battle_lane=1;s.battle_range=1;
 s.battle_timer=s.battle_damage=s.battle_punch=s.battle_parry=0;s.old_keys=0;
 for(unsigned i=0;i<480u;i++)story_tick(&s,0u);
 assert(s.battle==BATTLE_DODGE&&!s.battle_progress&&!s.battle_damage&&s.battle_focus==4u);
 /* Controller exit from an active bout, not just the tactics menu. */
 story_tick(&s,8u);assert(!s.battle&&!s.dialogue);
 unsigned cases=0;
 for(unsigned rival=0;rival<3;rival++)for(unsigned lane=0;lane<3;lane++)
  for(unsigned range=0;range<2;range++)for(unsigned t=0;t<120;t+=3)
   for(unsigned pose=0;pose<3;pose++){
    Story v={0};v.battle=BATTLE_DODGE;v.cult_enemy=(uint8_t)rival;
    v.battle_focus=4;v.battle_lane=(uint8_t)lane;v.battle_range=(uint8_t)range;
    v.battle_timer=(uint8_t)t;v.battle_parry=pose==2u?5u:0u;
    v.battle_punch=pose==1u?8u:0u;render(&v,t);cases++;
   }
 assert(cases==2160u);
 printf("Projected brawler: %u native guarded frames, perspective, real contact, range, misses, passive-survival rejection and active exit\n",cases);
 return 0;
}
