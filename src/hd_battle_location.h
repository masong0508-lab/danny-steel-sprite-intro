#pragma once
#include "story.h"
/* Camera stays inside the real encounter tile. The selected rival is
   one tile ahead, even when the interaction used fallback facing. */
enum { HD_BATTLE_BACK=112, HD_BATTLE_SIDE=104,
       HD_BATTLE_FOCAL=160, HD_BATTLE_HORIZON=75,
       HD_BATTLE_GROUND_PRODUCT=13500, HD_BATTLE_DEPTH_BIAS=93 };
typedef struct { int x,y,fx,fy,rx,ry; unsigned facing; char rival; } HdBattleLocation;
/* Five bounded shoulder positions follow the real interpolated sidestep.
   Even the outermost shoulder remains inside Danny's walkable parcel. */
static inline int hd_battle_camera_side(int fighter_x){
 int distance=fighter_x<0?-fighter_x:fighter_x;
 int steps=distance>=33?2:distance>=11?1:0;
 return HD_BATTLE_SIDE+(fighter_x<0?-steps:steps)*8;
}
static inline HdBattleLocation hd_battle_origin(const Story *s,unsigned d,char rival){
 static const int8_t dx[4]={1,0,-1,0},dy[4]={0,1,0,-1};
 d&=3u;
 int fx=dx[d],fy=dy[d],rx=-fy,ry=fx;
 return (HdBattleLocation){(int)s->x*256+128-fx*HD_BATTLE_BACK+rx*HD_BATTLE_SIDE,
   (int)s->y*256+128-fy*HD_BATTLE_BACK+ry*HD_BATTLE_SIDE,fx,fy,rx,ry,d,rival};
}
static inline int hd_battle_location(const Story *s,HdBattleLocation *out){
 if(s->cult_enemy>=3u||s->x>=STORY_W||s->y>=STORY_H||story_solid(s->x,s->y))return 0;
 char rival="PVQ"[s->cult_enemy];
 for(unsigned i=0;i<4u;i++){
  unsigned d=(s->facing+i)&3u;
  HdBattleLocation at=hd_battle_origin(s,d,rival);
  if(story_tile((int)s->x+at.fx,(int)s->y+at.fy)!=rival)continue;
  *out=at;
  return 1;
 }
 return 0;
}
