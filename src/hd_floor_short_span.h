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

/* A visible far interval can begin/end halfway through one two-pixel
   sample. Preserve only its occluded neighbors once, then paint the
   aligned sample interval without a clip branch on every material pixel.
   Rows are ordinary byte-addressed RAM, including host odd alignments. */
static inline __attribute__((always_inline)) unsigned hd_floor_save_edges(
 const uint8_t *row,int begin,int end,int step){
 unsigned saved=0u;
 if(step==2){
  if(begin&1)saved=row[begin-1];
  if(end&1)saved|=(unsigned)row[end]<<8;
 }
 return saved;
}
static inline __attribute__((always_inline)) void hd_floor_restore_edges(
 uint8_t *row,int begin,int end,int step,unsigned saved){
 if(step==2){
  if(begin&1)row[begin-1]=(uint8_t)saved;
  if(end&1)row[end]=(uint8_t)(saved>>8);
 }
}
static inline __attribute__((always_inline)) void hd_floor_sample_store(
 uint8_t *row,int x,int step,unsigned ink){
 row[x]=(uint8_t)ink;
 if(step==2)row[x+1]=(uint8_t)ink;
}
