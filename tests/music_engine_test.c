#include "music.h"
#include "data.h"
#include <assert.h>
#include <stdio.h>
volatile uint16_t test_sound_regs[20];
volatile uint16_t test_wave_regs[8];
volatile uint16_t test_timer;
const int MUSIC_COUNT=1,MUSIC_LOOP_IDX=0;
const u32 MUSIC_LOOP_UNITS=4000000u;
const MusEv music_events[]={{2000000,800,0,10}};
static void advance(void){test_timer=(u16)(test_timer+30000);music_poll();}
int main(void){
 music_init();music_start();
 assert(music_get_cue()==MUSIC_CUE_TITLE);
 music_set_cue(MUSIC_CUE_STREETS);
 assert(music_get_cue()==MUSIC_CUE_STREETS);
 advance();assert(test_sound_regs[2]&0x8000); // audible lead
 unsigned before=test_sound_regs[2];
 for(int i=0;i<5;i++)advance();
 assert(test_sound_regs[2]!=before);
 music_set_cue(MUSIC_CUE_ORCHARD);
 assert(music_get_cue()==MUSIC_CUE_STREETS);
 for(int i=0;i<40 && music_get_cue()!=MUSIC_CUE_ORCHARD;i++)advance();
 assert(music_get_cue()==MUSIC_CUE_ORCHARD);
 unsigned lead=REG_SND1FREQ,bass=REG_SND3FREQ;
 music_combat_contact(MUSIC_JAB);
 unsigned jab=REG_SND4FREQ;
 assert(jab==0xc054u&&REG_SND4CNT==(11u<<12|1u<<8|54u));
 music_combat_contact(MUSIC_KICK);
 assert(REG_SND4FREQ!=jab&&REG_SND4CNT==(14u<<12|1u<<8|46u));
 music_combat_contact(MUSIC_GUARD);
 assert(REG_SND4FREQ==0xc028u);
 music_combat_contact(MUSIC_COUNTER);
 assert(REG_SND4FREQ==0xc063u&&REG_SND1FREQ==lead&&REG_SND3FREQ==bass);
 for(int i=0;i<30;i++)advance();
 music_set_cue(MUSIC_CUE_CLINIC);
 for(int i=0;i<40 && music_get_cue()!=MUSIC_CUE_CLINIC;i++)advance();
 assert(music_get_cue()==MUSIC_CUE_CLINIC);
 music_set_cue(MUSIC_CUE_TITLE);
 assert(music_get_cue()==MUSIC_CUE_TITLE);
 music_set_volume(100);music_fade_volume(0);
 advance();assert((test_sound_regs[10]&0x77u)==0x66u);
 for(int i=0;i<12;i++)advance();
 assert((test_sound_regs[10]&0x77u)==0u);
 music_set_cue(MUSIC_CUE_OPENING);music_set_opening_phase(0u);advance();
 assert(music_get_cue()==MUSIC_CUE_OPENING);
 music_set_opening_phase(600u);advance();
 assert(music_get_cue()==MUSIC_CUE_OPENING);
 music_set_volume(-1);assert((test_sound_regs[10]&0x77)==0);
 music_set_volume(200);assert((test_sound_regs[10]&0x77)==0x77);
 puts("Danny Steel: real PSG timer, all scene cue switches, title restoration and volume clamp OK");
 return 0;
}
