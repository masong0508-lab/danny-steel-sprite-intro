#pragma once
#include <stdint.h>
/* A shot-driven, palette-indexed cinematic system; no framebuffer or heap. */
enum {
 CINE_NONE=0, CINE_OPEN, CINE_LETTER, CINE_BORE, CINE_MARA,
 CINE_BUS, CINE_STAY, CINE_MUSIC, CINE_ART, CINE_SERVER,
 CINE_WITNESS, CINE_SAFE, CINE_BACKUP, CINE_NOTICE,
 CINE_CLINIC, CINE_FOLLOWUP, CINE_LAST_CLINIC, CINE_GOOD,
 CINE_FINALE, CINE_DAY, CINE_REBRAND,
 CINE_MARA_EMPTY, CINE_RESCUE_DOOR, CINE_RESCUE_SAVED, CINE_BAD
};
#define CINE_COUNT 25
/* One film clock, separate from the reusable seed-independent cache. */
#define CINE_OPEN_CITY_TICKS 180u
#define CINE_OPEN_FLYOVER_TICKS 240u
#define CINE_OPEN_DESCENT_TICKS 180u
#define CINE_OPEN_DANCE_TICK (CINE_OPEN_FLYOVER_TICKS+CINE_OPEN_DESCENT_TICKS)
#define CINE_OPEN_SOURCE_TICKS 1093u
#define CINE_OPEN_ROLL_TICKS 48u
#define CINE_OPEN_SOURCE_END (CINE_OPEN_DANCE_TICK+CINE_OPEN_SOURCE_TICKS)
#define CINE_OPEN_END (CINE_OPEN_SOURCE_END+CINE_OPEN_ROLL_TICKS)
#define CINE_OPEN_SHIFT_TICK (CINE_OPEN_DANCE_TICK+4u)
/* Third-caption editorial insert; the original dance clock pauses. */
#define CINE_OPEN_SUN_TICKS 180u
#define CINE_OPEN_TRAFFIC_TICKS 328u
#define CINE_OPEN_INSERT_TICKS (CINE_OPEN_SUN_TICKS+CINE_OPEN_TRAFFIC_TICKS)
/* Timed final montage uses real BORE cues and the same established sets.
   Only the good route includes the separate 16-second coda. */
void cinema_ending_draw(uint8_t *pixels, unsigned ending, unsigned frame);
unsigned cinema_ending_shot(unsigned ending, unsigned frame);
/* Contextual bad-ending montages distinguish a rescued Mara from an
   unresolved disappearance. Both use the same score boundaries. */
unsigned cinema_ending_scene(unsigned ending,unsigned frame,unsigned mara_safe);
void cinema_ending_draw_context(uint8_t *pixels,unsigned ending,
                                unsigned frame,unsigned mara_safe);
void cinema_draw(uint8_t *pixels, unsigned scene, unsigned tick,
                 unsigned page, unsigned finale_frame);
void cinema_draw_cast(uint8_t *pixels,unsigned scene,unsigned tick,
                      unsigned page,unsigned finale_frame,unsigned mara_present);

/* Persisted creative work appears on the real rooftop/studio sets. */
void cinema_moment_detail(uint8_t *pixels, unsigned scene, unsigned work, unsigned bond);

/* One low-cost embellishment pass: completed creative projects and evening
   shop lights. All drawing remains inside the original indexed buffer. */
void cinema_project_detail(uint8_t *pixels, unsigned scene, unsigned song_steps,
                           unsigned art_steps, unsigned style, unsigned time_of_day);
