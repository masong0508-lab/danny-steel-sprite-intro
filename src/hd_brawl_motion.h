#pragma once
/* Shared world coordinates for combat simulation and projected poses.
   Stances are destinations, not instant hit boxes. */
enum { BRAWL_SIDE=44, BRAWL_CLOSE=174, BRAWL_FAR=139,
       BRAWL_SIDE_TICKS=8, BRAWL_DEPTH_TICKS=6,
       BRAWL_PUNCH_Z=173, BRAWL_STRIKE_Z=165, BRAWL_HIT_RADIUS=18,
       BRAWL_IMPACT_TICKS=8, BRAWL_HIT=1, BRAWL_COUNTER=2,
       BRAWL_BLOCK=3, BRAWL_HURT=4, BRAWL_LINK_HIT=5, BRAWL_DEFLECT=6,
       BRAWL_BREAK=7 };
enum { BRAWL_GUARD_HIGH=1,BRAWL_GUARD_LOW=2 };
static inline int brawl_lane_x(unsigned lane){
 return ((int)(lane<3u?lane:1u)-1)*BRAWL_SIDE;
}
static inline int brawl_lateral(unsigned lane,unsigned anim){
 int target=brawl_lane_x(lane),from=brawl_lane_x(anim>>4);
 unsigned n=anim&15u;
 return n&&n<=BRAWL_SIDE_TICKS?target+(from-target)*(int)n/BRAWL_SIDE_TICKS:target;
}
static inline int brawl_depth(unsigned range,unsigned n){
 int target=range?BRAWL_FAR:BRAWL_CLOSE,from=range?BRAWL_CLOSE:BRAWL_FAR;
 return n&&n<=BRAWL_DEPTH_TICKS?target+(from-target)*(int)n/BRAWL_DEPTH_TICKS:target;
}
static inline int brawl_overlap(int a,int b,int radius){
 int dx=a-b;return dx>=-radius&&dx<=radius;
}
static inline int brawl_punch_reaches(int x,int z){
 return z>=BRAWL_PUNCH_Z&&brawl_overlap(x,0,BRAWL_HIT_RADIUS);
}
static inline int brawl_kick_reaches(int x,int z){
 return z>=162&&brawl_overlap(x,0,22);
}
static inline int brawl_strike_reaches(int x,int z,unsigned lane){
 return z>=BRAWL_STRIKE_Z&&brawl_overlap(x,brawl_lane_x(lane),BRAWL_HIT_RADIUS);
}
static inline unsigned brawl_impact(unsigned kind){return (kind<<4)|BRAWL_IMPACT_TICKS;}
static inline unsigned brawl_impact_left(unsigned event){return event&15u;}
static inline unsigned brawl_impact_kind(unsigned event){return (event&15u)?event>>4:0u;}
static inline int brawl_rival_staggered(unsigned impact){
 unsigned kind=brawl_impact_kind(impact);
 return kind==BRAWL_HIT||kind==BRAWL_LINK_HIT||kind==BRAWL_COUNTER||kind==BRAWL_BREAK;
}
static inline unsigned brawl_impact_advance(unsigned event){return (event&15u)>1u?event-1u:0u;}
