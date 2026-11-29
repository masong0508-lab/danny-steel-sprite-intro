#include "hd_canvas.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct {uint8_t before[32],pixels[HD_BYTES],after[32];} frame;
static void press(Story *s,unsigned key){story_tick(s,0);story_tick(s,(uint16_t)key);story_tick(s,0);}
static void approach_clerk(Story *s){
 story_new_seeded(s,0,0u);press(s,2u);s->flags=STORY_HOME;
 const int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
 for(int y=0;y<STORY_H;y++)for(int x=0;x<STORY_W;x++)if(story_tile(x,y)=='C'){
  for(int d=0;d<4;d++)if(!story_solid(x-dx[d],y-dy[d])){
   s->x=s->prev_x=(uint8_t)(x-dx[d]);s->y=s->prev_y=(uint8_t)(y-dy[d]);
   s->facing=(uint8_t)d;press(s,1u);assert(s->cinema==CINE_BORE&&s->dialogue);return;
  }
 }
 assert(0);
}
static unsigned seal(Story *s){
 memset(&frame,0xa5,sizeof frame);hd_cinema_draw(frame.pixels,s,s->cinema_frame);
 for(unsigned i=0;i<32u;i++)assert(frame.before[i]==0xa5&&frame.after[i]==0xa5);
 for(unsigned i=0;i<HD_BYTES;i++)assert(frame.pixels[i]<64u);
 return frame.pixels[89u*HD_W+163u];
}
static void one_stamp_after_caption(unsigned wait){
 Story s;approach_clerk(&s);for(unsigned i=0;i<wait;i++)story_tick(&s,0);
 press(&s,1u);press(&s,1u);assert(s.page==2u);
 assert(seal(&s)!=HD_RED_SHADE);
 for(unsigned i=0;i<96u;i++)story_tick(&s,0);
 assert(seal(&s)==HD_RED_SHADE);
 for(unsigned i=0;i<300u;i++)story_tick(&s,0);
 assert(seal(&s)==HD_RED_SHADE);
 press(&s,2u);assert(!s.dialogue&&s.cinema==CINE_NONE);
}
int main(void){
 one_stamp_after_caption(0u);one_stamp_after_caption(800u);one_stamp_after_caption(65535u);
 puts("BORE approval follows one physical stamp and holds ink for fast, slow and saturated-clock readers");
 return 0;
}
