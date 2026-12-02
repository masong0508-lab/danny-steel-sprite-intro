#pragma once
/* Wheel lobes rotate clockwise for these rightward passes. Integrate
   projected travel against the mean radius of each measured key interval.
   Units are Q8 steps on the existing 12-position rim ring: 489 is
   round(12*256/(2*pi)). The smaller front rim has its own angular rate.
   Anchoring at the first track key avoids a sign flip at screen x=0. */
typedef struct { unsigned rear,front; } StreetWheelPhase;
static inline StreetWheelPhase street_wheel_motion(const StreetKey *keys,
                                                  unsigned count,unsigned frame){
 StreetWheelPhase phase={0u,0u};
 for(unsigned i=1;i<count;i++){
  const StreetKey *a=&keys[i-1u],*b=&keys[i];
  if(frame<=(unsigned)a->frame)break;
  unsigned span=(unsigned)(b->frame-a->frame);
  unsigned elapsed=frame-(unsigned)a->frame;
  if(elapsed>span)elapsed=span;
  unsigned radius=(unsigned)(a->radius+b->radius);
  if(span&&radius){
   int rear=b->rear_x-a->rear_x,front=b->front_x-a->front_x;
   if(rear>0)phase.rear+=((unsigned)rear*978u/radius)*elapsed/span;
   if(front>0)phase.front+=((unsigned)front*9780u/(9u*radius))*elapsed/span;
  }
  if(elapsed<span)break;
 }
 return phase;
}
