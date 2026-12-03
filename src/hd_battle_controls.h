#pragma once
#include "hd_canvas.h"
#include "hd_render_copy.h"

/* The active fight controls occupy the same opaque 24 rows on both
   camera views. The exporter paints them with the normal native font. */
static inline void hd_battle_controls(uint8_t *p){
#if defined(HD_EXPORT_BATTLE_CONTROLS)
 hd_rect(p,0,136,HD_W,24,HD_INK);
 hd_rect(p,0,136,HD_W,1,HD_COPPER);
 hd_text(p,5,140,"D-PAD MOVE",HD_PAPER,1,0);
 hd_text(p,66,140,"A COUNTER",HD_GOLD,1,0);
 hd_text(p,132,140,"B HIT",HD_PAPER,1,0);
 hd_text(p,178,140,"L KICK",HD_PAPER,1,0);
 hd_text(p,5,151,"UP IN / DOWN OUT",HD_STONE_LIT,1,0);
 hd_text(p,150,151,"START EXIT",HD_STONE_LIT,1,0);
#else
 static const uint8_t strip[HD_W*24] __attribute__((aligned(4)))={
#include "hd_battle_controls.inc"
 };
 hd_render_copy(p+136*HD_W,strip,sizeof strip);
#endif
}
