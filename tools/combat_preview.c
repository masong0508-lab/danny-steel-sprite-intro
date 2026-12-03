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
 story_new(&s,0);s.dialogue=0;s.cinema=CINE_NONE;s.battle=BATTLE_MENU;
 s.x=2;s.y=7;s.prev_x=2;s.prev_y=7;s.facing=0;
 s.battle_focus=4;s.cult_enemy=0;s.battle_choice=0;story_brawl_reset_round(&s);
 run(0,60);run(1,1);run(0,1);run(2,1);run(0,12);
 assert(s.battle_damage==1u);
 run(128u|16u,8u);run(128u,1u);run(0,60u);
 assert(story_brawl_x(&s)==44&&story_brawl_z(&s)==BRAWL_FAR);
 run(32u,8u);run(0,1u);assert(story_brawl_x(&s)==0);
 run(128u|32u,8u);run(0,1u);assert(story_brawl_x(&s)==-44);
 run(16u,8u);run(0,1u);assert(story_brawl_x(&s)==0);
 /* Stay outside reach until the next opening, then demonstrate real
    repeated close-range hits with retreat between enemy attacks. */
 unsigned previous=0;
 for(unsigned i=0;i<1200u&&s.battle_progress==0u;i++){
  unsigned phase=story_brawl_phase(&s),key=0;
  if(phase<=2u&&s.battle_range)key=64u;
  else if(phase>=5u&&phase<=6u&&!s.battle_range&&!s.battle_punch&&!(previous&2u))key=2u;
  else if(phase>=15u)key=128u;
  run(key,1u);previous=key;
  if(!s.battle||s.battle_focus==0u)break;
 }
 assert(s.battle==BATTLE_MENU&&s.battle_progress==1u);
 run(0,60u);
 run(1,1u);run(0,1u);run(512u,1u);run(0,12u);
 assert(s.battle_damage==1u);
 run(128u,8u);run(0,60u);
 fprintf(stderr,"Host preview: %u native frames, actual combat logic and renderer, nominal 30 fps; one round won\n",images);
 return 0;
}
