#include "interior_driver.h"
#include <assert.h>
#include <stdio.h>

enum { A = 1, B = 2, SELECT = 4, START = 8, DOWN = 128, R = 256, L = 512 };
static void tap(Story *s, unsigned key){
    story_tick(s, 0);
    story_tick(s, key);
    story_tick(s, 0);
}

static void enter_from_journal(Story *s){
    tap(s, START);
    tap(s, SELECT);
    assert(s->paused && (s->choice & STORY_NEIGHBORHOOD_JOURNAL));
    tap(s, R);
}

/* Every first evening starts at Potheads. Take a job directly from the
   storefront, then follow ordinary movement and play the three stations. */
static void first_evening_job(unsigned seed){
    Story s;
    story_new_seeded(&s,0,seed);
    tap(&s,B);
    tap(&s,B);
    assert(s.paused && (s.choice & STORY_NEIGHBORHOOD_JOURNAL));
    assert(s.neighborhood_cursor==9u);
    tap(&s,B);
    assert(!s.paused && !s.quit && !s.neighborhood_target);
    tap(&s,B);
    if(seed==0u)story_hike_restore(s.slot,1u);
    tap(&s,A);
    assert(!s.paused && s.neighborhood_target==10u && !s.flags);
    for(int remaining=4;remaining>=0;remaining--){
        int direction=-1,steps=-1;
        assert(story_route(&s,&direction,&steps) && steps==remaining);
        if(steps)in_move(&s,(unsigned)direction);
    }
    assert(!strcmp(story_action_hint(&s),"A WORKSHOP"));
    tap(&s,A);
    assert(story_interior_id(&s)==9);
    in_seek(&s,'>');tap(&s,A);
    for(unsigned step=0;step<3u;step++){
        in_seek(&s,(char)('1'+step));tap(&s,A);
        in_solve(&s,9u,step);tap(&s,A);
    }
    tap(&s,B);
    assert(!s.activity && !s.flags && s.work==2u && s.interior_done==(1u<<9));
    assert(!s.neighborhood_target && !s.neighborhood_seen);
    int x,y;const char *goal;
    assert(story_goal(&s,&x,&y,&goal));
    assert(!strcmp(goal,seed==0u?"MEADOW PATH":"LETTER"));
    story_hike_restore(s.slot,0u);
}

static void walk_to_each_opening_workshop(unsigned seed){
    Story s;story_new_seeded(&s,0,seed);tap(&s,B);
    for(unsigned id=0;id<STORY_NEIGHBORHOOD_COUNT;id++){
        tap(&s,START);tap(&s,SELECT);
        if(id)tap(&s,DOWN);
        assert(s.neighborhood_cursor==id);
        tap(&s,A);
        assert(!s.paused && s.neighborhood_target==id+1u);
        int direction,steps;
        assert(story_route(&s,&direction,&steps) && steps>=0);
        while(steps>0){
            in_move(&s,(unsigned)direction);
            int previous=steps;
            assert(story_route(&s,&direction,&steps) && steps==previous-1);
        }
        assert(!strcmp(story_action_hint(&s),"A WORKSHOP"));
        tap(&s,A);assert(story_interior_id(&s)==(int)id);
        tap(&s,B);assert(!s.activity && !s.neighborhood_seen && !s.flags);
    }
}

int main(void){
    unsigned shortcuts = 0;
    for(unsigned seed = 0; seed < STORY_WORLD_LAYOUTS; seed++){
        first_evening_job(seed);
        walk_to_each_opening_workshop(seed);
        Story s;
        story_new_seeded(&s, 0, seed);
        s.dialogue = s.cinema = 0;
        s.flags = STORY_ALL;
        /* Select the high-numbered cafe-show goal through the field guide.
           Workshop travel must keep this full-width tracked destination. */
        tap(&s, START);
        tap(&s, A);
        for(unsigned n=0; n<STORY_TRACK_SHOW_INDEX; n++)tap(&s, DOWN);
        tap(&s, A);
        assert(!s.paused && s.neighborhood_target==STORY_TRACK_SHOW);
        for(unsigned id = 0; id < STORY_NEIGHBORHOOD_COUNT; id++){
            int x, y;
            assert(story_neighborhood_position(id, &x, &y));
            s.x = s.prev_x = x;
            s.y = s.prev_y = y;
            s.facing = seed % 4;
            s.neighborhood_seen |= 1u << id;
            assert(story_neighborhood_revisit(&s) == (int)id);
            enter_from_journal(&s);
            assert(!s.paused && !s.dialogue && s.activity == STORY_ACT_INTERIOR);
            tap(&s, B);
            assert(!s.activity && s.x == x && s.y == y);
            assert(s.neighborhood_target == STORY_TRACK_SHOW);
            if(story_risk_available(&s)){
                tap(&s, B);
                assert(s.risk_menu && !s.activity);
                tap(&s, B);
            }else{
                tap(&s, B);
                assert(s.activity == STORY_ACT_INTERIOR);
                tap(&s, B);
                ++shortcuts;
            }
            tap(&s, R);
            assert(s.dialogue && !s.activity);
            tap(&s, B);
            unsigned view = s.view;
            tap(&s, L);
            assert(s.view != view);
        }
        /* Letter risk still owns B beside the (relocated) letter. */
        int lx=4, ly=5;
        story_world_place(&lx,&ly);
        static const int dx[4]={1,0,-1,0},dy[4]={0,1,0,-1};
        assert(story_tile(lx,ly)=='L');
        for(unsigned face=0;face<4;face++){
            int x=lx-dx[face],y=ly-dy[face];
            if(!story_solid(x,y)){s.x=x;s.y=y;s.facing=face;break;}
        }
        assert(story_risk_available(&s));
        tap(&s,B);
        assert(s.risk_menu && !s.activity);
        tap(&s,B);
        assert(!s.risk_menu);
        int garden_x, garden_y;
        assert(story_neighborhood_position(8, &garden_x, &garden_y));
        s.x = garden_x;
        s.y = garden_y;
        s.rescue_stage = STORY_RESCUE_MISSING;
        enter_from_journal(&s);
        assert(s.paused && !s.activity);
        tap(&s, START);
        tap(&s, R);
        assert(s.dialogue && !s.activity);
        tap(&s, B);
        s.rescue_stage = STORY_RESCUE_NONE;
        s.life_stage = STORY_LIFE_CLINIC;
        enter_from_journal(&s);
        assert(s.paused && !s.activity);
        tap(&s, START);
        /* After an ordinary clinic visit the cafe menu remains reachable
           with the workshop callbacks already earned. */
        int cafe_x=8,cafe_y=11;
        story_world_place(&cafe_x,&cafe_y);
        assert(story_tile(cafe_x,cafe_y)=='F');
        s.life_stage=STORY_LIFE_FOLLOWUP_WAIT;s.day_number=2;
        s.interior_done=STORY_NEIGHBORHOOD_MASK;
        tap(&s, START);
        tap(&s, A);
        for(unsigned n=0; n<STORY_TRACK_MAIN_INDEX; n++)tap(&s, DOWN);
        tap(&s, A);
        assert(!s.paused && !s.neighborhood_target);
        for(unsigned face=0;face<4;face++){
            int x=cafe_x-dx[face],y=cafe_y-dy[face];
            if(story_solid(x,y))continue;
            s.x=x;s.y=y;s.facing=face;
            if(story_neighborhood_at(&s)<0)break;
        }
        tap(&s,A);
        assert(s.activity==STORY_ACT_CHAIR_CAFE);
        tap(&s,B);
    }
    assert(shortcuts);
    puts("192 first-evening staff jobs, 192 layouts x 14 doors, return tiles, risk, journal, camera, revisits and urgent rescue OK");
}
