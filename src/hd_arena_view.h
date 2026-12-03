#pragma once
#include "hd_brawl_motion.h"
/* Finite camera positions follow actual lateral interpolation. The
   wider shoulder offset keeps the rival readable behind Danny. */
enum { ARENA_TOP=25, ARENA_BOTTOM=136, ARENA_ROOM_BYTES=26640,
       ARENA_X_MIN=-44, ARENA_X_MAX=44, ARENA_MAP_BYTES=92,
       ARENA_CAMERA_COUNT=19, ARENA_RIVALS=3 };
static inline int arena_camera_x(int x){return x/4+68;}
static inline unsigned arena_camera_yaw(int x){return (unsigned)(x/22-8);}
static inline unsigned arena_windup(unsigned phase){
 if(phase<12u||phase>=30u)return 0;
 if(phase>=22u)return 10;
 return phase-12u;
}
static inline unsigned arena_extension(unsigned phase){
 return phase>=22u&&phase<30u?(phase-22u)*8u:0u;
}
