#include "relay_driver.h"
#include "story_brawl.h"
#include "story_save.h"
#include <stdio.h>

enum { KICK = 512 };

static void idle(Story *s, unsigned count){
    for(unsigned tick=0; tick<count; ++tick)story_tick(s,0);
}

/* Begin the ordinary jab from the opening stance, then use a fresh L
   edge during recovery. Run the real story/input clock for both hits. */
static void linked_kicks(void){
    for(unsigned delay=0; delay<=8u; ++delay){
        Story s={.battle=BATTLE_DODGE,.battle_focus=4,.battle_lane=1};
        story_tick(&s,IN_B);
        idle(&s,4);
        assert(s.battle_damage==1);
        idle(&s,delay);
        story_tick(&s,KICK);
        assert(story_brawl_is_kick(&s));
        idle(&s,7);
        assert(s.battle_damage==1);
        story_tick(&s,0);
        assert(s.battle_damage==(delay<8u?2u:1u));
        idle(&s,9);
        assert(s.battle_damage==(delay<8u?2u:1u));
    }
    /* Holding L before contact cannot register a second action. Moving
       outside the contact radius or stepping back makes the follow-up miss. */
    for(unsigned which=0; which<4u; ++which){
        Story s={.battle=BATTLE_DODGE,.battle_focus=4,.battle_lane=1};
        if(which==3u)s.battle_lane=2;
        story_tick(&s,IN_B);
        for(unsigned tick=0; tick<4u; ++tick)story_tick(&s,which==0u?KICK:0);
        assert(s.battle_damage==(which==3u?0u:1u));
        unsigned move=which==1u?IN_RIGHT:which==2u?IN_DOWN:0u;
        story_tick(&s,(uint16_t)(KICK|move));
        assert(story_brawl_is_kick(&s)==(which==1u||which==2u));
        for(unsigned tick=0; tick<8u; ++tick)story_tick(&s,(uint16_t)(KICK|move));
        assert(s.battle_damage==(which==3u?0u:1u));
    }
}

/* Counting a hit must never switch which leg is raised during withdrawal,
   even after the eight-tick spark on the opponent has faded. */
static void kick_foot(void){
    for(unsigned linked=0; linked<2u; ++linked){
        for(unsigned hits=0; hits<2u; ++hits){
            Story s={.battle=BATTLE_DODGE,.battle_focus=4,.battle_lane=1};
            s.battle_damage=(uint8_t)hits;
            if(linked){
                story_tick(&s,IN_B);
                idle(&s,4);
            }
            unsigned left=s.battle_damage&1u;
            story_tick(&s,KICK);
            for(unsigned ticks=18u; ticks; --ticks){
                assert(story_brawl_attack_ticks(&s)==ticks);
                assert(!!(s.battle_punch&STORY_BRAWL_LEFT_LEG_FLAG)==left);
                story_tick(&s,0);
            }
            assert(s.battle_damage==hits+linked+1u && !s.battle_punch);
        }
    }
}

static void walk_to_spar(Story *s,unsigned seed){
    story_new_seeded(s,0,seed);
    in_press(s,IN_B); /* dismiss the opening */
    in_press(s,IN_B); /* open the board at Potheads */
    assert(s->neighborhood_cursor==9);
    in_press(s,IN_DOWN);
    in_press(s,IN_A);
    assert(s->neighborhood_target==11u);
    assert(relay_walk(s)>0);
    assert(story_workshop_at(s)==10);
    in_press(s,IN_B);
    assert(story_interior_id(s)==10);
    in_press(s,IN_B);
    in_move(s,story_world_facing(1));
    int x=2,y=13;
    story_world_place(&x,&y);
    assert(s->x==x && s->y==y);
}

static void ordinary_match(Story *s,int win){
    in_press(s,IN_B);
    assert(s->battle==BATTLE_MENU && !strcmp(story_enemy_name(s),"PARK COACH"));
    for(unsigned tick=0; tick<2400u; ++tick){
        if(s->battle==BATTLE_MENU)in_press(s,IN_A);
        else if(s->battle==BATTLE_DODGE){
            unsigned key=0;
            if(win){
                if(s->battle_timer%STORY_BATTLE_BEAT==1u)key=IN_B;
                else if(story_brawl_attack_ticks(s)==STORY_BRAWL_CONTACT_TICK &&
                        !story_brawl_is_kick(s))key=KICK;
            }
            story_tick(s,(uint16_t)key);
        }else break;
    }
    assert(s->battle && s->battle!=BATTLE_MENU && s->battle!=BATTLE_DODGE);
    if(win)assert(s->battle_progress==2u);
    else assert(!s->battle_focus);
    in_press(s,IN_A);
    assert(!s->battle && !s->dialogue && !s->activity && !s->paused);
}

static void coach_drill(Story *s){
    in_press(s,IN_B); /* taking the job requires a separate choice in the ring */
    in_press(s,IN_R);
    assert(s->battle_drill==STORY_DRILL_LINK);
    in_press(s,IN_R); /* optional choice can be undone */
    assert(s->battle_drill==STORY_DRILL_OFF);
    in_press(s,IN_R);
    in_press(s,IN_RIGHT);
    story_tick(s,IN_A); /* CARE still gives its normal guard */
    story_tick(s,IN_B);
    idle(s,4);
    assert(s->battle==BATTLE_DODGE && s->battle_damage==1u && s->battle_guard);
    story_tick(s,KICK);
    idle(s,7);
    assert(s->battle==BATTLE_DODGE && s->battle_damage==1u);
    story_tick(s,0);
    assert(s->battle==BATTLE_SPAR_RESULT && s->battle_progress==0u && s->battle_damage==2u);
    assert(s->battle_drill==STORY_DRILL_COMPLETE && !strcmp(story_spar_result(s),"DRILL COMPLETE"));
    assert(brawl_impact_kind(s->battle_impact)==BRAWL_LINK_HIT);
    in_press(s,IN_A);
    assert(!s->battle && !s->risk_choice);
    /* A missed link and a standalone kick never earn the practice assignment. */
    in_press(s,IN_B);
    in_press(s,IN_R);
    story_tick(s,IN_A);
    story_tick(s,KICK);
    idle(s,STORY_BRAWL_KICK_TICKS);
    assert(s->battle==BATTLE_DODGE && s->battle_damage==1u);
    while(story_brawl_phase(s)!=0u)story_tick(s,0);
    story_tick(s,IN_B);
    idle(s,4);
    story_tick(s,KICK|IN_DOWN);
    idle(s,8);
    assert(s->battle==BATTLE_DODGE && s->battle_damage==2u && s->battle_drill==STORY_DRILL_LINK);
    in_press(s,IN_START);
    assert(!s->battle && !s->risk_choice);
    in_press(s,IN_B);in_press(s,IN_R);in_press(s,IN_A);
    for(unsigned ticks=0; s->battle==BATTLE_DODGE && ticks<800u; ++ticks)story_tick(s,0);
    assert(s->battle==BATTLE_SPAR_RESULT && !s->battle_focus);
    assert(!strcmp(story_spar_result(s),"NO LINK LANDED"));
    in_press(s,IN_B);
    assert(!s->battle && !s->risk_choice);
}

static void sport_route(void){
    for(unsigned seed=0; seed<STORY_WORLD_LAYOUTS; ++seed){
        Story s;
        walk_to_spar(&s,seed);
        /* The existing A action and the workshop stay accessible. */
        in_press(&s,IN_A);
        assert(s.dialogue && !s.battle);
        in_press(&s,IN_B);
        s.cult_stage=seed%2u?CULT_RESOLVED:0u;
        s.cult_pre_wins=2;
        s.cult_post_wins=4;
        s.rescue_stage=seed%2u?STORY_RESCUE_SAVED:STORY_RESCUE_NONE;
        s.bad_mask=3;
        uint8_t before[STORY_SAVE_BYTES],after[STORY_SAVE_BYTES];
        story_save_encode(&s,before);
        in_press(&s,IN_B);
        assert(s.battle==BATTLE_MENU && !strcmp(story_enemy_name(&s),"PARK COACH"));
        in_press(&s,IN_B); /* decline at the menu */
        assert(!s.battle&&!s.dialogue);
        in_press(&s,IN_B);
        in_press(&s,IN_A);
        assert(s.battle==BATTLE_DODGE);
        in_press(&s,IN_START); /* leave mid-round */
        assert(!s.battle && !s.dialogue && !s.paused);
        coach_drill(&s);
        ordinary_match(&s,seed%2u);
        story_save_encode(&s,after);
        assert(!memcmp(before,after,sizeof before));
        assert(s.neighborhood_target==11u && !s.neighborhood_seen && !s.interior_done);
        assert(s.bad_mask==3u &&
               s.rescue_stage==(seed%2u?STORY_RESCUE_SAVED:STORY_RESCUE_NONE));
    }
}

int main(void){
    linked_kicks();
    kick_foot();
    sport_route();
    puts("192 Park Shed routes, two-round matches, voluntary coach drill, saved state and jab-kick windows passed");
    return 0;
}
