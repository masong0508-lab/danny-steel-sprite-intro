#include "story.h"
#include "story_brawl.h"
#include "hd_canvas.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void press(Story *s,unsigned key){story_tick(s,0);story_tick(s,(uint16_t)key);story_tick(s,0);}
static struct {uint8_t before[24],p[HD_BYTES],after[24];} frame;
static uint32_t render(Story *s,unsigned ticks){
 memset(&frame,0xA1,sizeof frame);
 if(s->cult_enemy==STORY_SPAR_PARTNER)hd_arena_draw(frame.p,s,ticks);
 else{
  memset(frame.p,HD_ROAD,sizeof frame.p);
  hd_arena_fighters_draw(frame.p,s,ticks,1);
 }
 uint32_t hash=2166136261u;
 for(unsigned i=0;i<HD_BYTES;i++){
  assert(frame.p[i]>=32u&&frame.p[i]<64u);
  hash=(hash^frame.p[i])*16777619u;
 }
 for(int i=0;i<24;i++)assert(frame.before[i]==0xA1&&frame.after[i]==0xA1);
 return hash;
}
/* FACTS and CARE now offer different, fully VBlank-timed tactics.
   These checks use normal story_tick input, not a fake combat clock. */
static void verify_tactics(void){
 assert(STORY_FACTS_PARRY_TICKS==15u);
 assert(STORY_CARE_PARRY_TICKS==12u);
 assert(STORY_FACTS_PARRY_COOLDOWN==24u);
 assert(STORY_CARE_PARRY_COOLDOWN==30u);
 for(unsigned mode=0;mode<2u;mode++){
  Story s;story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;
  s.battle=BATTLE_DODGE;s.battle_choice=(uint8_t)mode;
  s.battle_focus=4;s.battle_lane=1;s.battle_timer=0;
  s.battle_parry=s.battle_parry_cd=0;s.battle_guard=(uint8_t)(mode==1u);
  s.old_keys=0;
  unsigned window=mode?STORY_CARE_PARRY_TICKS:STORY_FACTS_PARRY_TICKS;
  unsigned cooldown=mode?STORY_CARE_PARRY_COOLDOWN:STORY_FACTS_PARRY_COOLDOWN;
  story_tick(&s,1u); /* true one-frame A button press */
  assert(s.battle_parry==window && s.battle_parry_cd==cooldown);
  uint32_t active=render(&s,72u);
  for(unsigned n=0;n<window;n++)story_tick(&s,0u);
  assert(s.battle_parry==0u);
  assert(s.battle_parry_cd==cooldown-window);
  uint32_t waiting=render(&s,72u);
  assert(waiting!=active);
  for(unsigned n=window;n<cooldown;n++)story_tick(&s,0u);
  assert(!s.battle_parry_cd);
  s.battle_timer=0;s.old_keys=0;
  uint32_t ready=render(&s,72u);
  assert(ready!=waiting);
  story_tick(&s,1u);
  assert(s.battle_parry==window && s.battle_parry_cd==cooldown);
 }
 /* FACTS counters restore one focus, but never exceed the normal cap.
    CARE shield remains independent and is spent on the first missed hit. */
 Story s;story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;
 s.battle=BATTLE_DODGE;s.battle_choice=0;s.battle_focus=3;
 s.battle_timer=STORY_BATTLE_BEAT-1u;
 s.battle_lane=(uint8_t)story_attack_lane(&s,0);s.battle_parry=2u;
 story_tick(&s,0u);assert(s.battle_focus==4u);
 s.battle_choice=1u;s.battle_guard=1u;s.battle_focus=3u;
 s.battle_parry=0u;s.battle_impact=0;s.battle_timer=STORY_BATTLE_BEAT-1u;
 s.battle_lane=(uint8_t)story_attack_lane(&s,0);
 story_tick(&s,0u);
 assert(!s.battle_guard&&s.battle_focus==3u);
 assert(sizeof(Story)<64u);
}
static void final_followthrough(void){
 for(unsigned skip=0;skip<2u;skip++){
  Story s={.battle=BATTLE_DODGE,.battle_progress=1,.battle_focus=4,.battle_lane=1,
           .battle_damage=STORY_BRAWL_HP-1u,.battle_punch=STORY_BRAWL_CONTACT_TICK+1u};
  story_tick(&s,0);
  assert(s.battle==BATTLE_STREET_FINISH&&s.cult_pre_wins==1u&&s.dirty);
  assert(s.battle_progress==2u&&s.battle_damage==STORY_BRAWL_HP);
  s.dirty=0; /* simulates the immediate cartridge save on contact */
  for(unsigned ticks=1;ticks<=BRAWL_IMPACT_TICKS&&s.battle;ticks++){
   story_tick(&s,skip?8u:0u);
   assert(s.cult_pre_wins==1u&&s.battle_focus==4u&&!s.dirty&&!s.dialogue);
   assert((s.battle==BATTLE_STREET_FINISH)==(!skip&&ticks<BRAWL_IMPACT_TICKS));
  }
  assert(!s.battle&&!s.paused&&s.battle_progress==2u);
 }
}
static Story street_strike(unsigned phase,unsigned key,int flank){
 unsigned travel=key==2u?4u:8u;
 Story s={.battle=BATTLE_DODGE,.battle_focus=4,.battle_lane=1,
          .battle_timer=(uint8_t)(phase-travel)};
 story_tick(&s,(uint16_t)key);
 for(unsigned tick=0;tick<travel;tick++)
  story_tick(&s,(uint16_t)(flank&&tick==travel-4u?16u:0u));
 return s;
}
static void street_guards(void){
 Story high_jab=street_strike(12u,2u,0),high_kick=street_strike(12u,512u,0);
 Story low_jab=street_strike(20u,2u,0),low_kick=street_strike(20u,512u,0);
 Story flank=street_strike(12u,2u,1),windup=street_strike(26u,2u,0);
 assert(!high_jab.battle_damage&&high_kick.battle_damage==1);
 assert(low_jab.battle_damage==1&&!low_kick.battle_damage);
 assert(brawl_impact_kind(high_jab.battle_impact)==BRAWL_DEFLECT);
 assert(brawl_impact_kind(low_kick.battle_impact)==BRAWL_DEFLECT);
 assert(story_brawl_x(&flank)>=12&&flank.battle_damage==1);
 assert(windup.battle_damage==1);
}
static void strike_after_recoil(void){
 /* Badge's first strike is straight ahead. Test every possible remaining
    reaction tick and an actual last-frame jab at the same point of contact. */
 for(unsigned age=0;age<=BRAWL_IMPACT_TICKS;age++){
  Story s={.battle=BATTLE_DODGE,.cult_enemy=1,.battle_focus=4,.battle_lane=1,
           .battle_timer=STORY_BATTLE_BEAT-1};
  s.battle_punch=age?0u:STORY_BRAWL_CONTACT_TICK+1u;
  if(age)s.battle_impact=(uint8_t)(brawl_impact(BRAWL_HIT)-(age-1u));
  story_tick(&s,0);
  assert(s.battle_focus==(age<BRAWL_IMPACT_TICKS?4u:3u));
  if(!age)assert(s.battle_damage==1u);
 }
}
static void buffer_window(void){
 for(unsigned remaining=2;remaining<=5u;remaining++){
  Story s={.battle=BATTLE_DODGE,.battle_focus=4,.battle_lane=0};
  story_tick(&s,2u);
  while(story_brawl_attack_ticks(&s)>remaining)story_tick(&s,0);
  story_tick(&s,512u); /* out of range, so no jab hit can trigger a link */
  for(unsigned i=1;i<remaining;i++)story_tick(&s,512u);
  if(remaining>4u)assert(!s.battle_punch);
  else assert(story_brawl_is_kick(&s)&&story_brawl_attack_ticks(&s)==18u);
  for(unsigned i=0;i<24u;i++)story_tick(&s,512u);
  assert(!s.battle_punch); /* continuing to hold never queues another kick */
 }
}
static void successive_street_attacks(void){
 for(unsigned kick=0;kick<2; ++kick){
  unsigned key=kick?512u:2u;
  unsigned length=kick?STORY_BRAWL_KICK_TICKS:STORY_BRAWL_PUNCH_TICKS;
  unsigned travel=kick?8u:4u;
  Story s={.battle=BATTLE_DODGE,.battle_focus=4,.battle_lane=1,.battle_timer=kick?0:2};
  story_tick(&s,(uint16_t)key);
  for(unsigned i=1;i<length;i++)story_tick(&s,0);
  assert(s.battle_damage==1u);
  story_tick(&s,(uint16_t)key);
  for(unsigned i=0;i<travel;i++)story_tick(&s,0);
  assert(s.battle_damage==2u&&brawl_impact_kind(s.battle_impact)==BRAWL_HIT);
 }
}
static void guard_pushback(void){
 for(unsigned rival=0;rival<CULT_ENCOUNTERS;rival++)for(unsigned kick=0;kick<2; ++kick){
  Story s={.battle=BATTLE_DODGE,.battle_focus=4,.battle_lane=1,.cult_enemy=(uint8_t)rival};
  for(unsigned tick=0;tick<360u;tick++)story_tick(&s,(uint16_t)((tick&1u)?0u:kick?512u:2u));
  assert(s.battle==BATTLE_DODGE && story_brawl_z(&s)==BRAWL_FAR);
  unsigned damage=s.battle_damage,progress=s.battle_progress;
  for(unsigned tick=0;tick<60u;tick++)story_tick(&s,(uint16_t)((tick&1u)?0u:2u));
  assert(s.battle_damage==damage && s.battle_progress==progress);
  for(unsigned tick=0;tick<=BRAWL_DEPTH_TICKS;tick++)story_tick(&s,64u);
  assert(story_brawl_z(&s)==BRAWL_CLOSE);
 }
}
/* The second type of linked attack follows an actual A counter, never
   an attempted parry. Test every street rival and both tactics. */
static Story counter_ready(unsigned rival,unsigned mode){
 unsigned beat=rival==0u?2u:rival==1u?0u:1u;
 if(rival==STORY_SPAR_PARTNER)beat=0u;
 Story s={.battle=BATTLE_DODGE,.cult_enemy=(uint8_t)rival,
          .battle_choice=(uint8_t)mode,.battle_focus=3,.battle_lane=1,
          .battle_timer=0};
 /* Five ticks before that rival's own strike lands, whatever its rhythm. */
 s.battle_timer=(uint8_t)(story_brawl_strike_end(&s,beat)-5u);
 assert(story_brawl_target(&s)==1u&&story_brawl_phase(&s)>=22u);
 story_tick(&s,1u);
 assert(!story_brawl_can_riposte(&s)&&!s.battle_damage);
 for(unsigned i=0;i<4u;i++)story_tick(&s,0);
 assert(s.battle_damage==1u&&brawl_impact_kind(s.battle_impact)==BRAWL_COUNTER);
 assert(s.battle_focus==(mode?3u:4u));
 return s;
}
static void counter_followups(void){
 for(unsigned rival=0;rival<CULT_ENCOUNTERS;rival++)
  for(unsigned mode=0;mode<2u;mode++){
   Story s=counter_ready(rival,mode);
   assert(story_brawl_can_riposte(&s));
   unsigned cd=s.battle_parry_cd,focus=s.battle_focus;
   render(&s,31u);
   story_tick(&s,512u);
   assert(story_brawl_is_kick(&s)&&(s.battle_punch&STORY_BRAWL_LINK_FLAG));
   assert(!s.battle_parry&&s.battle_parry_cd==cd-1u&&!story_brawl_can_riposte(&s));
   for(unsigned i=0;i<8u;i++)story_tick(&s,0);
   assert(s.battle_damage==2u&&s.battle_focus==focus);
   assert(brawl_impact_kind(s.battle_impact)==BRAWL_LINK_HIT);
   render(&s,39u);
   /* Physical spacing still decides contact; retreating kick misses. */
   s=counter_ready(rival,mode);
   story_tick(&s,512u|128u);
   for(unsigned i=0;i<8u;i++)story_tick(&s,128u);
   assert(s.battle_damage==1u&&story_brawl_z(&s)==BRAWL_FAR);
   /* The opportunity expires; a later L starts only an ordinary kick. */
   s=counter_ready(rival,mode);
   for(unsigned i=0;i<BRAWL_IMPACT_TICKS;i++)story_tick(&s,0);
   assert(!story_brawl_can_riposte(&s));
   /* FACTS may still be in the original parry pose after the
      impact expires. Wait for normal attack eligibility. */
   while(s.battle_parry)story_tick(&s,0);
   story_tick(&s,512u);
   assert(story_brawl_is_kick(&s)&&!(s.battle_punch&STORY_BRAWL_LINK_FLAG));
  }
 Story s=counter_ready(STORY_SPAR_PARTNER,0);
 assert(!story_brawl_can_riposte(&s));
 story_tick(&s,512u);
 assert(!(s.battle_punch&STORY_BRAWL_LINK_FLAG));
 s=(Story){.battle=BATTLE_DODGE,.battle_focus=4,.battle_lane=1,.battle_timer=25};
 story_tick(&s,1u);for(unsigned i=0;i<4u;i++)story_tick(&s,0);
 assert(!s.battle_damage&&!story_brawl_can_riposte(&s)); /* wrong lane */
}
int main(void){
 counter_followups();
 street_guards();
 buffer_window();
 successive_street_attacks();
 guard_pushback();
 strike_after_recoil();
 final_followthrough();
 verify_tactics();
 Story s;story_new(&s,0);s.dialogue=0;s.x=2;s.y=7;s.facing=0;
 press(&s,1);assert(s.battle==BATTLE_DODGE&&s.battle_focus==4);
 assert(STORY_BATTLE_BEAT==30u&&STORY_BATTLE_PARRY>=10u);
 uint32_t facts_pose=render(&s,0);
 press(&s,256);assert(s.battle_choice==1u); /* CARE shields one hit. */
 assert(facts_pose!=render(&s,0));
 assert(s.battle==BATTLE_DODGE&&s.battle_guard==1u);
 /* press() also delivers a release tick; start this exact beat at zero. */
 s.battle_timer=0;
 s.battle_lane=(uint8_t)story_attack_lane(&s,0);
 /* First full half-second contains no damage before the stated tell. */
 for(unsigned i=0;i<STORY_BATTLE_BEAT-1u;i++){
  story_tick(&s,0);assert(s.battle_focus==4u&&s.battle_guard==1u);
 }
 assert(s.battle_timer==STORY_BATTLE_BEAT-1u);
 uint32_t telegraph=render(&s,STORY_BATTLE_BEAT-1u);
 story_tick(&s,0); /* The first paper hits, the CARE shield absorbs it. */
 assert(s.battle_focus==4u&&!s.battle_guard);
 press(&s,256);press(&s,256);assert(s.battle_choice==1u&&!s.battle_guard);
 assert(telegraph!=render(&s,STORY_BATTLE_BEAT));
 /* The next lane is the one drawn by the shared attack function. A timed
    parry protects it. Merely holding A does not sustain the parry. */
 s.battle_lane=(uint8_t)story_attack_lane(&s,1);
 s.battle_timer=(uint8_t)(story_brawl_strike_end(&s,1u)-5u);
 s.battle_parry=0;s.battle_parry_cd=0;s.old_keys=0;
 story_tick(&s,1); /* five ticks before the strike */
 assert(s.battle_parry>0u && s.battle_parry_cd>0u);
 for(int k=0;k<4;k++)story_tick(&s,0);
 assert(s.battle_timer==story_brawl_strike_end(&s,1u));
 assert(s.battle_focus==4u);
 /* With guard/parry both absent, standing in the warned lane loses one. */
 s.battle_timer=(uint8_t)(story_brawl_strike_end(&s,2u)-1u);
 s.battle_lane=(uint8_t)story_attack_lane(&s,2);
 s.battle_parry=0;s.battle_guard=0;s.battle_impact=0;
 story_tick(&s,0);
 assert(s.battle_focus==3u);
 /* Merely surviving a complete enemy attack cycle cannot win. */
 s.battle_lane=(uint8_t)((story_attack_lane(&s,3)+1)%3);
 s.battle_timer=(uint8_t)(story_brawl_cycle(&s)-1u);
 unsigned damage=s.battle_damage;
 story_tick(&s,0);
 assert(s.battle==BATTLE_DODGE&&s.battle_progress==0u&&s.battle_timer==0u);
 assert(s.battle_damage==damage);
 /* A physical punch lands once at the extension frame. */
 s.battle_parry=0;s.battle_punch=0;s.battle_range=0;s.battle_lane=1;s.old_keys=0;
 s.battle_damage=STORY_BRAWL_HP-1u;
 story_tick(&s,2u);
 for(unsigned i=0;i<STORY_BRAWL_PUNCH_TICKS-STORY_BRAWL_CONTACT_TICK;i++)story_tick(&s,0u);
 assert(s.battle==BATTLE_DODGE&&s.battle_progress==1u&&s.battle_guard);
 assert(s.battle_punch==STORY_BRAWL_CONTACT_TICK&&s.battle_damage==0u);
 /* Nonviolent exit stays an explicit, nonpunishing option. */
 press(&s,8);
 assert(s.battle==BATTLE_NONE && !s.dialogue);
 press(&s,2);assert(s.dialogue);
 puts("Street duel: live stances, guard heights and spacing, buffered attacks, counter-kick follow-ups, eight-tick recoil, seamless rounds, saved win and optional dialogue OK");
 return 0;
}
