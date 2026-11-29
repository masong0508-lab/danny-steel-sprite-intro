#include "story.h"
#include "frame_runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { A=1, B=2, SELECT=4, START=8, RIGHT=16, LEFT=32, UP=64, DOWN=128 };
static void tap(Story *s,unsigned key){story_tick(s,0);story_tick(s,(uint16_t)key);story_tick(s,0);}
static Story ready(void){
 Story s;story_new_seeded(&s,0,8u);tap(&s,B);tap(&s,SELECT);
 assert(!s.dialogue&&s.view&&s.x==20u&&s.y==11u&&s.facing==0u);
 return s;
}
int main(void){
 Story s=ready();story_tick(&s,DOWN);assert(s.x==19u&&s.cooldown);
 unsigned x=s.x,y=s.y;story_tick(&s,RIGHT);
 assert(s.facing==1u&&s.x==x&&s.y==y);
 for(unsigned i=0;i<12u;i++)story_tick(&s,RIGHT);
 assert(s.facing==1u&&s.x==x&&s.y==y);
 story_tick(&s,0);story_tick(&s,LEFT);assert(s.facing==0u);
 story_tick(&s,0);story_tick(&s,LEFT|RIGHT|UP);
 assert(s.facing==0u&&s.x==x&&s.y==y);
 story_tick(&s,0);story_tick(&s,START);assert(s.paused);
 story_tick(&s,RIGHT);assert(s.facing==0u&&s.x==x&&s.y==y);
 /* A slow renderer must preserve consecutive sampled edges and their order. */
 Story expected=ready(),queued=expected;
 static const uint16_t keys[]={DOWN,RIGHT,RIGHT,0,LEFT,0,RIGHT,0,LEFT,0};
 frame_runtime_init();frame_runtime_start(0u);
 for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);i++){
  story_tick(&expected,keys[i]);frame_runtime_capture(keys[i]);
 }
 uint16_t key;while(frame_runtime_next(&key))story_tick(&queued,key);
 assert(!memcmp(&expected,&queued,sizeof queued)&&!frame_runtime_dropped);
 assert(queued.facing==0u&&queued.x==19u&&queued.y==11u);
 puts("Immediate first-person turn edges survive step cooldown, holds, opposing keys, pause and queued rendering");
 return 0;
}
