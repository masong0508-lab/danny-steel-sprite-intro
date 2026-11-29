#include "relay_driver.h"
#include "interior_save.h"
#include "neighborhood_save.h"
#include "studio.h"
#include <stdio.h>

static const char *const first[]={"MAKE A COPY","COLLECT","COPY MASTER","MY NAME","LAUNDRY","SET IT DOWN","PLAY","FILE RECEIPT","LISTEN"};
static const char *const second[]={"LATER","LATER","EDIT MORE","OUR STREET","PARK","LATER","LATER","LATER","LEAVE"};

static void open_menu(Story *s,unsigned phase){
 in_press(s,IN_A);
 assert(s->activity==STORY_ACT_RELAY&&story_relay_scene(s)==phase+1);
 assert(!strcmp(story_relay_option(s,0),first[phase])&&!strcmp(story_relay_option(s,1),second[phase]));
}
static void unchanged(const Story *a,const Story *b){
 assert(a->relay_state==b->relay_state&&a->bond==b->bond&&a->spark==b->spark&&a->work==b->work&&a->flags==b->flags);
 assert(a->song_steps==b->song_steps&&a->interior_done==b->interior_done&&a->bad_mask==b->bad_mask);
}
static void cancel_and_hold(Story *s,unsigned key){
 unsigned x=s->x,y=s->y;
 story_tick(s,0);story_tick(s,(uint16_t)(key|IN_UP));
 for(unsigned i=0;i<12;i++)story_tick(s,IN_UP);
 assert(!s->activity&&!s->dialogue&&s->x==x&&s->y==y);
 story_tick(s,0);
}
static void choice(Story *s,unsigned phase,unsigned alternate){
 Story before=*s;
 for(unsigned b=2;b<=3;b++){
  open_menu(s,phase);cancel_and_hold(s,b);unchanged(s,&before);
  open_menu(s,phase);
  if(alternate)in_press(s,IN_RIGHT);
  in_press(s,IN_A);assert(s->dialogue==255&&!s->activity);
  if(phase==2&&(s->bad_mask&STORY_BAD_MUSIC)){
   int pages;const StoryPage *text=story_pages(s,&pages);assert(pages&&strstr(text[0].line1,"early take is gone"));
  }
  int count;story_pages(s,&count);assert(count>=2);
  for(int i=1;i<count;i++)in_press(s,IN_A);
  unchanged(s,&before);cancel_and_hold(s,b);unchanged(s,&before);
 }
 if(phase!=3&&phase!=4){
  open_menu(s,phase);in_press(s,IN_RIGHT);in_press(s,IN_A);
  if(phase==2){assert(s->activity==STORY_ACT_STUDIO);in_press(s,IN_B);}
  assert(!s->activity&&!s->dialogue);unchanged(s,&before);
 }
 open_menu(s,phase);
 if(alternate)in_press(s,IN_RIGHT);
 in_press(s,IN_A);
 assert(story_relay_listening(s)==(phase==6||phase==8));
 if(phase==6||phase==8)assert(story_master_showcase(s));
 relay_finish_pages(s);
 assert(story_relay_phase(s)==(phase<8?phase+1:8));
 if(phase==8)unchanged(s,&before);
}
static void campaign(unsigned street,unsigned park,int fresh){
 Story s;story_new(&s,1);in_press(&s,IN_B);
 assert(!story_relay_available(&s)&&!story_track_available(&s,5));
 if(fresh){
  for(unsigned step=0;step<3;step++){
   assert(!story_relay_available(&s));relay_walk(&s);
   in_press(&s,IN_A);relay_finish_pages(&s);
  }
  assert(s.flags==STORY_ALL);
 }else s.flags=STORY_ALL;
 s.bad_mask=fresh?0:STORY_BAD_MUSIC;
 s.rescue_stage=fresh?STORY_RESCUE_NONE:STORY_RESCUE_SAVED;
 if(!fresh){s.song_steps=4;s.interior_done=0x3fff;s.flags|=STORY_MUSIC;}
 relay_track(&s,5);assert(s.neighborhood_target==19);
 unsigned moves=0;
 for(unsigned phase=0;phase<=8;phase++){
  moves+=relay_walk(&s);
  if(fresh&&(phase==1||phase==3||phase==4||phase==5)){
   in_press(&s,IN_A);
   relay_workshop(&s,phase==1?3:phase==3?7:phase==4?4:park?10:0);
  }
  if(fresh&&phase==2){
   unsigned old=studio_patch()->notes[0];
   for(unsigned take=0;take<4;take++){
    in_press(&s,IN_A);assert(s.activity==STORY_ACT_STUDIO);
    if(!take){in_press(&s,IN_R);in_press(&s,IN_UP);assert(studio_patch()->notes[0]!=old);}
    in_press(&s,IN_START);relay_finish_pages(&s);assert(s.song_steps==take+1);
   }
  }
  if(phase==7){s.bond=street?5:3;s.spark=park?5:1;}
  choice(&s,phase,phase==3?street:phase==4?park:0);
  unsigned expected=(phase==8?8:phase+1)|(phase>=3&&street?16:0)|(phase>=4&&park?32:0);
  assert(s.relay_state==expected);
  uint8_t saved[8],guide[10];interior_save_encode(&s,saved);neighborhood_save_encode(&s,guide);
  s.relay_state=0;s.interior_done=0;s.neighborhood_target=0;
  assert(interior_save_decode(&s,saved)&&neighborhood_save_decode(&s,guide));
  assert(s.relay_state==expected&&story_relay_tracking(&s));
  if(phase>=7)assert(s.bond==(street?5:4)&&s.spark==(park?5:2));
 }
 assert(story_relay_on_shelf(&s,park?10:0)&&!story_relay_on_shelf(&s,park?0:10));
 assert(!(s.flags&STORY_ART)&&!s.ended&&moves>=35);
 assert(s.bad_mask==(fresh?0:STORY_BAD_MUSIC));
 relay_track(&s,3);assert(!story_relay_tracking(&s));
 in_press(&s,IN_A);assert(s.activity!=STORY_ACT_RELAY);
}

static void routes_and_priority(void){
 static const int places[][2]={{13,8},{21,3},{19,7},{13,8},{2,5},{2,2},{2,2},{13,8},{2,2}};
 for(unsigned seed=0;seed<192;seed++){
  Story s;story_new_seeded(&s,0,seed);in_press(&s,IN_B);s.flags=STORY_ALL;s.neighborhood_target=19;
  for(unsigned phase=0;phase<=8;phase++)for(unsigned park=0;park<2;park++){
   s.relay_state=phase|(phase>=5&&park?32:0);
   int x,y,gx,gy,d,n;const char *label;
   x=places[phase][0];y=places[phase][1];
   if(park&&(phase==5||phase==6||phase==8))y=12;
   story_world_place(&x,&y);
   assert(story_goal(&s,&gx,&gy,&label)&&gx==x&&gy==y);
   assert(story_route(&s,&d,&n)&&n>=0);
   relay_walk(&s);
   in_press(&s,IN_A);
   if(phase==2){assert(s.activity==STORY_ACT_STUDIO);in_press(&s,IN_B);}
   else if(phase==1||phase==3||phase==4||phase==5){
    assert(story_interior_id(&s)==(phase==1?3:phase==3?7:phase==4?4:park?10:0));in_press(&s,IN_B);
   }else{assert(s.activity==STORY_ACT_RELAY);in_press(&s,IN_B);}
   if(seed)continue;
   static const char *const urgent[]={"WITNESS","TERMINAL","SAVE MARA","PHONE"};
   for(unsigned stage=STORY_RESCUE_MISSING;stage<=STORY_RESCUE_LOST;stage++){
    if(stage==STORY_RESCUE_SAVED)continue;
    s.rescue_stage=stage;
    unsigned i=stage==STORY_RESCUE_LOST?3:stage-STORY_RESCUE_MISSING;
    assert(!story_relay_tracking(&s)&&story_goal(&s,&gx,&gy,&label)&&!strcmp(label,urgent[i]));
   }
   s.rescue_stage=STORY_RESCUE_SAVED;
   for(unsigned visit=0;visit<2;visit++){
    s.life_stage=visit?STORY_LIFE_FINAL_CLINIC:STORY_LIFE_CLINIC;
    assert(!story_relay_tracking(&s)&&story_goal(&s,&gx,&gy,&label)&&!strcmp(label,"CLINIC"));
   }
   s.life_stage=STORY_LIFE_NONE;
  }
 }
}
static void unfinished_endings(void){
 for(unsigned end=STORY_END_GOOD;end<=STORY_END_BAD;end++){
  Story s;story_new(&s,0);in_press(&s,IN_B);s.relay_state=0x35;s.neighborhood_target=19;
  s.flags=end==STORY_END_GOOD?STORY_FULL:STORY_ALL;
  if(end==STORY_END_BAD){
   s.bad_mask=15;s.rescue_stage=STORY_RESCUE_AFTERSHOCK;story_tick(&s,0);
  }else{
   s.x=s.prev_x=19;s.y=s.prev_y=4;s.facing=1;
   in_press(&s,IN_A);relay_finish_pages(&s);assert(s.choosing);
   in_press(&s,IN_A);
   if(end==STORY_END_NEUTRAL){
    relay_finish_pages(&s);
    for(unsigned visit=0;visit<2;visit++){
     s.day_frame=STORY_DAY_FRAMES-1;story_tick(&s,0);relay_finish_pages(&s);
     s.x=s.prev_x=15;s.y=s.prev_y=5;s.facing=0;
     in_press(&s,IN_A);relay_finish_pages(&s);
    }
    s.x=s.prev_x=14;s.y=s.prev_y=7;s.facing=3;in_press(&s,IN_A);
    assert(s.life_stage==STORY_LIFE_FINALE);
   }
  }
  for(unsigned i=0;i<STORY_GOOD_FINAL_FRAMES+10u&&(!s.ended||!s.dialogue);i++)story_tick(&s,0);
  assert(s.ended&&s.ending==end&&s.relay_state==0x35);
 }
}
static void street_controls(void){
 Story s;story_new(&s,0);in_press(&s,IN_B);s.flags=STORY_ALL;relay_track(&s,5);relay_walk(&s);
 in_press(&s,IN_B);assert(story_interior_id(&s)==7);in_press(&s,IN_B);
 s.neighborhood_seen=1u<<7;in_press(&s,IN_R);assert(s.dialogue&&s.dialogue!=255);in_press(&s,IN_B);
 s.relay_state=2;relay_walk(&s);
 /* Face the actual desk before making the ordinary, optional B risk choice. */
 int gx,gy;const char *label;assert(story_goal(&s,&gx,&gy,&label));
 for(unsigned d=0;d<4;d++)if(s.x+in_dx[d]==gx&&s.y+in_dy[d]==gy)s.facing=d;
 in_press(&s,IN_B);assert(s.risk_menu=='M');in_press(&s,IN_B);
 assert(!s.risk_menu&&!s.bad_mask&&s.relay_state==2);
}
static void clock_due(void){
 Story s;story_new(&s,0);in_press(&s,IN_B);s.flags=STORY_ALL;relay_track(&s,5);relay_walk(&s);
 s.life_stage=STORY_LIFE_WAIT;s.day_number=1;s.day_frame=STORY_DAY_FRAMES-10;
 open_menu(&s,0);in_press(&s,IN_A);
 for(unsigned i=0;i<12;i++)story_tick(&s,0);
 assert(s.day_number==2&&s.dialogue==255);
 int count;story_pages(&s,&count);for(int i=0;i<count;i++)in_press(&s,IN_A);
 assert(s.life_stage==STORY_LIFE_CLINIC&&s.dialogue&&s.dialogue!=255&&story_relay_phase(&s)==1);
}
int main(void){
 for(unsigned street=0;street<2;street++)for(unsigned park=0;park<2;park++)campaign(street,park,!street&&!park);
 routes_and_priority();clock_due();unfinished_endings();street_controls();
 puts("Lending Shelf: four outcomes, real travel, twelve workshop rounds, four saved editor takes, cancellations, receipts, replays and 192 worlds OK");
}
