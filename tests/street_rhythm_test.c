#include "story.h"
#include "story_brawl.h"
#include <assert.h>
#include <stdio.h>
/* Street rivals: their own rhythms, a fake-out, guard breaks, knockback. */
static Story street(unsigned rival){
 Story s={.battle=BATTLE_DODGE,.cult_enemy=(uint8_t)rival,.battle_focus=4,.battle_lane=1};
 return s;
}
static void rhythms(void){
 unsigned cycles[CULT_ENCOUNTERS];
 for(unsigned r=0;r<CULT_ENCOUNTERS;r++){
  Story s=street(r);cycles[r]=story_brawl_cycle(&s);
  assert(cycles[r]<=255u&&story_brawl_strike_ticks(&s,0)==STORY_BATTLE_BEAT);
  /* Each strike walks the shared pose scale from 0 up to its contact. */
  for(unsigned b=0;b<STORY_BATTLE_STRIKES;b++){
   unsigned end=story_brawl_strike_end(&s,b),n=story_brawl_strike_ticks(&s,b);
   s.battle_timer=(uint8_t)(end-n);assert(story_brawl_beat(&s)==b&&story_brawl_phase(&s)==0u);
   s.battle_timer=(uint8_t)(end-1u);assert(story_brawl_beat(&s)==b);
   assert(story_brawl_feint(&s,b)?story_brawl_phase(&s)<=20u:story_brawl_phase(&s)>=25u);
  }
 }
 assert(cycles[0]!=cycles[1]&&cycles[1]!=cycles[2]&&cycles[0]!=cycles[2]);
 Story coach=street(STORY_SPAR_PARTNER);
 assert(story_brawl_cycle(&coach)==STORY_BATTLE_BEAT*STORY_BATTLE_STRIKES);
}
static void feint_never_lands(void){
 Story s=street(2);
 unsigned beat=2u;assert(story_brawl_feint(&s,beat));
 s.battle_lane=(uint8_t)story_attack_lane(&s,(int)beat);
 s.battle_timer=(uint8_t)(story_brawl_strike_end(&s,beat)-3u);
 for(unsigned i=0;i<3u;i++)story_tick(&s,0);
 assert(s.battle_focus==4u&&!s.battle_impact);
}
static void guard_break_combo(void){
 for(unsigned r=0;r<CULT_ENCOUNTERS;r++){
  /* Find a raised high guard in this rival's rhythm. */
  Story s=street(r);unsigned t=0;
  for(;t<story_brawl_cycle(&s);t++){
   s.battle_timer=(uint8_t)t;
   if(story_brawl_rival_guard(r,story_brawl_phase(&s),story_brawl_target(&s))==BRAWL_GUARD_HIGH){
    /* Contact lands eight ticks later; keep the guard up through it. */
    Story probe=s;probe.battle_timer=(uint8_t)(t+STORY_BRAWL_PUNCH_TICKS-STORY_BRAWL_CONTACT_TICK);
    if(story_brawl_rival_guard(r,story_brawl_phase(&probe),story_brawl_target(&probe))==BRAWL_GUARD_HIGH)break;
   }
  }
  assert(t<story_brawl_cycle(&s));
  s.battle_timer=(uint8_t)(t-1u);
  Story plain=s;
  story_tick(&plain,2u);
  while(story_brawl_attack_ticks(&plain)>STORY_BRAWL_CONTACT_TICK)story_tick(&plain,0);
  assert(brawl_impact_kind(plain.battle_impact)==BRAWL_DEFLECT&&!plain.battle_damage);
  /* Holding UP while already close and jabbing is still pushed aside. */
  Story held=s;
  held.old_keys=64u;
  story_tick(&held,64u|2u);
  while(story_brawl_attack_ticks(&held)>STORY_BRAWL_CONTACT_TICK)story_tick(&held,64u);
  assert(brawl_impact_kind(held.battle_impact)==BRAWL_DEFLECT&&!held.battle_damage);
  /* UP and B tapped together drive through it. */
  story_tick(&s,64u|2u);
  assert(s.battle_punch&STORY_BRAWL_DRIVE_FLAG);
  while(story_brawl_attack_ticks(&s)>STORY_BRAWL_CONTACT_TICK)story_tick(&s,64u);
  assert(brawl_impact_kind(s.battle_impact)==BRAWL_BREAK&&s.battle_damage==1u);
  assert(story_brawl_can_link(&s)&&brawl_rival_staggered(s.battle_impact));
  story_tick(&s,512u);
  assert(story_brawl_is_kick(&s)&&(s.battle_punch&STORY_BRAWL_LINK_FLAG));
  for(unsigned i=0;i<10u;i++)story_tick(&s,0);
  assert(s.battle_damage==2u&&brawl_impact_kind(s.battle_impact)==BRAWL_LINK_HIT);
 }
}
static void knockback_then_pressure(void){
 Story s=street(0);
 unsigned beat=0;
 while(story_attack_lane(&s,(int)beat)!=1)beat++;
 s.battle_timer=(uint8_t)(story_brawl_strike_end(&s,beat)-1u);
 story_tick(&s,0);
 assert(s.battle_focus==3u&&s.battle_range==1u&&s.battle_knocked_back);
 for(unsigned i=0;i<BRAWL_DEPTH_TICKS;i++)story_tick(&s,0);
 assert(story_brawl_z(&s)==BRAWL_FAR);
 /* The rival's next real strike whiffs, then they step back in. */
 Story held=s;
 while(s.battle_knocked_back)story_tick(&s,0);
 assert(s.battle_focus==3u&&s.battle_range==0u);
 while(held.battle_knocked_back)story_tick(&held,128u);
 assert(held.battle_range==1u);
}
int main(void){
 rhythms();feint_never_lands();guard_break_combo();knockback_then_pressure();
 puts("street rivals: own rhythms, fake-outs, guard breaks and knockback OK");
 return 0;
}
