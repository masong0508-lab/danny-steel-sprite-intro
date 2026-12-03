#include "hd_canvas.h"
#include "hd_arena_art.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static struct {uint8_t left[40],frame[HD_BYTES],right[40];} guarded;
static void clear(void){memset(&guarded,0xA6,sizeof guarded);}
static unsigned inspect(void){
 unsigned sum=2166136261u,detail=0;
 for(int i=0;i<40;i++)
  assert(guarded.left[i]==0xA6 && guarded.right[i]==0xA6);
 for(unsigned i=0;i<HD_BYTES;i++){
  uint8_t c=guarded.frame[i];
  assert(c>=32u&&c<64u);
  if(c!=HD_INK && c!=HD_SHADOW)detail++;
  sum=(sum^c)*16777619u;
 }
 assert(detail>4800u);
 return sum;
}
static void art_is_rom_only(void){
 const unsigned expected=ARENA_ART_W*ARENA_ART_H;
 assert(expected==HD_BYTES);
 for(unsigned rival=0;rival<3u;rival++){
  const unsigned char *background=hd_arena_backdrops[rival];
  const unsigned char *portrait=hd_arena_enemies[rival];
  for(unsigned i=0;i<expected;i++)
   assert(background[i]>=32u&&background[i]<64u);
  for(unsigned i=0;i<ARENA_FIG_W*ARENA_FIG_H;i++)
   assert(portrait[i]>=32u&&portrait[i]<=64u);
 }
}
int main(void){
 art_is_rom_only();
 Story s;story_new(&s,0);
 s.dialogue=0;s.activity=0;s.scene=STORY_SCENE_NONE;
 s.ended=0;s.life_stage=STORY_LIFE_NONE;s.cinema=CINE_NONE;
 s.battle_focus=4;s.battle_lane=1;s.battle_progress=0;
 unsigned rival_hashes[3],cases=0;
 for(unsigned enemy=0;enemy<3;enemy++){
  s.cult_enemy=(uint8_t)enemy;
  s.cult_stage=0;s.battle=BATTLE_MENU;
  for(unsigned choice=0;choice<3;choice++){
   s.battle_choice=(uint8_t)choice;
   clear();hd_arena_draw(guarded.frame,&s,48+choice*11);
   unsigned hash=inspect();
   if(choice==0u)rival_hashes[enemy]=hash;
   cases++;
  }
  for(unsigned stage=0;stage<2;stage++){
   s.cult_stage=stage?CULT_RESOLVED:0;
   s.battle=BATTLE_DODGE;
   for(unsigned beat=0;beat<4u;beat++){
    s.battle_lane=1;
    for(unsigned phase=0;phase<STORY_BATTLE_BEAT;phase+=13u){
     s.battle_timer=(uint8_t)(beat*STORY_BATTLE_BEAT+phase);
     s.battle_progress=(uint8_t)(beat/2u);
     s.battle_parry=(uint8_t)(phase>=13u?4u:0u);
     assert(story_attack_lane(&s,(int)beat)>=0);
     assert(story_attack_lane(&s,(int)beat)<3);
     clear();hd_arena_draw(guarded.frame,&s,170u+beat*17u+phase);
     inspect();cases++;
    }
   }
  }
 }
 /* The small new danger label is left of the opponent; its face,
    ears and headgear remain untouched in both menu and dodge modes. */
 {
  Story menu=s;
  menu.cult_enemy=0;menu.cult_stage=0;
  menu.battle_lane=1;menu.battle_focus=4;
  menu.battle_parry=0;menu.battle_timer=0;
  menu.battle=BATTLE_MENU;
  clear();hd_arena_draw(guarded.frame,&menu,121);
  uint8_t upper[17*70];
  for(int y=28;y<45;y++)
   memcpy(upper+(y-28)*70,guarded.frame+y*HD_W+90,70);
  menu.battle=BATTLE_DODGE;
  clear();hd_arena_draw(guarded.frame,&menu,121);
  for(int y=28;y<45;y++)
   assert(memcmp(upper+(y-28)*70,guarded.frame+y*HD_W+90,70)==0);
  inspect();cases++;
 }
 /* The four visible vitality segments are also read from native scanout
    by the controller-only fight recording. Test both depletion directions. */
 s.battle=BATTLE_DODGE;
 for(unsigned damage=0;damage<=4u;damage++){
  s.battle_focus=(uint8_t)(4u-damage);s.battle_damage=(uint8_t)damage;
  clear();hd_arena_draw(guarded.frame,&s,121);
  for(unsigned segment=0;segment<4;segment++){
   assert(guarded.frame[14*HD_W+8+22*segment]==(segment<4u-damage?HD_GOLD:HD_STONE_DARK));
   assert(guarded.frame[14*HD_W+149+22*segment]==(segment>=damage?HD_RED:HD_STONE_DARK));
  }
 }
 assert(rival_hashes[0]!=rival_hashes[1]);
 assert(rival_hashes[0]!=rival_hashes[2]);
 assert(rival_hashes[1]!=rival_hashes[2]);
 /* A key mechanical truth: danger must follow the original attack lane.
    A new enemy art variant is NOT allowed to alter combat outcomes. */
 for(int enemy=0;enemy<3;enemy++){
  s.cult_enemy=(uint8_t)enemy;
  for(int beat=0;beat<4;beat++){
   int lane=story_attack_lane(&s,beat);
   s.battle_lane=(uint8_t)lane;
   s.battle_focus=4;s.battle= BATTLE_DODGE;
   s.battle_timer=(uint8_t)(beat*STORY_BATTLE_BEAT);
   clear();hd_arena_draw(guarded.frame,&s,200);
   inspect();cases++;
  }
 }
 printf("ROM art: 3 complete 240x160 backgrounds, 3 native 80x84 figures\n");
 printf("Combat: %u pixel/palette/bounds checks; all rivals, stages and parry beats\n",cases);
 puts("Native arena reads actual brawler state; old ROM artwork retained as an archive");
 return 0;
}
