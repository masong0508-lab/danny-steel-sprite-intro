#pragma once
#include "interior_driver.h"

/* Follow the live transformed objective, observing the real movement cooldown. */
static inline unsigned relay_walk(Story *s){
 unsigned moves=0;int d,n;
 while(1){
  assert(story_route(s,&d,&n));
  if(!n)return moves;
  assert((unsigned)d<4 && moves<STORY_W*STORY_H);
  unsigned x=s->x,y=s->y;
  in_move(s,(unsigned)d);
  assert(s->x!=x||s->y!=y);moves++;
 }
}
static inline void relay_track(Story *s,unsigned index){
 in_press(s,IN_START);in_press(s,IN_A);
 for(unsigned i=0;i<index;i++)in_press(s,IN_DOWN);
 in_press(s,IN_A);assert(!s->paused);
}
static inline void relay_finish_pages(Story *s){
 assert(s->dialogue);
 for(unsigned i=0;i<32u&&s->dialogue;i++)in_press(s,IN_A);
 assert(!s->dialogue);
}
static inline void relay_workshop(Story *s,unsigned id){
 assert(story_interior_id(s)==(int)id);
 in_seek(s,'C');in_press(s,IN_A);assert(s->page==IN_BRIEF);in_press(s,IN_A);
 in_seek(s,'>');in_press(s,IN_A);
 for(unsigned step=0;step<3u;step++){
  in_seek(s,(char)('1'+step));in_press(s,IN_A);
  in_solve(s,id,step);in_press(s,IN_A);
 }
 in_seek(s,'<');in_press(s,IN_A);
 in_seek(s,'D');in_press(s,IN_A);
 assert(!s->activity&&(s->interior_done&(1u<<id)));
}
