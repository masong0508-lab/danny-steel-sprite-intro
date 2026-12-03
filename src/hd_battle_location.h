#pragma once
#include "story.h"
/* The rival's model root is the centre of the actual adjacent station.
   Film across the encounter from the clear parcel on Danny's right. The
   fighters square up on a slight diagonal around that fixed world point. */
enum { HD_BATTLE_SIDE=272, HD_BATTLE_FRAMING=52, HD_BATTLE_RIVAL_Z=275,
       HD_BATTLE_TURN=8, HD_BATTLE_CROP=9,
       HD_BATTLE_FOCAL=160, HD_BATTLE_HORIZON=75-HD_BATTLE_CROP,
       HD_BATTLE_GROUND_PRODUCT=13500, HD_BATTLE_DEPTH_BIAS=1,
       HD_BATTLE_MAX_FIGHTER_DEPTH=340 };
typedef struct { int x,y,fx,fy,rx,ry; unsigned facing; char rival; } HdBattleLocation;
static inline int hd_battle_camera_side(int fighter_x){
 int distance=fighter_x<0?-fighter_x:fighter_x;
 int steps=distance>=33?2:distance>=11?1:0;
 return HD_BATTLE_SIDE+(fighter_x<0?-steps:steps)*8;
}
static inline unsigned hd_battle_heading(const HdBattleLocation *at){return (at->facing+3u)&3u;}
static inline HdBattleLocation hd_battle_origin(const Story *s,unsigned d,char rival){
 static const int8_t dx[4]={1,0,-1,0},dy[4]={0,1,0,-1};
 d&=3u;
 int forward_x=dx[d],forward_y=dy[d],side_x=-forward_y,side_y=forward_x;
 return (HdBattleLocation){
  (int)s->x*256+128+forward_x*(256-HD_BATTLE_FRAMING)+side_x*HD_BATTLE_SIDE,
  (int)s->y*256+128+forward_y*(256-HD_BATTLE_FRAMING)+side_y*HD_BATTLE_SIDE,
  -side_x,-side_y,forward_x,forward_y,d,rival};
}
static inline HdBattleLocation hd_battle_pose(HdBattleLocation at,unsigned pose){
 int step=((int)pose-2)*8;
 at.x-=at.fx*step;at.y-=at.fy*step;
 return at;
}
static inline int hd_battle_location(const Story *s,HdBattleLocation *out){
 if(s->cult_enemy>=3u||s->x>=STORY_W||s->y>=STORY_H||story_solid(s->x,s->y))return 0;
 char rival="PVQ"[s->cult_enemy];
 for(unsigned i=0;i<4u;i++){
  unsigned d=(s->facing+i)&3u;
  HdBattleLocation at=hd_battle_origin(s,d,rival);
  if(story_tile((int)s->x+at.rx,(int)s->y+at.ry)!=rival)continue;
  *out=at;
  return 1;
 }
 return 0;
}
/* Older saves can describe a duel without an adjacent station. Look for
   a clear camera parcel around the saved tile before using its centre. */
static inline HdBattleLocation hd_battle_saved_origin(const Story *s){
 for(unsigned i=0;i<4u;i++){
  HdBattleLocation at=hd_battle_origin(s,(s->facing+i)&3u,0);
  if(!story_solid(at.x>>8,at.y>>8))return at;
 }
 HdBattleLocation at=hd_battle_origin(s,s->facing,0);
 at.x=(int)s->x*256+128;at.y=(int)s->y*256+128;
 return at;
}
