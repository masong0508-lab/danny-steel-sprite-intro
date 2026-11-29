#include "hd_canvas.h"
#include "story_draw.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static struct {uint8_t before[32],pixels[HD_BYTES],after[32];} frame;
static void tap(Story *s,unsigned key){story_tick(s,0);story_tick(s,(uint16_t)key);story_tick(s,0);}
static Story actual_consultation(unsigned outside){
 Story s;story_new_seeded(&s,0,0u);tap(&s,2u);s.flags=STORY_ALL;
 s.life_stage=STORY_LIFE_FOLLOWUP_WAIT;s.day_number=2;
 s.x=s.prev_x=8;s.y=s.prev_y=12;s.facing=3;s.cooldown=0;
 tap(&s,1u);tap(&s,1u);if(outside)tap(&s,16u);tap(&s,1u);
 assert(story_chair_scene(&s));
 while(s.dialogue)tap(&s,1u);
 s.life_stage=STORY_LIFE_FINAL_CLINIC;
 s.x=s.prev_x=15;s.y=s.prev_y=5;s.facing=0;s.cooldown=0;
 tap(&s,1u);assert(s.cinema==CINE_FOLLOWUP);
 while(s.cinema==CINE_FOLLOWUP)tap(&s,1u);
 assert(s.cinema==CINE_LAST_CLINIC&&story_chair_scene(&s));
 return s;
}
static uint32_t paint(Story *s,unsigned scene,unsigned page,unsigned tick,int native){
 s->cinema=(uint8_t)scene;s->page=(uint8_t)page;s->cinema_frame=(uint16_t)tick;
 memset(&frame,0xa5,sizeof frame);
 if(native)hd_cinema_draw(frame.pixels,s,tick);else story_draw(s,(int)tick,frame.pixels);
 uint32_t hash=2166136261u;
 for(unsigned i=0;i<32u;i++)assert(frame.before[i]==0xa5&&frame.after[i]==0xa5);
 unsigned size=native?HD_BYTES:120u*80u;
 for(unsigned i=0;i<size;i++){
  assert(frame.pixels[i]<(native?64u:32u));
  if(native||(i>=8u*120u&&i<68u*120u))hash=(hash^frame.pixels[i])*16777619u;
 }
 return hash;
}
int main(void){
 Story inside;story_new(&inside,0);inside.dialogue=0;
 inside.life_stage=STORY_LIFE_LAST_WORK;inside.scene=STORY_SCENE_NONE;
 inside.flags=STORY_ALL|STORY_CHAIR_AGREED;
 Story outside=inside;outside.flags|=STORY_CHAIR_OUTSIDE;
 Story absent=outside;absent.rescue_stage=STORY_RESCUE_LOST;
 story_draw_init();
 for(int native=0;native<=1;native++)for(unsigned page=0;page<4u;page++){
  uint32_t joined=paint(&inside,CINE_LAST_CLINIC,page,220u,native);
  uint32_t waiting=paint(&outside,CINE_LAST_CLINIC,page,220u,native);
  uint32_t missing=paint(&absent,CINE_LAST_CLINIC,page,220u,native);
  assert(joined!=waiting&&waiting==missing);
  joined=paint(&inside,CINE_FOLLOWUP,page,220u,native);
  waiting=paint(&outside,CINE_FOLLOWUP,page,220u,native);
  missing=paint(&absent,CINE_FOLLOWUP,page,220u,native);
  assert(joined==waiting&&waiting!=missing);
 }
 /* Exercise the actual dialogue-driven framing, not only manual scene IDs. */
 Story spoken[2]={actual_consultation(0u),actual_consultation(1u)};
 for(unsigned branch=0;branch<2u;branch++){
  int count=0,mara=0;const StoryPage *pages=story_pages(&spoken[branch],&count);
  assert(count==4);
  for(int page=0;page<count;page++){
   mara+=!strcmp(pages[page].speaker,"MARA");
   for(int native=0;native<=1;native++)
    assert(paint(&spoken[branch],CINE_LAST_CLINIC,(unsigned)page,220u,native));
  }
  assert(mara==(branch?0:1));
 }
 assert(paint(&spoken[0],CINE_LAST_CLINIC,2u,220u,1)!=
        paint(&spoken[1],CINE_LAST_CLINIC,2u,220u,1));
 puts("Native and fallback companion casts agree with consultation attendance and rescue state");
 return 0;
}
