#include "story.h"
#include <assert.h>
#include <stdio.h>

enum { A=1,B=2,RIGHT=16,DOWN=128,NOTES=256 };
static void tap(Story *s,unsigned key){story_tick(s,0);story_tick(s,(uint16_t)key);story_tick(s,0);}
static Story cafe(unsigned reflection){
 Story s;story_new_seeded(&s,0,0u);tap(&s,B);s.flags=STORY_ALL;
 s.life_stage=reflection?STORY_LIFE_LAST_WORK:STORY_LIFE_FOLLOWUP_WAIT;s.day_number=2;
 if(reflection)s.flags|=STORY_CHAIR_AGREED;
 s.x=s.prev_x=8;s.y=s.prev_y=12;s.facing=3;s.cooldown=0;
 assert(!story_solid(8,13));tap(&s,A);assert(story_chair_menu_title(&s));return s;
}
static void no_held_step(Story *s,unsigned close){
 unsigned x=s->x,y=s->y;story_tick(s,(uint16_t)(close|DOWN));
 assert(!s->dialogue&&!s->activity);
 for(unsigned i=0;i<12u;i++)story_tick(s,DOWN);
 assert(s->x==x&&s->y==y);
 /* A fresh direction is responsive even while the old direction is held. */
 s->view=1;unsigned face=s->facing;story_tick(s,DOWN|RIGHT);
 assert(s->facing==((face+1u)&3u)&&s->x==x&&s->y==y);
 story_tick(s,0);s->view=0;
 for(unsigned i=0;i<6u;i++)story_tick(s,0);
 story_tick(s,DOWN);assert(s->x==x&&s->y==y+1u);
}
int main(void){
 for(unsigned reflection=0;reflection<2u;reflection++){
  Story s=cafe(reflection);no_held_step(&s,B);
 }
 Story plan=cafe(0);tap(&plan,A);assert(plan.activity==STORY_ACT_CHAIR_PLAN);
 no_held_step(&plan,A|B);
 Story notes=cafe(0);tap(&notes,B);tap(&notes,NOTES);assert(notes.dialogue);
 no_held_step(&notes,B);
 Story speech=cafe(0);tap(&speech,A);tap(&speech,A);assert(speech.dialogue);
 int count;story_pages(&speech,&count);
 while(speech.page+1u<(unsigned)count)tap(&speech,A);
 no_held_step(&speech,A);
 puts("Chapter dismissal consumes held directions until release while fresh directions remain responsive");
 return 0;
}
