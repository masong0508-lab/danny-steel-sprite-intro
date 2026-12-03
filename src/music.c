#include "music.h"
#ifdef HOST_MUSIC_TEST
#include "../tests/stubs/data.h"
#else
#include "data.h"
#endif
#include "music_motifs.h"
#include "studio.h"
#include "cinema.h"

/* One 262144-Hz free-running hardware clock. No streaming, samples,
 * synthesis buffers or per-frame floating-point work. VBlank only extends
 * the clock through slow draws; all note sequencing stays on main. The title uses its
 * existing authored MIDI events; gameplay uses actual BORE-derived motifs. */
static volatile u32 total;
static u32 start, loop_off, cue_next;
static volatile u16 last;
static u32 crash_until,contact_start,contact_duration;
static int idx;
static unsigned active_cue, pending_cue, cue_step;
static unsigned opening_phase,mix_current,mix_target;
static u32 mix_next,comp_off,bass_off;
static unsigned comp_gate,bass_gate;
/* A one-shot 20-phrase score survives dialogue and camera changes. */
static unsigned ending_kind, ending_phase, here_index;
static u32 ending_start, here_note_end;
static unsigned here_lead_active;
#define TIMER_HZ 262144u
#define TIMER_AT(frame60) ((u32)((frame60)*TIMER_HZ/60u))

/* MIDI 36..96, hardware register values precomputed offline. */
static const u16 square_pitch[61] = { 44, 157, 263, 363, 457, 547, 631, 711, 786, 856, 923, 986, 1046, 1102, 1155, 1205, 1253, 1297, 1339, 1379, 1417, 1452, 1486, 1517, 1547, 1575, 1602, 1627, 1650, 1673, 1694, 1714, 1732, 1750, 1767, 1783, 1798, 1812, 1825, 1837, 1849, 1860, 1871, 1881, 1890, 1899, 1907, 1915, 1923, 1930, 1936, 1943, 1949, 1954, 1959, 1964, 1969, 1974, 1978, 1982, 1985 };
static const u16 wave_pitch[61] = { 1046, 1102, 1155, 1205, 1253, 1297, 1339, 1379, 1417, 1452, 1486, 1517, 1547, 1575, 1602, 1627, 1650, 1673, 1694, 1714, 1732, 1750, 1767, 1783, 1798, 1812, 1825, 1837, 1849, 1860, 1871, 1881, 1890, 1899, 1907, 1915, 1923, 1930, 1936, 1943, 1949, 1954, 1959, 1964, 1969, 1974, 1978, 1982, 1985, 1989, 1992, 1995, 1998, 2001, 2004, 2006, 2009, 2011, 2013, 2015, 2017 };
static unsigned sq_rate(unsigned p){
    if(p<36)p=36;
    if(p>96)p=96;
    return square_pitch[p-36];
}
static unsigned wav_rate(unsigned p){
    if(p<36)p=36;
    if(p>96)p=96;
    return wave_pitch[p-36];
}
static const u8 bass_wave[16] = {
  0x01,0x23,0x45,0x67,0x89,0xab,0xcd,0xef,
  0xfe,0xdc,0xba,0x98,0x76,0x54,0x32,0x10
};
static void load_wave(void){
    REG_SND3SEL=0x0000;
    for(int i=0;i<8;i++)WAVE_RAM[i]=bass_wave[2*i]|(bass_wave[2*i+1]<<8);
    REG_SND3SEL=0x0040;
    for(int i=0;i<8;i++)WAVE_RAM[i]=bass_wave[2*i]|(bass_wave[2*i+1]<<8);
    REG_SND3SEL=0x0080;
}
void music_clock_vblank(void){
 u16 n=REG_TM3CNT_L;
 total+=(u16)(n-last);
 last=n;
}
static void time_update(void){
 /* The two clock fields form one sample. Prevent the IRQ from inserting
    its own sample between the main-thread read and write. This section
    does no PSG work and lasts only a few loads/stores. */
 u16 previous=REG_IME;
 REG_IME=0;
 music_clock_vblank();
 REG_IME=previous;
}
void music_stop(void){
 REG_SND1CNT=0;REG_SND2CNT=0;REG_SND3CNT=0;REG_SND4CNT=0;
 comp_gate=bass_gate=0u;contact_duration=0;
}
void music_init(void){
    REG_SNDSTAT=0x0080;
    REG_SNDCTRL_L=0xFF77;
    mix_current=mix_target=7u;mix_next=0;opening_phase=0;
    REG_SNDCTRL_H=0x0002;
    REG_SND1SWEEP=0x0008;
    load_wave();music_stop();
    REG_TM3CNT_H=0;REG_TM3CNT_L=0;REG_TM3CNT_H=0x0081;
    last=REG_TM3CNT_L;
    active_cue=pending_cue=MUSIC_CUE_TITLE;
    ending_kind=ending_phase=here_index=here_lead_active=0;
}
void music_start(void){
    music_stop();time_update();
    start=total;loop_off=0;idx=0;crash_until=0;
    active_cue=pending_cue=MUSIC_CUE_TITLE;
    ending_kind=ending_phase=here_index=here_lead_active=0;
}
void music_begin_ending(unsigned ending){
    if(ending<1 || ending>3 || ending_phase)return;
    music_stop();time_update();
    ending_kind=ending;ending_phase=1;here_index=here_lead_active=0;
    ending_start=total;here_note_end=0;
    active_cue=pending_cue=MUSIC_CUE_HERE_TODAY;
    cue_step=0;cue_next=total;
}
unsigned music_ending_phase(void){return ending_phase;}
void music_set_cue(unsigned cue){
    if(cue>MUSIC_CUE_STUDIO_IDLE)cue=MUSIC_CUE_STREETS;
    if(ending_phase){
        /* Explicit return to title is the only way to cancel the ending. */
        if(cue!=MUSIC_CUE_TITLE)return;
        ending_kind=ending_phase=here_index=here_lead_active=0;
        music_stop();time_update();
        active_cue=pending_cue=MUSIC_CUE_TITLE;
        cue_step=0;cue_next=total;start=total;loop_off=0;idx=0;crash_until=0;
        return;
    }
    if(cue==active_cue){pending_cue=cue;return;}
    if(active_cue==MUSIC_CUE_TITLE || cue==MUSIC_CUE_TITLE ||
       active_cue>=MUSIC_CUE_STUDIO || cue>=MUSIC_CUE_STUDIO){
        /* Title transitions and the player's studio transport are immediate.
         * Scene-to-scene music still respects the short phrase boundary. */
        music_stop();time_update();
        active_cue=pending_cue=cue;
        cue_step=0;cue_next=total;
        start=total;loop_off=0;idx=0;crash_until=0;
    } else {
        /* New scene: finish the current short phrase before switching.
         * At most four 8th-notes (about 1 second), preventing hard cuts. */
        pending_cue=cue;
    }
}
unsigned music_get_cue(void){return active_cue;}

static void play(const MusEv *e){
    switch(e->ch){
    case 0:
        if(e->arg){REG_SND1CNT=(e->arg<<12)|(6<<8)|(1<<6);REG_SND1FREQ=0x8000|e->val;}
        else REG_SND1CNT=(1<<6);
        break;
    case 1:
        if(e->arg){REG_SND2CNT=e->arg<<12;REG_SND2FREQ=0x8000|e->val;}
        else REG_SND2CNT=0;
        break;
    case 2:
        if(e->arg){REG_SND3CNT=0x4000;REG_SND3FREQ=0x8000|e->val;}
        else REG_SND3CNT=0;
        break;
    default:{
        int vol=e->arg&15,kind=e->arg>>4;
        if(kind==3){
            REG_SND4CNT=(vol<<12)|(5<<8);
            REG_SND4FREQ=0x8000|0x11;
            crash_until=(total-start)+47000;
            break;
        }
        if((total-start)<crash_until)break;
        REG_SND4CNT=(vol<<12)|(1<<8);
        REG_SND4FREQ=0x8000|(kind==1?0x21:0x5B);
    }}
}
/* A short, length-limited noise hit borrows only the percussion channel.
   The other three PSG voices and the score clock continue normally. */
void music_combat_contact(MusicContact contact){
    static const struct {u8 volume,length,polynomial;} hit[]={
        {11,10,0x54}, /* jab */
        {14,18,0x73}, /* kick */
        { 8, 6,0x28}, /* guard */
        {13,13,0x63}  /* counter */
    };
    if((unsigned)contact>=sizeof hit/sizeof hit[0]||ending_phase)return;
    time_update();
    contact_start=total;
    contact_duration=(u32)hit[contact].length*(TIMER_HZ/256u);
    REG_SND4CNT=(hit[contact].volume<<12)|(1u<<8)|(64u-hit[contact].length);
    REG_SND4FREQ=0xc000u|hit[contact].polynomial;
}
static void render_motif(unsigned cue,MotifBeat n,u32 period){
    int studio=cue==MUSIC_CUE_STUDIO;
    if(n.lead>0){
        REG_SND1CNT=((unsigned)n.volume<<12)|(5<<8)|((unsigned)n.duty<<6);
        REG_SND1FREQ=0x8000|sq_rate((unsigned)n.lead);
    } else if(n.lead<0)REG_SND1CNT=((unsigned)n.duty<<6);
    const StudioPatch *mix=cue==MUSIC_CUE_STUDIO?studio_patch():0;
    static const uint8_t track_volume[4]={0,3,5,8};
    if(n.comp){
        unsigned v=mix?track_volume[studio_mix_level(mix,STUDIO_KEYS)]:5u;
        REG_SND2CNT=(v<<12)|(3<<8)|(0<<6);
        REG_SND2FREQ=0x8000|sq_rate(n.comp);
        if(!studio){comp_gate=1u;comp_off=total+period*3u/4u;}
    }else if(studio)REG_SND2CNT=0;
    if(n.bass){
        /* GBA wave-channel volume: 25%, 50%, 100%. */
        static const uint16_t wave_level[4]={0,0x6000,0x4000,0x2000};
        REG_SND3CNT=mix?wave_level[studio_mix_level(mix,STUDIO_BASS)]:0x4000;
        REG_SND3FREQ=0x8000|wav_rate(n.bass);
        if(!studio){
          bass_gate=1u;
          bass_off=total+period*((cue==MUSIC_CUE_CLINIC||cue==MUSIC_CUE_ROOFTOP)?5u:2u);
        }
    }else if(studio)REG_SND3CNT=0;
    if(n.noise&&!contact_duration){
        REG_SND4CNT=mix?((unsigned)track_volume[studio_mix_level(mix,STUDIO_DRUMS)]<<12)|
                    (n.noise==1?0x0700u:0x0300u):(n.noise==1?0x3400u:0x6300u);
        REG_SND4FREQ=0x8000|(n.noise==1?0x21:0x5B);
    }else if(cue==MUSIC_CUE_STUDIO)REG_SND4CNT=0;
    /* A rest in Danny's editor really silences the corresponding channel.
       Other authored motifs retain their existing sustain behavior. */
}
static void motif_event(unsigned cue,unsigned step,MotifBeat *n){
 if(cue==MUSIC_CUE_STUDIO)studio_motif_step(step,n);
 else if(cue==MUSIC_CUE_OPENING)music_opening_motif_step(step,opening_phase,n);
 else music_motif_step(cue,step,n);
}
void music_set_opening_phase(unsigned t){
 opening_phase=t<CINE_OPEN_FLYOVER_TICKS?0u:t<CINE_OPEN_DANCE_TICK?1u:
               t<CINE_OPEN_DANCE_TICK+570u?2u:t<CINE_OPEN_SOURCE_END?3u:4u;
}
static void mix_poll(void){
 if(mix_current==mix_target||(s32)(total-mix_next)<0)return;
 if(mix_current<mix_target)mix_current++;else mix_current--;
 REG_SNDCTRL_L=(REG_SNDCTRL_L&~0x77u)|(mix_current<<4)|mix_current;
 mix_next=total+TIMER_HZ/12u;
}
static void play_here_today(void){
    u32 elapsed=total-ending_start;
    if(here_lead_active && elapsed>=here_note_end){
        REG_SND1CNT=(2<<6);
        here_lead_active=0;
    }
    /* Events are sourced from the complete, timed BORE tune, preserving every
       phrase and pause. The per-poll loop is bounded to preserve frame time. */
    for(int guard=0;guard<8 && here_index<MUSIC_HERE_COUNT;guard++){
        const HereNote *n=&music_here_notes[here_index];
        if(elapsed<TIMER_AT(n->at))break;
        unsigned p=n->pitch;
        unsigned volume=n->phrase>16?6:n->phrase>9?11:8;
        REG_SND1CNT=(volume<<12)|(5<<8)|(2<<6);
        REG_SND1FREQ=0x8000|sq_rate(p);
        here_note_end=TIMER_AT((unsigned)n->at+n->length);
        here_lead_active=1;
        if(here_index==0 || n->phrase!=music_here_notes[here_index-1].phrase){
            unsigned bass=music_here_roots[n->phrase];
            REG_SND3CNT=0x4000;
            REG_SND3FREQ=0x8000|wav_rate(bass);
            if(n->phrase<17){
                REG_SND2CNT=(3<<12)|(4<<8);
                REG_SND2FREQ=0x8000|sq_rate(bass+19);
            }else REG_SND2CNT=0;
        }
        here_index++;
    }
    if(elapsed>=TIMER_AT(MUSIC_HERE_END_FRAMES)){
        music_stop();
        here_lead_active=0;
        if(ending_kind==1){
            /* AFTER Here Today's full resolution: the sole upbeat extra
               piece, a 16-second Closer/Whistler legacy coda. */
            ending_phase=2;
            active_cue=pending_cue=MUSIC_CUE_LEGACY;
            cue_step=0;cue_next=total;
        }else{
            ending_phase=3; /* silence, with the credits still on screen */
        }
    }
}
void music_poll(void){
    time_update();mix_poll();
    if(contact_duration&&total-contact_start>=contact_duration)contact_duration=0u;
    if(ending_phase==1){play_here_today();return;}
    if(ending_phase==3||active_cue==MUSIC_CUE_STUDIO_IDLE)return;
    if(active_cue==MUSIC_CUE_TITLE){
        u32 now=total-start;
        for(;;){
            if(idx>=MUSIC_COUNT){idx=MUSIC_LOOP_IDX;loop_off+=MUSIC_LOOP_UNITS;}
            const MusEv *e=&music_events[idx];
            if(now<e->t+loop_off)break;
            play(e);idx++;
        }
    }else{
        /* Bounded sequencer catch-up: don't retrigger a burst of obsolete
         * drum hits on one hardware instant after a slow video frame. */
        if(comp_gate&&(s32)(total-comp_off)>=0){REG_SND2CNT=0;comp_gate=0u;}
        if(bass_gate&&(s32)(total-bass_off)>=0){REG_SND3CNT=0;bass_gate=0u;}
        MotifBeat merged={0};unsigned have=0;u32 period=0;
        for(int limit=0;limit<8 && (s32)(total-cue_next)>=0;limit++){
            if(ending_phase==2 && cue_step>=64u){
                music_stop();ending_phase=3;have=0;break;
            }
            if((cue_step&3u)==0 && pending_cue!=active_cue){
                music_stop();active_cue=pending_cue;cue_step=0;
                merged=(MotifBeat){0};have=0;
            }
            MotifBeat n;motif_event(active_cue,cue_step,&n);
            period=active_cue==MUSIC_CUE_STUDIO?studio_ticks():
                   music_motif_interval(active_cue,cue_step);
            cue_step++;cue_next+=period;
            if(active_cue==MUSIC_CUE_STUDIO){
                render_motif(active_cue,n,period);
            }else{
                if(n.lead){merged.lead=n.lead;merged.volume=n.volume;merged.duty=n.duty;}
                if(n.comp)merged.comp=n.comp;
                if(n.bass)merged.bass=n.bass;
                merged.noise=n.noise;have=1u;
            }
        }
        if(have)render_motif(active_cue,merged,period);
    }
}
void music_set_volume(int pct){
    if(pct<0)pct=0;
    if(pct>100)pct=100;
    unsigned v=(unsigned)(pct*7+50)/100u;
    mix_current=mix_target=v;
    REG_SNDCTRL_L=(REG_SNDCTRL_L&~0x77u)|(v<<4)|v;
}
void music_fade_volume(int pct){
 if(pct<0)pct=0;
 if(pct>100)pct=100;
 mix_target=(unsigned)(pct*7+50)/100u;
}

