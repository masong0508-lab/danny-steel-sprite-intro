#pragma once
#include "story.h"
#include "hd_brawl_motion.h"
/* The original lane function now tells which side the rival's fist is
   aimed at, not a projectile. Every update is one real VBlank. The
   two spare editor bytes and exploration cooldown are exclusive here. */
static inline unsigned story_brawl_phase(const Story *s){
 return s->battle_timer%STORY_BATTLE_BEAT;
}
static inline unsigned story_brawl_target(const Story *s){
 return (unsigned)story_attack_lane(s,s->battle_timer/STORY_BATTLE_BEAT);
}
static inline int story_brawl_open(const Story *s){
 return story_brawl_phase(s)<STORY_BRAWL_OPEN_TICKS;
}
static inline int story_brawl_x(const Story *s){
 return brawl_lateral(s->battle_lane,s->anim);
}
static inline int story_brawl_z(const Story *s){
 return brawl_depth(s->battle_range,s->battle_depth_ticks);
}
static inline unsigned story_brawl_attack_ticks(const Story *s){return s->battle_punch&31u;}
static inline int story_brawl_is_kick(const Story *s){return !!(s->battle_punch&STORY_BRAWL_KICK_FLAG);}
static inline int story_brawl_can_link(const Story *s){
 /* The jab retracts for eight ticks after contact. Only a landed jab
    staggers the rival long enough for a follow-up outside the normal opening. */
 return !story_brawl_is_kick(s)&&story_brawl_attack_ticks(s)>0u&&
        story_brawl_attack_ticks(s)<=STORY_BRAWL_CONTACT_TICK&&
        brawl_impact_kind(s->battle_impact)==BRAWL_HIT;
}
static inline void story_brawl_reset_round(Story *s){
 s->battle_timer=0;s->battle_lane=1;s->battle_range=0;s->anim=0;
 s->battle_depth_ticks=s->battle_impact=0;
 s->battle_damage=0;s->battle_punch=0;
 s->battle_guard=(uint8_t)(s->battle_choice==1u);
 s->battle_parry=s->battle_parry_cd=0;
}
/* Return 1 = duel victory or drill complete, -1 = lost focus, 2 = safe exit. */
static inline int story_brawl_step_keys(Story *s,uint16_t keys,uint16_t pressed){
 enum { A=1,B=2,START=8,RIGHT=16,LEFT=32,UP=64,DOWN=128,R=256,L=512 };
 if(s->battle==BATTLE_MENU){
  if(pressed==R&&s->cult_enemy==STORY_SPAR_PARTNER&&!s->battle_progress){
   s->battle_drill=s->battle_drill==STORY_DRILL_LINK?STORY_DRILL_OFF:STORY_DRILL_LINK;
   return 0;
  }
  if(pressed&LEFT)s->battle_choice=(uint8_t)((s->battle_choice+2u)%3u);
  if(pressed&RIGHT)s->battle_choice=(uint8_t)((s->battle_choice+1u)%3u);
  if(pressed&(B|START))return 2;
  if(pressed&A){
   if(s->battle_choice==2u)return 2;
   story_brawl_reset_round(s);s->battle=BATTLE_DODGE;
  }
  return 0;
 }
 if(pressed&START)return 2;
 int link=(pressed&L)&&story_brawl_can_link(s);
 s->battle_impact=(uint8_t)brawl_impact_advance(s->battle_impact);
 unsigned old_lane=s->battle_lane;
 if(s->anim&15u)--s->anim;
 if(!(s->anim&15u)){
  s->anim=0;
  if((keys&LEFT)&&s->battle_lane>0)--s->battle_lane;
  else if((keys&RIGHT)&&s->battle_lane<2)++s->battle_lane;
  if(old_lane!=s->battle_lane)s->anim=(uint8_t)((old_lane<<4)|BRAWL_SIDE_TICKS);
 }
 if(s->battle_depth_ticks)--s->battle_depth_ticks;
 if(!s->battle_depth_ticks){
  unsigned old_range=s->battle_range;
  if(keys&UP)s->battle_range=0;
  else if(keys&DOWN)s->battle_range=1;
  if(old_range!=s->battle_range)s->battle_depth_ticks=BRAWL_DEPTH_TICKS;
 }
 if(s->battle_parry)--s->battle_parry;
 if(s->battle_parry_cd)--s->battle_parry_cd;
 if(story_brawl_attack_ticks(s)>1u)--s->battle_punch;
 else s->battle_punch=0;
 if((pressed&A)&&!s->battle_parry_cd){
  s->battle_parry=(uint8_t)(s->battle_choice==0u?STORY_FACTS_PARRY_TICKS:STORY_CARE_PARRY_TICKS);
  s->battle_parry_cd=(uint8_t)(s->battle_choice==0u?STORY_FACTS_PARRY_COOLDOWN:STORY_CARE_PARRY_COOLDOWN);
  s->battle_punch=0;
 }else if((pressed&(B|L))&&(!s->battle_punch||link)&&!s->battle_parry){
  if(pressed&L){
   unsigned leg=(s->battle_damage&1u)?STORY_BRAWL_LEFT_LEG_FLAG:0u;
   s->battle_punch=(uint8_t)(STORY_BRAWL_KICK_FLAG|STORY_BRAWL_KICK_TICKS|leg|
                            (link?STORY_BRAWL_LINK_FLAG:0u));
  }else s->battle_punch=STORY_BRAWL_PUNCH_TICKS;
 }
 /* Contact occurs once at full extension. A closed or distant target
    cannot be hit by repeatedly pressing the attack button. */
 int kick=story_brawl_is_kick(s),linked=s->battle_punch&STORY_BRAWL_LINK_FLAG;
 if(story_brawl_attack_ticks(s)==(kick?STORY_BRAWL_KICK_CONTACT:STORY_BRAWL_CONTACT_TICK)&&
    (kick?brawl_kick_reaches(story_brawl_x(s),story_brawl_z(s)):
          brawl_punch_reaches(story_brawl_x(s),story_brawl_z(s)))&&
    (story_brawl_open(s)||linked)&&s->battle_damage<STORY_BRAWL_HP){
  ++s->battle_damage;
  s->battle_impact=(uint8_t)brawl_impact(linked?BRAWL_LINK_HIT:BRAWL_HIT);
  if(linked&&s->battle_drill==STORY_DRILL_LINK&&s->cult_enemy==STORY_SPAR_PARTNER){
   s->battle_drill=STORY_DRILL_COMPLETE;
   return 1;
  }
 }
 if(s->battle_damage>=STORY_BRAWL_HP)goto round_won;
 ++s->battle_timer;
 if(s->battle_timer%STORY_BATTLE_BEAT==0){
  unsigned beat=s->battle_timer/STORY_BATTLE_BEAT-1u;
  if(brawl_strike_reaches(story_brawl_x(s),story_brawl_z(s),
                          (unsigned)story_attack_lane(s,(int)beat))){
   if(s->battle_parry){
    /* A successful close-range parry is a counter, not mere survival. */
    ++s->battle_damage;
    s->battle_impact=(uint8_t)brawl_impact(BRAWL_COUNTER);
    if(s->battle_choice==0u&&s->battle_focus<4u)++s->battle_focus;
   }else if(s->battle_guard){
    s->battle_guard=0;s->battle_impact=(uint8_t)brawl_impact(BRAWL_BLOCK);
   }else if(s->battle_focus){
    --s->battle_focus;s->battle_impact=(uint8_t)brawl_impact(BRAWL_HURT);
   }
  }
 }
 if(!s->battle_focus)return -1;
 if(s->battle_damage>=STORY_BRAWL_HP)goto round_won;
 if(s->battle_timer>=STORY_BATTLE_BEAT*STORY_BATTLE_STRIKES)s->battle_timer=0;
 return 0;
 round_won:
 if(++s->battle_progress>=2u)return 1;
 s->battle=BATTLE_MENU;s->battle_choice=0;
 story_brawl_reset_round(s);
 return 0;
}
/* Retain the pressed-only entry point for small host clients. */
static inline int story_brawl_step(Story *s,uint16_t pressed){
 return story_brawl_step_keys(s,pressed,pressed);
}
