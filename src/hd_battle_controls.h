#pragma once
#include "hd_canvas.h"
#include "hd_render_copy.h"

/* Restore the narrow controls strip beneath the stage with one native copy. */
static inline void hd_battle_controls(uint8_t *p){
#if defined(HD_EXPORT_BATTLE_CONTROLS)
 hd_rect(p,0,140,HD_W,20,HD_INK);
 hd_rect(p,0,140,HD_W,1,HD_STONE_DARK);
 hd_text(p,103,147,"B JAB",HD_PAPER,1,0);
 hd_text(p,139,147,"L KICK",HD_PAPER,1,0);
 hd_text(p,183,147,"A COUNTER",HD_PAPER,1,0);
#else
 static const uint8_t strip[HD_W*20] __attribute__((aligned(4)))={
#include "hd_battle_controls.inc"
 };
 hd_render_copy(p+140*HD_W,strip,sizeof strip);
#endif
}
