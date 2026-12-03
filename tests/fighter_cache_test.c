/* The stock draw entry is linked with an observing wrapper, then exercised
   twice on the same varied background, first live and then with the ROM bank. */
#include "hd_fighter_cache.h"
#include "story_brawl.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned enabled,hits[2],misses[2],frames,opponent_guards[3],opponent_reactions[10];
int observed_fighter_cached(uint8_t *p,Hd3Camera c,int x,int z,unsigned kind,int rear,
 unsigned strike,int side,int target_x,unsigned tick,int guard,int recoil,int gx,int gz,
 unsigned windup,unsigned kick){
 if(!enabled)return 0;
 int hit=hd_fighter_cached(p,c,x,z,kind,rear,strike,side,target_x,tick,guard,recoil,gx,gz,windup,kick);
 if(hit){
  hits[!!rear]++;
  if(!rear){
   assert((unsigned)guard<3u&&(unsigned)recoil<10u);
   opponent_guards[guard]++;opponent_reactions[recoil]++;
  }
 }else misses[!!rear]++;
 return hit;
}
typedef struct {uint32_t first;uint8_t page[HD_BYTES];uint32_t last;} Page;
static Page reference,actual;
static void compare(const Story *s,unsigned tick,int street){
 reference.first=0x0155aafeu;reference.last=0x6a041223u;
 for(unsigned i=0;i<HD_BYTES;i++)reference.page[i]=(uint8_t)((i*11u+i/HD_W+tick*3u)&63u);
 memcpy(&actual,&reference,sizeof actual);
 enabled=0;hd_arena_fighters_draw(reference.page,s,tick,street);
 enabled=1;hd_arena_fighters_draw(actual.page,s,tick,street);
 assert(!memcmp(&actual,&reference,sizeof actual));
 assert(actual.first==0x0155aafeu&&actual.last==0x6a041223u);
 frames++;
}
int main(void){
 /* Neutral motion includes simultaneous lateral and depth interpolation in
    both directions and on all five shoulder positions, for every native rival. */
 for(unsigned rival=0;rival<3;rival++){
  Story s={0};s.battle=BATTLE_DODGE;s.cult_enemy=(uint8_t)rival;s.battle_focus=4;
  for(unsigned lane=0;lane<3;lane++)for(unsigned from=0;from<3;from++){
   if(from+1u<lane||lane+1u<from)continue;
   for(unsigned lat=0;lat<=(from==lane?0u:BRAWL_SIDE_TICKS);lat++)
    for(unsigned range=0;range<2;range++)for(unsigned dep=0;dep<=BRAWL_DEPTH_TICKS;dep++){
     s.battle_lane=(uint8_t)lane;s.anim=(uint8_t)((from<<4)|lat);s.battle_range=(uint8_t)range;
     s.battle_depth_ticks=(uint8_t)dep;s.battle_timer=(uint8_t)(frames%90u);
     s.battle_parry=(uint8_t)(frames&1u);compare(&s,frames,1);
    }
  }
  /* Hits, counters and full jabs/kicks at the six fighting stances. */
  for(unsigned lane=0;lane<3;lane++)for(unsigned range=0;range<2;range++)
   for(unsigned action=0;action<6;action++)for(unsigned n=0;n<=18;n++){
    s.battle_lane=(uint8_t)lane;s.battle_range=(uint8_t)range;s.anim=s.battle_depth_ticks=0;
    s.battle_damage=(uint8_t)(frames&1u);s.battle_timer=(uint8_t)(frames%90u);
    s.battle_parry=0;s.battle_impact=0;s.battle_punch=0;
    if(action==0)s.battle_punch=(uint8_t)(n%13u);
    if(action==1)s.battle_punch=(uint8_t)(STORY_BRAWL_KICK_FLAG|n);
    if(action==2){s.battle_impact=(uint8_t)((BRAWL_COUNTER<<4)|(n%9u));s.battle_parry=1;}
    if(action==3){s.battle_impact=(uint8_t)((BRAWL_HURT<<4)|(n%9u));s.battle_punch=STORY_BRAWL_KICK_FLAG|7u;}
    if(action==4)s.battle_impact=(uint8_t)((BRAWL_DEFLECT<<4)|(n%9u));
    if(action==5)s.battle_impact=(uint8_t)((BRAWL_LINK_HIT<<4)|(n%9u));
    compare(&s,frames,1);
   }
 }
 assert(hits[0]==frames&&hits[1]==frames&&!misses[0]&&!misses[1]);
 assert(opponent_guards[0]&&opponent_guards[1]&&opponent_guards[2]);
 for(unsigned recoil=2;recoil<=8u;recoil+=2u)assert(opponent_reactions[recoil]);
 assert(opponent_reactions[9]);
 unsigned common=frames;
 /* A mixed-axis moving kick retains an independent native player fallback.
    The opponent still replays. The alternate ring retains live geometry. */
 Story other={0};other.battle=BATTLE_DODGE;other.battle_lane=1;other.anim=3;
 other.battle_depth_ticks=3;other.battle_punch=STORY_BRAWL_KICK_FLAG|7;other.battle_focus=4;
 compare(&other,17,1);assert(hits[0]==common+1u&&hits[1]==common&&misses[1]==1);
 compare(&other,31,0);assert(misses[0]==1&&misses[1]==2);
 /* All nineteen native ring cameras, both depths, both hands, every jab
    and kick phase. The friendly coach strikes as the camera travels. */
 unsigned coach_hits=hits[0],danny_hits=hits[1],ring_start=frames;
 Story spar={0};spar.battle=BATTLE_DODGE;spar.cult_enemy=STORY_SPAR_PARTNER;spar.battle_focus=4;
 for(unsigned lane=0;lane<3;lane++)for(unsigned from=0;from<3;from++){
  if(from+1u<lane||lane+1u<from)continue;
  for(unsigned lat=0;lat<=(lane==from?0u:BRAWL_SIDE_TICKS);lat++)
   for(unsigned range=0;range<2;range++)for(unsigned n=0;n<=18u;n++){
    spar.battle_lane=(uint8_t)lane;spar.anim=(uint8_t)((from<<4)|lat);spar.battle_range=(uint8_t)range;
    spar.battle_timer=(uint8_t)(frames%90u);spar.battle_damage=(uint8_t)(frames&1u);
    spar.battle_punch=(uint8_t)(n%13u);compare(&spar,frames,0);
    spar.battle_punch=(uint8_t)(STORY_BRAWL_KICK_FLAG|(frames&1u?STORY_BRAWL_LEFT_LEG_FLAG:0u)|n);
    compare(&spar,frames,0);
   }
 }
 /* Diagonal ring movement and close reactions retain the exact oblique camera. */
 for(unsigned lane=0;lane<3;lane++)for(unsigned from=0;from<3;from++){
  if(from+1u<lane||lane+1u<from)continue;
  for(unsigned lat=0;lat<=(lane==from?0u:BRAWL_SIDE_TICKS);lat++)
   for(unsigned range=0;range<2;range++)for(unsigned dep=0;dep<=BRAWL_DEPTH_TICKS;dep++){
    spar.battle_lane=(uint8_t)lane;spar.anim=(uint8_t)((from<<4)|lat);
    spar.battle_range=(uint8_t)range;spar.battle_depth_ticks=(uint8_t)dep;spar.battle_punch=0;
    spar.battle_parry=(uint8_t)(frames&1u);spar.battle_timer=(uint8_t)(12u+frames%11u);
    spar.battle_impact=(uint8_t)((BRAWL_HIT<<4)|(frames%9u));
    compare(&spar,frames,0);
   }
 }
 unsigned ring_frames=frames-ring_start;
 assert(hits[0]-coach_hits==ring_frames&&hits[1]-danny_hits==ring_frames);
 printf("%u complete paired fighter/HUD compositions matched; both cache hits in %u street and %u moving ring scenarios\n",
  frames,common,ring_frames);
 return 0;
}
