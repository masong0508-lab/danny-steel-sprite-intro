#include "story.h"
#include "story_save.h"
#include "story_draw.h"
#include "hd_canvas.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { A=1, B=2, RIGHT=16, LEFT=32, UP=64, DOWN=128, NOTES=256 };
/* Inspect the actual v5 record as well as the player-facing scenes. */
enum { AGREED=32, OUTSIDE=64, PREPARED=128 };
static void tap(Story *s,unsigned key){
    story_tick(s,0);story_tick(s,(uint16_t)key);story_tick(s,0);
}
static void dismiss(Story *s){
    for(unsigned i=0;i<40u && s->dialogue;i++)tap(s,A);
    assert(!s->dialogue);
}
static int has_text(const Story *s,const char *needle){
    int n;const StoryPage *p=story_pages(s,&n);
    for(int i=0;i<n;i++)
        if(strstr(p[i].line1,needle)||strstr(p[i].line2,needle))return 1;
    return 0;
}
static int has_speaker(const Story *s,const char *name){
    int n;const StoryPage *p=story_pages(s,&n);
    for(int i=0;i<n;i++)if(!strcmp(p[i].speaker,name))return 1;
    return 0;
}
static void stand(Story *s,int x,int y,unsigned face){
    story_world_place(&x,&y);assert(!story_solid(x,y));
    s->x=s->prev_x=(uint8_t)x;s->y=s->prev_y=(uint8_t)y;
    s->facing=(uint8_t)story_world_facing(face);s->cooldown=0;
}
static unsigned route(Story *s){
    static const unsigned key[]={RIGHT,DOWN,LEFT,UP};
    for(unsigned i=0;i<STORY_W*STORY_H;i++){
        int d,n;assert(story_route(s,&d,&n));if(!n)return i;
        assert(d>=0 && d<4);tap(s,key[d]);
        while(s->cooldown)story_tick(s,0);
    }
    assert(0);return 0;
}
static void first_visit(Story *s,unsigned seed,unsigned day){
    story_new_seeded(s,seed&1u,seed);dismiss(s);
    s->flags=STORY_ALL;s->life_stage=STORY_LIFE_CLINIC;s->day_number=(uint8_t)day;
    stand(s,15,5,0);tap(s,A);assert(s->cinema==CINE_CLINIC);
    dismiss(s);assert(s->life_stage==(day==2u?STORY_LIFE_FOLLOWUP_WAIT:STORY_LIFE_FINAL_CLINIC));
}
static void roundtrip(Story *s,unsigned seed){
    uint8_t raw[STORY_SAVE_BYTES],b[STORY_SAVE_BYTES];
    story_save_encode(s,raw);assert(story_save_decode(raw,b));
    unsigned flags=s->flags;
    story_resume_seeded(s,s->slot,b[5],b[6],b[7],b[8],b[9],b[10],b[11],seed);
    assert(s->flags==flags && story_world_seed()==seed);
    s->life_stage=b[15];s->day_number=b[16];dismiss(s);
}
static unsigned card_hash(const uint8_t *p,int width,int y,int rows){
    unsigned hash=2166136261u;
    for(int i=y*width;i<(y+rows)*width;i++)hash=(hash^p[i])*16777619u;
    return hash;
}
static void check_menu(const Story *s,const char *left,const char *right){
    assert(story_chair_menu_title(s) && !strcmp(story_chair_menu_option(s,0),left));
    assert(!strcmp(story_chair_menu_option(s,1),right));
    static struct {uint8_t before[16],p[HD_BYTES],after[16];} hd;
    static struct {uint8_t before[16],p[120*80],after[16];} small;
    unsigned prior_hd=0,prior_small=0;
    Story preview=*s;
    for(unsigned option=0;option<2;option++){
        preview.activity_choice=(uint8_t)option;
        memset(&hd,0xda,sizeof(hd));memset(hd.p,HD_ROAD,sizeof(hd.p));
        memset(&small,0xda,sizeof(small));
        hd_game_overlay(hd.p,&preview);story_draw(&preview,50,small.p);
        for(unsigned i=0;i<16;i++){
            assert(hd.before[i]==0xda && hd.after[i]==0xda);
            assert(small.before[i]==0xda && small.after[i]==0xda);
        }
        for(unsigned i=0;i<sizeof(hd.p);i++)assert(hd.p[i]<64);
        for(unsigned i=0;i<sizeof(small.p);i++)assert(small.p[i]<32);
        unsigned hh=card_hash(hd.p,HD_W,121,16),sh=card_hash(small.p,120,61,10);
        if(option)assert(hh!=prior_hd && sh!=prior_small);
        prior_hd=hh;prior_small=sh;
    }
}
static void choose(Story *s,unsigned outside){
    unsigned flags=s->flags,energy=s->energy,bond=s->bond;
    tap(s,A);assert(s->activity && !s->dialogue);
    check_menu(s,"MAKE PLAN","CAFE TIME");
    tap(s,A);assert(s->activity && !s->dialogue);
    check_menu(s,"TAKE NOTES","WAIT OUTSIDE");
    tap(s,RIGHT);tap(s,A|B);assert(!s->activity && s->flags==flags);
    assert(s->energy==energy && s->bond==bond);
    tap(s,A);tap(s,A);if(outside)tap(s,RIGHT);tap(s,A);
    assert(s->flags==(flags|AGREED|(outside?OUTSIDE:0u)));
    assert(has_text(s,outside?"umbrella":"notes"));dismiss(s);
}
static void check_notes(Story *s,unsigned outside,const char *place){
    tap(s,NOTES);
    assert(has_text(s,outside?"Mara will wait outside.":"Mara will take notes."));
    assert(has_text(s,place));dismiss(s);
}
static void enter_appointment(Story *s){
    for(unsigned i=0;i<10u && s->cinema==CINE_FOLLOWUP;i++)tap(s,A);
    assert(s->cinema==CINE_LAST_CLINIC);
}
static void branch(unsigned seed,unsigned outside){
    Story s;first_visit(&s,seed,2);
    assert(route(&s)>0);
    tap(&s,A);tap(&s,RIGHT);tap(&s,A);
    assert(s.activity=='F');tap(&s,B);
    choose(&s,outside);roundtrip(&s,seed);
    check_notes(&s,outside,"roof");
    assert(route(&s)>0);tap(&s,A);check_menu(&s,"SAY IT ALOUD","USE EASEL");
    tap(&s,RIGHT);tap(&s,A);assert(s.activity=='R');tap(&s,B);
    tap(&s,A);tap(&s,A);assert(s.dialogue && !(s.flags&PREPARED));
    tap(&s,A|B);assert(!s.dialogue && !(s.flags&PREPARED));
    tap(&s,A);tap(&s,A);dismiss(&s);assert(s.flags&PREPARED);
    roundtrip(&s,seed);check_notes(&s,outside,"steps");
    tap(&s,A);assert(s.activity=='R');tap(&s,B);
    s.day_frame=STORY_DAY_FRAMES-1;story_tick(&s,0);
    assert(s.cinema==CINE_NOTICE && has_text(&s,outside?"umbrella":"pencil"));
    dismiss(&s);check_notes(&s,outside,"door");
    assert(route(&s)>0);tap(&s,A);assert(s.cinema==CINE_FOLLOWUP);
    assert(has_text(&s,outside?"umbrella":"pencil"));
    tap(&s,A|B);assert(!s.dialogue && s.life_stage==STORY_LIFE_FINAL_CLINIC);
    tap(&s,A);enter_appointment(&s);
    assert(has_speaker(&s,"MARA")==!outside && has_text(&s,"cancer"));
    assert(has_text(&s,"paint") && has_text(&s,"roof"));dismiss(&s);
    assert(s.life_stage==STORY_LIFE_LAST_WORK);
    stand(&s,8,12,3);tap(&s,A);check_menu(&s,"REFLECT","CAFE TIME");
    assert(strstr(story_chair_menu_title(&s),"AFTER") && strstr(story_chair_menu_hint(&s),"VISIT"));
    tap(&s,RIGHT);tap(&s,A);
    assert(s.dialogue && !has_text(&s,outside?"umbrella":"pencil"));dismiss(&s);
    tap(&s,A);tap(&s,A);assert(has_text(&s,outside?"umbrella":"pencil"));dismiss(&s);
    stand(&s,14,7,3);tap(&s,A);assert(s.life_stage==STORY_LIFE_FINALE);
}
static void neighborhood_notes(void){
    Story s;first_visit(&s,0,2);s.neighborhood_seen=1;
    stand(&s,2,2,0);
    for(unsigned i=0;i<3;i++){
        if(i==1)s.flags|=AGREED;
        if(i==2)s.flags|=PREPARED;
        assert(story_neighborhood_revisit(&s)==0);tap(&s,NOTES);
        assert(s.dialogue && story_neighborhood_panel(&s)==1);dismiss(&s);
    }
    s.rescue_stage=STORY_RESCUE_TRACE;tap(&s,NOTES);
    assert(s.dialogue && story_neighborhood_panel(&s)<0 && !has_text(&s,"Mara will"));
}
/* A player can visit four familiar places after the diagnosis,
   without earning extra work or changing the last painting/ending gate. */
static void final_evening(unsigned seed,unsigned mode){
    Story s;first_visit(&s,seed,3);
    s.flags=STORY_FULL;s.song_steps=mode==2u?STORY_PROJECT_DONE:1u;
    s.art_steps=mode==2u?STORY_PROJECT_DONE:1u;
    if(mode){
        story_hike_restore(s.slot,4u);
        story_city_tour_restore(s.slot,STORY_CITY_TOUR_DONE);
        s.interior_done=(uint16_t)(1u<<7);
    }
    stand(&s,15,5,0);tap(&s,A);assert(s.cinema==CINE_LAST_CLINIC);
    dismiss(&s);assert(s.life_stage==STORY_LIFE_LAST_WORK);
    unsigned flags=s.flags,work=s.work,energy=s.energy,bond=s.bond,
        spark=s.spark,art=s.art_steps,song=s.song_steps,jobs=s.interior_done,
        memories=s.daily_memories;
    static const int places[6][3]={{5,5,2},{11,8,3},{8,12,3},{19,8,3},
                                 {20,11,0},{18,5,0}};
    const char *lines[]={mode?"I climbed the ridge.":"I used this letter",
        mode==2u?"Your master is ready.":mode?"The annex is in order.":"Another form today?",
        mode?"You drew the town?":"You made it back.",
        mode==2u?"MASTER AT REST.":"Some notes are missing.",
        "Back where I started.","Another ride tonight?"};
    static const unsigned cinemas[]={CINE_LETTER,CINE_BORE,CINE_MARA,CINE_MUSIC,
                                    CINE_OPEN,CINE_BUS};
    for(unsigned i=0;i<6u;i++){
        stand(&s,places[i][0],places[i][1],(unsigned)places[i][2]);
        tap(&s,A);
        if(i==3u&&mode==2u){assert(s.activity=='E');tap(&s,A);}
        int n;const StoryPage *pages=story_pages(&s,&n);
        assert(s.dialogue&&n==4&&!strcmp(pages[0].line1,lines[i]));
        assert(s.cinema==cinemas[i]);
        if(i==4u)assert(s.cinema_frame>=CINE_OPEN_SHIFT_TICK&&!s.activity);
        if(i==5u)assert(!s.choosing&&!s.activity);
        dismiss(&s);
        assert(s.life_stage==STORY_LIFE_LAST_WORK&&!s.ended);
        assert(s.flags==flags&&s.work==work&&s.energy==energy&&
               s.bond==bond&&s.spark==spark&&s.art_steps==art&&
               s.song_steps==song&&s.interior_done==jobs&&s.daily_memories==memories);
    }
    s.bad_mask=STORY_BAD_LETTER;stand(&s,8,12,3);tap(&s,A);
    assert(has_text(&s,"trust")&&!has_text(&s,"usual seat"));
    dismiss(&s);s.bad_mask=0;
    s.rescue_stage=STORY_RESCUE_LOST;tap(&s,A);
    assert(!has_speaker(&s,"MARA")&&!has_text(&s,"usual seat"));dismiss(&s);
    s.rescue_stage=STORY_RESCUE_NONE;
    stand(&s,14,7,3);tap(&s,A);assert(s.life_stage==STORY_LIFE_FINALE);
}
int main(void){
    story_draw_init();final_evening(0,0);final_evening(37,1);final_evening(191,2);branch(0,0);branch(191,1);neighborhood_notes();
    Story late;first_visit(&late,8,3);stand(&late,8,12,3);choose(&late,1);
    stand(&late,15,5,0);tap(&late,A);assert(late.cinema==CINE_FOLLOWUP);
    enter_appointment(&late);assert(!has_speaker(&late,"MARA"));
    assert(!has_text(&late,"roof") && !(late.flags&PREPARED));dismiss(&late);
    Story plain;first_visit(&plain,0,3);stand(&plain,15,5,0);tap(&plain,A);
    assert(plain.cinema==CINE_LAST_CLINIC && has_speaker(&plain,"MARA"));dismiss(&plain);
    assert(plain.life_stage==STORY_LIFE_LAST_WORK && plain.flags==STORY_ALL);
    for(unsigned r=STORY_RESCUE_MISSING;r<=STORY_RESCUE_LOST;r++){
        Story s;first_visit(&s,0,2);s.rescue_stage=(uint8_t)r;
        stand(&s,8,12,3);
        if(r==STORY_RESCUE_SAVED){choose(&s,1);continue;}
        tap(&s,A);assert(!s.activity && !has_speaker(&s,"MARA"));dismiss(&s);
        s.flags|=AGREED|OUTSIDE;s.life_stage=STORY_LIFE_FINAL_CLINIC;
        stand(&s,15,5,0);tap(&s,A);
        assert(s.cinema!=CINE_FOLLOWUP && !has_speaker(&s,"MARA"));
        assert(s.life_stage==(r==STORY_RESCUE_LOST?STORY_LIFE_LAST_WORK:STORY_LIFE_FINAL_CLINIC));
    }
    for(unsigned seed=0;seed<STORY_WORLD_LAYOUTS;seed++){
        Story s;story_new_seeded(&s,0,seed);
        s.flags=STORY_ALL;s.life_stage=STORY_LIFE_FOLLOWUP_WAIT;
        for(unsigned i=0;i<3;i++){
            const int dest[3][2]={{8,11},{14,6},{16,5}};
            int x=dest[i][0],y=dest[i][1],gx,gy,d,n;const char *label=0;
            if(i==1)s.flags|=AGREED;
            if(i==2)s.life_stage=STORY_LIFE_FINAL_CLINIC;
            story_world_place(&x,&y);
            assert(story_goal(&s,&gx,&gy,&label) && x==gx && y==gy);
            assert(story_route(&s,&d,&n) && n>=0);
        }
    }
    puts("Spare Chair: two plans, phone/steps/clinic continuity, reflection or cafe time, notes, saves, 192 worlds");
}
