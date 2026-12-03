/* Deterministic host preview of the production game renderer and combat
   state updates. Not a GBA performance measurement or emulator recording.
   RGB24 stream, 240x160, nominal 30 frames/s (two simulation ticks/frame). */
#include "hd_canvas.h"
#include "story_draw.h"
#include "story_brawl.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static Story s;
static unsigned tick,images;
static uint8_t frame[HD_BYTES],rgb[HD_BYTES*3];
static void run(unsigned key,unsigned count){
 while(count--){
  story_tick(&s,(uint16_t)key);
  if(!(tick++&1u)){
   hd_battle_draw(frame,&s,tick);
   for(unsigned i=0;i<HD_BYTES;i++){
    unsigned c=frame[i];assert(c<64u);
    unsigned v=c<32u?story_palette[c]:hd_extra_palette[c-32u];
    rgb[i*3]=(uint8_t)((v&31u)*255u/31u);
    rgb[i*3+1]=(uint8_t)(((v>>5)&31u)*255u/31u);
    rgb[i*3+2]=(uint8_t)(((v>>10)&31u)*255u/31u);
   }
   if(fwrite(rgb,1,sizeof rgb,stdout)!=sizeof rgb)exit(1);
   images++;
  }
 }
}
int main(void){
 enum { A=1,B=2,RIGHT=16,LEFT=32,UP=64,DOWN=128,L=512 };
 story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;
 s.x=2;s.y=7;s.prev_x=2;s.prev_y=7;s.facing=0;
 run(A,1);assert(s.battle==BATTLE_DODGE&&s.cult_enemy==0);
 run(B,1);run(0,4);
 assert(s.battle_damage==1u&&story_brawl_can_link(&s));
 run(L,1);run(0,8);
 assert(s.battle_damage==2u);
 run(DOWN|RIGHT,8);run(0,1);
 assert(story_brawl_x(&s)==BRAWL_SIDE&&story_brawl_z(&s)==BRAWL_FAR);
 run(LEFT,16);run(0,1);
 assert(story_brawl_x(&s)==-BRAWL_SIDE);
 run(UP|RIGHT,8);run(0,1);
 assert(story_brawl_x(&s)==0&&story_brawl_z(&s)==BRAWL_CLOSE);
 /* Mix jabs and linked kicks against the visible stance. Start the next
    sequence during recovery on the same uninterrupted second round. */
 unsigned previous=0;
 for(unsigned i=0;i<240u&&s.battle==BATTLE_DODGE;i++){
  unsigned key=0;
  if(story_brawl_can_link(&s)&&!(previous&L))key=L;
  else if(story_brawl_attack_ticks(&s)<=3u&&!s.battle_buffered_attack&&!(previous&B))key=B;
  if(s.battle_range||s.battle_depth_ticks)key|=UP;
  run(key,1);previous=key;
 }
 assert(s.battle==BATTLE_STREET_FINISH&&s.battle_progress==2u&&s.cult_pre_wins==1u);
 run(0,BRAWL_IMPACT_TICKS-1u);
 fprintf(stderr,"Host preview: %u native frames, continuous two-round win, nominal 30 fps\n",images);
 return 0;
}
