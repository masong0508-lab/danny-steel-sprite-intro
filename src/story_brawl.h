#pragma once
#include "story.h"
#include "hd_brawl_motion.h"
/* The original lane function now tells which side the rival's fist is
   aimed at, not a projectile. Every update is one real VBlank. The
   two spare editor bytes and exploration cooldown are exclusive here. */
/* Street rivals each fight to their own rhythm instead of one metronome.
   Every cycle still has four strikes and opens on a full 30-tick strike.
   A feint shows the windup, then pulls back without throwing. The park
   coach keeps the steady 30-tick lesson beat. */
#define STORY_BRAWL_FEINT 0x80u
static const uint8_t story_brawl_rhythm[CULT_ENCOUNTERS][STORY_BATTLE_STRIKES]={
 {30,20,20,36},                  /* quick double jab, then a loaded swing */
 {30,42,42,24},                  /* two slow heavy hands, then a snap shot */
 {30,24,30|STORY_BRAWL_FEINT,20} /* fakes a swing, then hits fast */
};
static inline unsigned story_brawl_rhythm_at(const Story *s,unsigned beat){
 if(s->cult_enemy>=CULT_ENCOUNTERS)return STORY_BATTLE_BEAT;
 return story_brawl_rhythm[s->cult_enemy][beat%STORY_BATTLE_STRIKES];
}
static inline unsigned story_brawl_strike_ticks(const Story *s,unsigned beat){
 return story_brawl_rhythm_at(s,beat)&~STORY_BRAWL_FEINT;
}
static inline int story_brawl_feint(const Story *s,unsigned beat){
 return !!(story_brawl_rhythm_at(s,beat)&STORY_BRAWL_FEINT);
}
/* Tick on which strike `beat` lands; the last one closes the cycle. */
static inline unsigned story_brawl_strike_end(const Story *s,unsigned beat){
 unsigned end=0;
 for(unsigned i=0;i<=beat&&i<STORY_BATTLE_STRIKES;i++)end+=story_brawl_strike_ticks(s,i);
 return end;
}
static inline unsigned story_brawl_cycle(const Story *s){
 return story_brawl_strike_end(s,STORY_BATTLE_STRIKES-1u);
}
static inline unsigned story_brawl_beat(const Story *s){
 unsigned t=s->battle_timer;
 for(unsigned i=0;i<STORY_BATTLE_STRIKES;i++){
  unsigned n=story_brawl_strike_ticks(s,i);
  if(t<n)return i;
  t-=n;
 }
 return STORY_BATTLE_STRIKES-1u;
}
/* The strike's progress on the shared 30-step pose scale, so every
   rhythm uses the same windup, guard and contact silhouettes. */
static inline unsigned story_brawl_phase(const Story *s){
 unsigned beat=story_brawl_beat(s),n=story_brawl_strike_ticks(s,beat);
 unsigned into=s->battle_timer-(story_brawl_strike_end(s,beat)-n);
 unsigned phase=into*STORY_BATTLE_BEAT/n;
 if(phase>=STORY_BATTLE_BEAT)phase=STORY_BATTLE_BEAT-1u;
 /* A feint rises to the full guard-dropping windup and sinks back. */
 if(story_brawl_feint(s,beat)&&phase>20u)phase=40u-phase;
 return phase;
}
static inline unsigned story_brawl_target(const Story *s){
 return (unsigned)story_attack_lane(s,(int)story_brawl_beat(s));
}
/* The same changing guard drives the rival silhouette and contact test.
   The coach keeps the original ring opening and never adopts these guards. */
static inline unsigned story_brawl_rival_guard(unsigned rival,unsigned phase,unsigned lane){
 if(rival>=CULT_ENCOUNTERS||phase<10u||phase>=25u)return 0;
 return ((rival+(lane==2u)+(phase>=18u))&1u)?BRAWL_GUARD_LOW:BRAWL_GUARD_HIGH;
}
static inline int story_brawl_open(const Story *s){
 unsigned phase=story_brawl_phase(s);
 return s->cult_enemy==STORY_SPAR_PARTNER?phase<STORY_BRAWL_OPEN_TICKS:
        !story_brawl_rival_guard(s->cult_enemy,phase,story_brawl_target(s));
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
        (brawl_impact_kind(s->battle_impact)==BRAWL_HIT||
         brawl_impact_kind(s->battle_impact)==BRAWL_BREAK);
}
/* A driven jab (UP and B tapped together) goes through a raised high
   guard at close range: it lands, and the rival reels long enough for an
   L kick to follow. A jab thrown while UP is simply held is still pushed
   aside. Jabs never use the kick-leg bit, so it marks the drive. */
#define STORY_BRAWL_DRIVE_WINDOW 3u
#define STORY_BRAWL_DRIVE_FLAG STORY_BRAWL_LEFT_LEG_FLAG
static inline int story_brawl_breaks_guard(const Story *s,unsigned guard){
 return s->cult_enemy<CULT_ENCOUNTERS&&guard==BRAWL_GUARD_HIGH&&
        !story_brawl_is_kick(s)&&(s->battle_punch&STORY_BRAWL_DRIVE_FLAG)&&
        !s->battle_range;
}
/* A real timed street counter opens one kick follow-up. A parry attempt,
   spent CARE shield or ring lesson alone never opens this window. */
static inline int story_brawl_can_riposte(const Story *s){
 return s->battle==BATTLE_DODGE&&s->cult_enemy<CULT_ENCOUNTERS&&
        !story_brawl_attack_ticks(s)&&
        brawl_impact_kind(s->battle_impact)==BRAWL_COUNTER;
}
static inline void story_brawl_reset_round(Story *s){
 s->battle_timer=0;s->battle_lane=1;s->battle_range=0;s->anim=0;
 s->battle_depth_ticks=s->battle_impact=0;
 s->battle_damage=0;s->battle_punch=0;
 s->battle_guard=(uint8_t)(s->battle_choice==1u);
 s->activity_choice=0;
 s->battle_parry=s->battle_parry_cd=0;
}
/* Return 1 = duel victory or drill complete, -1 = lost focus, 2 = safe exit. */
static inline int story_brawl_step_keys(Story *s,uint16_t keys,uint16_t pressed){
 enum { A=1,B=2,SELECT=4,START=8,RIGHT=16,LEFT=32,UP=64,DOWN=128,R=256,L=512 };
 if(s->battle==BATTLE_MENU){
  if(s->cult_enemy==STORY_SPAR_PARTNER&&!s->battle_progress){
   /* R keeps the original toggle; SELECT advances the optional lessons. */
   if(pressed==R){
    s->battle_drill=s->battle_drill==STORY_DRILL_OFF?STORY_DRILL_LINK:STORY_DRILL_OFF;
    return 0;
   }
   if(pressed==SELECT){
    switch(s->battle_drill){
     case STORY_DRILL_LINK:s->battle_drill=STORY_DRILL_COUNTER;break;
     case STORY_DRILL_COUNTER:s->battle_drill=STORY_DRILL_FOOTWORK;break;
     case STORY_DRILL_FOOTWORK:s->battle_drill=STORY_DRILL_OFF;break;
     default:s->battle_drill=STORY_DRILL_LINK;break;
    }
    return 0;
   }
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
 int street=s->cult_enemy!=STORY_SPAR_PARTNER;
 if(street&&(pressed&R)){
  s->battle_choice^=1u;
  s->battle_guard=(uint8_t)(s->battle_choice==1u&&!s->battle_guard_spent);
 }
 int riposte=(pressed&L)&&!(pressed&A)&&story_brawl_can_riposte(s);
 int link=(pressed&L)&&(story_brawl_can_link(s)||riposte);
 unsigned attack=pressed&(B|L);
 if(street&&attack&&!link&&story_brawl_attack_ticks(s)&&story_brawl_attack_ticks(s)<=4u)
  s->battle_buffered_attack=(attack&L)?2u:1u;
 s->battle_impact=(uint8_t)brawl_impact_advance(s->battle_impact);
 unsigned old_lane=s->battle_lane;
 if(s->anim&15u)--s->anim;
 if(!(s->anim&15u)){
  s->anim=0;
  if((keys&LEFT)&&s->battle_lane>0)--s->battle_lane;
  else if((keys&RIGHT)&&s->battle_lane<2)++s->battle_lane;
  if(old_lane!=s->battle_lane){
   s->anim=(uint8_t)((old_lane<<4)|BRAWL_SIDE_TICKS);
   /* Teach a genuine move away from the threatened line during windup.
      Merely waiting in an unrelated stance earns no drill credit. */
   if(!street&&s->battle_drill==STORY_DRILL_FOOTWORK&&
      story_brawl_phase(s)>=12u&&old_lane==story_brawl_target(s))
    s->battle_drill_evading=1;
  }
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
 /* Transition out of the counter pose into the existing kick animation.
    Do not reset the recharge: the kick does not grant another parry. */
 if(riposte)s->battle_parry=0;
 if(story_brawl_attack_ticks(s)>1u)--s->battle_punch;
 else s->battle_punch=0;
 if(!attack&&!s->battle_punch&&s->battle_buffered_attack)
  attack=s->battle_buffered_attack==2u?L:B;
 if(street&&(pressed&UP))s->battle_drive=STORY_BRAWL_DRIVE_WINDOW;
 else if(s->battle_drive)--s->battle_drive;
 if((pressed&A)&&!s->battle_parry_cd){
  s->battle_parry=(uint8_t)(s->battle_choice==0u?STORY_FACTS_PARRY_TICKS:STORY_CARE_PARRY_TICKS);
  s->battle_parry_cd=(uint8_t)(s->battle_choice==0u?STORY_FACTS_PARRY_COOLDOWN:STORY_CARE_PARRY_COOLDOWN);
  s->battle_punch=0;s->battle_buffered_attack=0;
 }else if(attack&&(!s->battle_punch||link)&&!s->battle_parry){
  s->battle_buffered_attack=0;
  if(attack&L){
   unsigned leg=(s->battle_damage&1u)?STORY_BRAWL_LEFT_LEG_FLAG:0u;
   s->battle_punch=(uint8_t)(STORY_BRAWL_KICK_FLAG|STORY_BRAWL_KICK_TICKS|leg|
                            (link?STORY_BRAWL_LINK_FLAG:0u));
  }else s->battle_punch=(uint8_t)(STORY_BRAWL_PUNCH_TICKS|
                                  (street&&s->battle_drive?STORY_BRAWL_DRIVE_FLAG:0u));
 }else if(street&&(pressed&UP)&&!story_brawl_is_kick(s)&&
          story_brawl_attack_ticks(s)+STORY_BRAWL_DRIVE_WINDOW>STORY_BRAWL_PUNCH_TICKS){
  /* UP can land a moment after B and still count as tapped together. */
  s->battle_punch|=STORY_BRAWL_DRIVE_FLAG;
 }

 /* Contact occurs once at full extension. On the street, strike around
    the rival's guard or catch it from the side while still in reach. */
 int kick=story_brawl_is_kick(s),linked=s->battle_punch&STORY_BRAWL_LINK_FLAG;
 if(story_brawl_attack_ticks(s)==(kick?STORY_BRAWL_KICK_CONTACT:STORY_BRAWL_CONTACT_TICK)&&
    (kick?brawl_kick_reaches(story_brawl_x(s),story_brawl_z(s)):
          brawl_punch_reaches(story_brawl_x(s),story_brawl_z(s)))&&
    (street||story_brawl_open(s)||linked)&&s->battle_damage<STORY_BRAWL_HP){
  unsigned guard=story_brawl_rival_guard(s->cult_enemy,story_brawl_phase(s),story_brawl_target(s));
  if(!linked&&street&&brawl_overlap(story_brawl_x(s),0,11)&&
     story_brawl_breaks_guard(s,guard)){
   /* The jab smashes through the raised guard: it lands, and the rival
      reels long enough for a linked kick. */
   ++s->battle_damage;
   s->battle_impact=(uint8_t)brawl_impact(BRAWL_BREAK);
  }else if(!linked&&guard==(kick?BRAWL_GUARD_LOW:BRAWL_GUARD_HIGH)&&brawl_overlap(story_brawl_x(s),0,11)){
   s->battle_impact=(uint8_t)brawl_impact(BRAWL_DEFLECT);
   if(!s->battle_range){
    /* Reverse an approach at its current depth; stationary button presses
       cannot close the distance after the rival pushes the strike away. */
    s->battle_depth_ticks=(uint8_t)(BRAWL_DEPTH_TICKS-s->battle_depth_ticks);
    s->battle_range=1;
   }
  }else{
   ++s->battle_damage;
   s->battle_impact=(uint8_t)brawl_impact(linked?BRAWL_LINK_HIT:BRAWL_HIT);
   if(!street&&((linked&&s->battle_drill==STORY_DRILL_LINK)||
      (kick&&s->battle_drill==STORY_DRILL_FOOTWORK&&s->battle_drill_ready))){
    s->battle_drill=STORY_DRILL_COMPLETE;
    return 1;
   }
  }
 }
 if(s->battle_damage>=STORY_BRAWL_HP){if(street)++s->battle_timer;goto round_won;}
 unsigned beat=story_brawl_beat(s);
 ++s->battle_timer;
 if(s->battle_timer==story_brawl_strike_end(s,beat)&&!story_brawl_feint(s,beat)&&
    (!street||!brawl_rival_staggered(s->battle_impact))){
  unsigned target=(unsigned)story_attack_lane(s,(int)beat);
  int knocked=s->battle_knocked_back;
  s->battle_knocked_back=0;
  int reached=brawl_strike_reaches(story_brawl_x(s),story_brawl_z(s),target);
  if(!street&&s->battle_drill==STORY_DRILL_FOOTWORK){
   if(s->battle_drill_evading&&!reached&&story_brawl_z(s)>=BRAWL_STRIKE_Z)
    s->battle_drill_ready=1;
   s->battle_drill_evading=0;
  }
  if(reached){
   if(s->battle_parry){
    /* A successful close-range parry is a counter, not mere survival. */
    ++s->battle_damage;
    s->battle_impact=(uint8_t)brawl_impact(BRAWL_COUNTER);
    if(s->battle_choice==0u&&s->battle_focus<4u)++s->battle_focus;
    if(!street&&s->battle_drill==STORY_DRILL_COUNTER){
     s->battle_drill=STORY_DRILL_COMPLETE;
     return 1;
    }
   }else if(s->battle_guard){
    s->battle_guard=0;s->battle_impact=(uint8_t)brawl_impact(BRAWL_BLOCK);
    if(street)s->battle_guard_spent=1;
   }else if(s->battle_focus){
    --s->battle_focus;s->battle_impact=(uint8_t)brawl_impact(BRAWL_HURT);
    if(!street)s->battle_drill_ready=0;
    else if(!s->battle_range&&!s->battle_depth_ticks){
     /* A clean hit on the street knocks Danny back a step. */
     s->battle_range=1;s->battle_depth_ticks=BRAWL_DEPTH_TICKS;
     s->battle_knocked_back=1;
    }
   }
  }else if(knocked&&s->battle_range&&!s->battle_depth_ticks&&!(keys&DOWN)){
   /* After knocking Danny back the rival presses in on the next strike;
      only a held retreat keeps the gap. */
   s->battle_range=0;s->battle_depth_ticks=BRAWL_DEPTH_TICKS;
  }
 }
 if(!s->battle_focus)return -1;
 if(s->battle_damage>=STORY_BRAWL_HP)goto round_won;
 if(s->battle_timer>=story_brawl_cycle(s))s->battle_timer=0;
 return 0;
 round_won:
 if(++s->battle_progress>=2u)return 1;
 if(street){
  s->battle_damage=0;s->battle_guard_spent=0;
  s->battle_guard=(uint8_t)(s->battle_choice==1u);
  if(s->battle_timer>=story_brawl_cycle(s))s->battle_timer=0;
  return 0;
 }
 s->battle=BATTLE_MENU;s->battle_choice=0;
 story_brawl_reset_round(s);
 return 0;
}
/* Retain the pressed-only entry point for small host clients. */
static inline int story_brawl_step(Story *s,uint16_t pressed){
 return story_brawl_step_keys(s,pressed,pressed);
}
