#pragma once
#include <stdint.h>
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
 /* Contact is on the beat. Carry the same fist through that beat,
    then withdraw it while the opponent is exposed to a counter. */
 static const uint8_t reach[30]={
  56,56,40,32,16,8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,16,32,40,48,56,56
 };
 return phase<30u?reach[phase]:0u;
}
/* Each sampled pose has a real silhouette on the 30 Hz presentation clock.
   Timings count down at native VBlank rate; contact stays at 8/10 ticks. */
static inline unsigned arena_player_jab_pose(unsigned ticks){
 static const uint8_t pose[]={0,7,7,6,6,5,5,4,4,3,2,1,1};
 return ticks<sizeof pose?pose[ticks]:0u;
}
static inline unsigned arena_player_kick_pose(unsigned ticks){
 static const uint8_t pose[]={0,9,8,8,7,7,6,6,5,5,5,4,4,3,3,2,2,1,1};
 return ticks<sizeof pose?pose[ticks]:0u;
}
static inline unsigned arena_player_counter_pose(unsigned remaining){
 static const uint8_t pose[]={0,7,7,6,5,5,4,4,3};
 return remaining<sizeof pose?pose[remaining]:0u;
}
