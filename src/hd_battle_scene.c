#include "hd_canvas.h"
/* Ring remains the alternate renderer for future optional sport bouts.
   Ordinary adjacent story encounters use the real city. */
void hd_battle_draw(uint8_t *p,const Story *s,unsigned frame){
 if(hd_battle_environment(p,s,frame))hd_arena_fighters_draw(p,s,frame,1);
 else hd_arena_draw(p,s,frame);
}
