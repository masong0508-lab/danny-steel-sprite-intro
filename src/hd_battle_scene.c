#include "hd_canvas.h"
/* The optional sport bout has no city rival parcel. */
void hd_battle_draw(uint8_t *p,const Story *s,unsigned frame){
 if(hd_battle_stage(p,s,frame))
  hd_arena_street_fighters_draw(p,s,frame,hd_battle_occlude,hd_battle_weather);
 else hd_arena_draw(p,s,frame);
}
