/* Controller-only mGBA route, included by campaign_probe.c after its shared
   cartridge, walking, screenshot and read-only state observation helpers. */
#include "story_save.h"

static void park_spar_read_slot(Run *r,unsigned slot,uint8_t record[STORY_SAVE_BYTES]){
    for(unsigned i=0;i<STORY_SAVE_BYTES;i++)
        record[i]=(uint8_t)r->core->busRead8(r->core,0x0e000000u+slot*STORY_SAVE_STRIDE+i);
}

static void park_coach_drill(Run *r){
    tap(r,B); tap(r,R);
    require(r,state(r).battle==BATTLE_MENU&&state(r).battle_drill==STORY_DRILL_LINK,
            "coach assignment selected separately at check-in");
    picture(r,"spar-drill");
    tap(r,B);
    require(r,!state(r).battle&&!state(r).battle_drill,"decline drill without a cost");
    tap(r,B); tap(r,R); tap(r,RIGHT); /* select the CARE guard */
    press(r,A,1,0);
    frames(r,1);
    press(r,B,1,6); /* B after round start, L during landed jab recovery */
    press(r,L,1,40);
    Story drill=state(r);
    require(r,drill.battle==BATTLE_SPAR_RESULT&&drill.battle_drill==STORY_DRILL_COMPLETE&&
              !drill.battle_progress&&drill.battle_damage==2u&&
              brawl_impact_kind(drill.battle_impact)==BRAWL_LINK_HIT,
              "actual two-hit chain completes coach drill");
    picture(r,"spar-drill-complete");
    tap(r,A);
    require(r,!state(r).battle&&!state(r).battle_drill,"return from coach drill");
}

/* Keep the fighter out of contact while measuring the whole optional ring
   camera sweep. Jab/kick during travel, then sample the actual wins below. */
static void park_spar_motion(Run *r){
    enum { WINDOW=300 };
    press(r,A,1,0);input(r,DOWN);frames(r,60);
    Sample start=sample(r->core,&r->symbols),prev=start;
    unsigned flips=0,last=0,longest=0,over_two=0;
    int min_x=0,max_x=0;
    for(unsigned i=0;i<WINDOW;i++){
        unsigned keys=DOWN|((i/48u)&1u?RIGHT:LEFT);
        if(i%24u==8u)keys|=(i/24u)&1u?L:B;
        input(r,keys);frames(r,1);
        Sample now=sample(r->core,&r->symbols);
        require(r,combat_mode4(now.display)&&now.game.battle==BATTLE_DODGE&&
                now.game.cult_enemy==STORY_SPAR_PARTNER&&now.game.battle_range&&
                now.game.battle_focus==start.game.battle_focus&&!now.game.battle_damage,
                "ring cadence in a moving, out-of-range spar");
        if((now.display^prev.display)&0x10u){
            unsigned gap=i-last;
            if(flips){if(gap>longest)longest=gap;if(gap>2u)over_two++;}
            last=i;flips++;
        }
        int x=story_brawl_x(&now.game);
        if(x<min_x)min_x=x;
        if(x>max_x)max_x=x;
        prev=now;
    }
    require(r,flips>1u&&min_x<=-40&&max_x>=40&&combat_clock_matches(start,prev),
            "both ring movement extremes and native simulation clock");
    printf("Park ring movement and out-of-range attacks: %u frames, %u displayed pages, "
           "%.3f pages/s, longest complete gap %u, %u gaps over two, x=%d..%d\n",
           WINDOW,flips,flips/(WINDOW*r->seconds_per_frame),longest,over_two,min_x,max_x);
    input(r,0);
}

static void park_spar(Run *r){
    tap(r,B);
    require(r,state(r).paused&&state(r).neighborhood_cursor==STORY_POTHEADS_WORKSHOP,
            "open storefront job board");
    tap(r,DOWN); tap(r,A);
    require(r,state(r).neighborhood_target==11u,"track the Park Shed");
    walk(r,2,12,0);
    tap(r,B); tap(r,R);
    Story briefing=state(r);
    require(r,story_interior_id(&briefing)==10&&briefing.page==IN_BRIEF,
            "read park workshop directions to the spar");
    picture(r,"spar-directions");
    tap(r,B); tap(r,B);
    walk(r,2,13,0);
    frames(r,180); /* allow ordinary walking autosave to settle */
    Story street=state(r);
    require(r,story_spar_here(&street)&&!street.battle,"walk to park-side ring check-in");
    uint8_t before[STORY_SAVE_BYTES],after[STORY_SAVE_BYTES];
    park_spar_read_slot(r,street.slot,before);
    require(r,before[4]==STORY_SAVE_VER&&before[5]==street.x&&before[6]==street.y,
            "current check-in tile in regular cartridge save");
    r->record_audio=1;
    frames(r,1);
    picture(r,"spar-check-in");
    frames(r,44); /* let the player read the outdoor check-in before pressing B */
    tap(r,B);
    Story menu=state(r);
    require(r,menu.battle==BATTLE_MENU&&menu.cult_enemy==STORY_SPAR_PARTNER,
            "voluntarily enter the Park Coach ring");
    picture(r,"spar-menu");
    park_spar_motion(r); tap(r,START);
    require(r,!state(r).battle&&!state(r).dialogue,"safe mid-round exit");
    tap(r,B);
    for(unsigned round=0;round<2u;round++){
        Story ready=state(r);
        require(r,ready.battle==BATTLE_MENU&&ready.battle_progress==round,
                "new ring round with original two-round rules");
        /* The first simulated tick starts the round, B jabs on tick two.
           L lands after the jab, keeping both feet still and in range. */
        press(r,A,1,0);
        unsigned prior=0,link_seen=0,flips=0,longest=0,last=0;
        Sample start=sample(r->core,&r->symbols),prev=start;
        for(unsigned i=0;i<100u;i++){
            unsigned phase=i%STORY_BATTLE_BEAT;
            unsigned keys=phase==1u?B:phase==8u?L:0u;
            if(keys!=prior)input(r,keys);
            prior=keys;
            frames(r,1);
            Sample now=sample(r->core,&r->symbols);
            if((now.display^prev.display)&0x10u){
                unsigned gap=now.video-last;
                if(flips&&gap>longest)longest=gap;
                last=now.video;flips++;
            }
            prev=now;
            Story active=now.game;
            require(r,active.cult_enemy==STORY_SPAR_PARTNER&&active.battle_focus,
                    "coach remains in a friendly bout");
            if(brawl_impact_kind(active.battle_impact)==BRAWL_LINK_HIT)link_seen=1;
            if(round==0&&i==22u)picture(r,"spar-bout");
            if(active.battle_progress==round+1u)break;
        }
        unsigned elapsed=prev.video-start.video;
        require(r,elapsed&&flips>1&&combat_clock_matches(start,prev),"active ring round clock");
        printf("Park ring contact round %u: %u frames, %u displayed pages, %.3f pages/s, "
               "longest complete gap %u\n",round+1u,elapsed,flips,flips/(elapsed*r->seconds_per_frame),longest);
        input(r,0); frames(r,40);
        require(r,state(r).battle_progress==round+1u&&link_seen,
                "real jab and follow-up contacts win the round");
    }
    require(r,state(r).battle==BATTLE_SPAR_RESULT,"display friendly two-round result");
    picture(r,"spar-result");
    tap(r,A); frames(r,150);
    Story returned=state(r);
    require(r,!returned.battle&&!returned.dialogue&&returned.x==street.x&&returned.y==street.y&&
              returned.flags==street.flags&&returned.cult_stage==street.cult_stage&&
              returned.cult_pre_wins==street.cult_pre_wins&&returned.cult_post_wins==street.cult_post_wins&&
              returned.bad_mask==street.bad_mask&&returned.rescue_stage==street.rescue_stage&&
              returned.neighborhood_target==street.neighborhood_target&&returned.interior_done==street.interior_done,
              "return to check-in with original campaign and rescue progress");
    park_spar_read_slot(r,street.slot,after);
    require(r,!memcmp(before,after,sizeof before),"all 31 main save bytes identical");
    picture(r,"spar-return");
    park_coach_drill(r);
    r->record_audio=0;
    Story finished=state(r);
    park_spar_read_slot(r,street.slot,after);
    require(r,!memcmp(before,after,sizeof before)&&finished.x==street.x&&finished.y==street.y&&
              finished.cult_pre_wins==street.cult_pre_wins&&finished.cult_post_wins==street.cult_post_wins&&
              finished.neighborhood_target==street.neighborhood_target&&finished.interior_done==street.interior_done&&
              finished.rescue_stage==street.rescue_stage&&finished.bad_mask==street.bad_mask,
              "drill leaves main save, campaign and rescue progress intact");
    printf("PASS park spar, seed %u, check-in %u,%u, %u walked tiles, "
           "START exit, two linked rounds won, separate coach drill completed, 31 identical main save bytes, "
           "unchanged story and win masks, zero input drops or emulator errors\n",
           r->seed,street.x,street.y,r->moves);
}
