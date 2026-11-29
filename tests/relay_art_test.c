#include "relay_driver.h"
#include "hd_canvas.h"
#include "story_draw.h"
#include <stdio.h>
static struct {uint8_t pre[16],p[HD_BYTES],post[16];} hd;
static struct {uint8_t pre[16],p[120*80],post[16];} small;
static uint8_t before[HD_BYTES];
static void guard(void){
 for(unsigned i=0;i<16;i++)assert(hd.pre[i]==0xae&&hd.post[i]==0xae&&small.pre[i]==0xae&&small.post[i]==0xae);
 for(unsigned i=0;i<HD_BYTES;i++)assert(hd.p[i]<64u);
}
static void rooms(void){
 for(unsigned id=0;id<=10;id+=10){
  Story s;story_new(&s,0);in_press(&s,IN_B);s.flags=STORY_ALL;in_open(&s,id);
  hd_interior_draw(before,&s,10);
  s.relay_state=8u+(id?32:0);hd_interior_draw(hd.p,&s,10);
  assert(memcmp(before,hd.p,HD_W*140)!=0);
  s.relay_state^=32u;hd_interior_draw(hd.p,&s,10);assert(!memcmp(before,hd.p,HD_BYTES));guard();
 }
}
static void guides(void){
 Story s;story_new(&s,0);in_press(&s,IN_B);s.flags=STORY_ALL;
 in_press(&s,IN_START);in_press(&s,IN_A);
 for(unsigned row=0;row<6;row++){
  assert(story_track_selected(&s)==row);
  memset(hd.p,HD_INK,HD_BYTES);hd_game_overlay(hd.p,&s);
  memset(before,HD_ROAD_COOL,sizeof before);
  int y=48+11*(int)row;
  hd_text(before,25,y,story_track_name(row),HD_PAPER,1,0);
  for(int yy=y;yy<y+7;yy++)
   assert(!memcmp(&before[yy*240+25],&hd.p[yy*240+25],88));
  story_draw(&s,0,small.p);
  int top=24+7*(int)row,ink=0,footer=0;
  for(int yy=top;yy<top+5;yy++)for(int x=9;x<8+4*(int)strlen(story_track_name(row));x++)
   ink+=small.p[yy*120+x]==20;
  for(int yy=68;yy<73;yy++)for(int x=7;x<113;x++)footer+=small.p[yy*120+x]==18;
  assert(ink>48&&footer>80);
  for(unsigned i=0;i<sizeof small.p;i++)assert(small.p[i]<32u);
  in_press(&s,IN_DOWN);guard();
 }
}
static void scenes(void){
 uint32_t listens[4];
 for(unsigned choice=0;choice<4;choice++){
  Story s;story_new(&s,0);in_press(&s,IN_B);s.flags=STORY_ALL;s.song_steps=4;
  s.interior_done=0x3fff;s.neighborhood_target=19;
  for(unsigned phase=1;phase<9;phase++){
   s.relay_state=phase|(phase>=4&&(choice&1)?16:0)|(phase>=5&&(choice&2)?32:0);
   relay_walk(&s);in_press(&s,IN_A);assert(s.activity==STORY_ACT_RELAY);
   if(phase==3&&(choice&1))in_press(&s,IN_RIGHT);
   in_press(&s,IN_A);assert(s.dialogue==255);in_press(&s,IN_A);
   s.studio_cursor=0;Story snapshot=s;hd_relay_draw(before,&s,8);
   assert(!memcmp(&s,&snapshot,sizeof s));
   for(unsigned i=0;i<40;i++)story_tick(&s,0);
   snapshot=s;
   hd_relay_draw(hd.p,&s,8);
   assert(!memcmp(&s,&snapshot,sizeof s));
   if(phase==1||phase==3||phase==6||phase==8)assert(memcmp(hd.p,before,240u*122u));
   if(phase==6){
    uint32_t hash=2166136261u;
    for(unsigned i=0;i<240u*122u;i++)hash=(hash^hd.p[i])*16777619u;
    for(unsigned i=0;i<choice;i++)assert(hash!=listens[i]);
    listens[choice]=hash;
   }
   hd_game_overlay(hd.p,&s);guard();
   in_press(&s,IN_B);
  }
 }
}
int main(void){
 memset(&hd,0xae,sizeof hd);memset(&small,0xae,sizeof small);
 story_draw_init();rooms();guides();scenes();
 puts("Selected room props, native and fallback guide rows, caption-cued animation, four listening frames and palette guards OK");
}
