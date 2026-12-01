#pragma once
#include <stdint.h>
/* Caller supplies a clipped, nonempty 2..4 pixel road span. The
   canvas is byte-addressed EWRAM; no alignment assumptions. */
static inline __attribute__((always_inline)) void hd_floor_short_span(
 uint8_t *row,int left,int right,uint8_t ink){
 row[left]=ink;row[left+1]=ink;
 if(right-left>2)row[left+2]=ink;
 if(right-left>3)row[left+3]=ink;
}
