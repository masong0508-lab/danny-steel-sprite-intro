#pragma once
#include "hd_poly3d.h"

/* The host exporter calls the same articulated model as a cartridge cache miss. */
void hd_arena_fighter_model(uint8_t *p,Hd3Camera camera,int x,int z,unsigned kind,int rear,
 unsigned strike,int side,int target_x,unsigned tick,int guard,int recoil,int gait_x,int gait_z,
 unsigned windup,unsigned kick);
int hd_fighter_cached(uint8_t *p,Hd3Camera camera,int x,int z,unsigned kind,int rear,
 unsigned strike,int side,int target_x,unsigned tick,int guard,int recoil,int gait_x,int gait_z,
 unsigned windup,unsigned kick);

typedef struct {uint32_t body,action;} HdFighterKey;
static inline int hd_fighter_key(HdFighterKey *key,Hd3Camera c,int x,int z,unsigned kind,int rear,
 unsigned strike,int side,int target_x,unsigned tick,int guard,int recoil,int gx,int gz,
 unsigned windup,unsigned kick){
 unsigned view=0,ring=0;
 if(c.scale)return 0;
 Hd3Camera street=hd3_street_camera();
 if(c.street_depth==street.street_depth){
  if(c.c!=street.c||c.s!=street.s||c.x<HD_BATTLE_SIDE-16||c.x>HD_BATTLE_SIDE+16||
     ((c.x-HD_BATTLE_SIDE+16)&7)||kind>2u)return 0;
  view=(unsigned)(c.x-HD_BATTLE_SIDE+16)/8u;
 }else{
  if(c.street_depth||c.x<57||c.x>79||kind>3u)return 0;
  /* Neighboring sidesteps may share a camera x at a yaw boundary.
     Both exact Q14 components must match one of the five ring angles. */
  unsigned yaw=0;
  for(;yaw<5u;yaw++)
   if(c.s==hd14_sin(yaw-10u)&&c.c==hd14_sin(yaw+54u))break;
  if(yaw==5u)return 0;
  ring=1u+(unsigned)(c.x-57)*5u+yaw;
 }
 if(x< -44||x>44||z<128||z>383||(side!=1&&side!=-1)||
    guard<0||guard>(rear?1:2)||recoil<0||recoil>(rear||!guard?8:9)||
    gx<0||gx>4||gz< -6||gz>6||strike>56u||windup>10u||kick>72u)return 0;
 /* These inputs have no effect on the native model when their action is idle. */
 if(!strike)target_x=0;
 if(!strike&&!windup&&!kick)side=1;
 unsigned lane=target_x==0?1u:target_x==-44?0u:target_x==44?2u:3u;
 if(lane==3u)return 0;
 unsigned breath=(!strike&&!windup&&!kick&&!recoil&&!guard)?(tick/12u)&1u:0u;
 key->body=(unsigned)(x+44)|((unsigned)(z-128)<<7)|
    (view<<15)|(kind<<18)|((unsigned)!!rear<<20)|
    (breath<<21)|((unsigned)(guard&1)<<22)|((unsigned)recoil<<23)|((unsigned)gx<<27)|
    ((unsigned)(guard>>1)<<30);
 key->action=(unsigned)(gz+6)|(strike<<4)|(kick<<10)|(windup<<17)|((unsigned)(side<0)<<21)|(lane<<22)|(ring<<24);
 return 1;
}

enum { HD_FIGHTER_STRIP_ROWS=8,HD_FIGHTER_ROM_LIMIT=16*1024*1024 };
typedef uint32_t HdFighterWord __attribute__((may_alias));
typedef uint16_t HdFighterToken __attribute__((may_alias));
/* Every index and record is word-aligned. A strip references eight shared rows.
   Opaque interiors copy native 4-pixel words. Each span specifies how many
   edge pixels to preserve, including holes between feet and fingers. A
   16-bit token selects the exact four native colors in one aligned store. */
static inline void hd_fighter_replay(uint8_t *pixels,const uint32_t *dict,const uint32_t *colors,unsigned pose){
 HdFighterWord *canvas=(HdFighterWord *)(void *)pixels;
 const uint32_t *image=dict+pose;
 unsigned first=*image++,end=*image++;
 for(unsigned strip=first;strip<end;strip++){
  const uint32_t *rows=dict+*image++;
  for(unsigned i=0;i<HD_FIGHTER_STRIP_ROWS;i++){
   uint32_t line=*rows++;
   const HdFighterToken *row=(const HdFighterToken *)(const void *)(dict+(line&0xffffffu));
   HdFighterWord *dest=canvas+(strip*HD_FIGHTER_STRIP_ROWS+i)*(HD_W/4)+(line>>24);
   unsigned command;
   while((command=*row++)!=0u){
    HdFighterWord *dst=dest+(command&63u);
    unsigned words=(command>>6)&63u,head=(command>>12)&3u,tail=(command>>14)&3u;
    /* Runs start and end at individual pixels. The body is a sequence of
       aligned native words even when the two edges are partial. */
    if(head){
     unsigned mask=UINT32_MAX<<(head*8u);
     if(words==1u&&tail)mask&=UINT32_MAX>>(tail*8u);
     *dst=(*dst&~mask)|colors[*row++];dst++;
     if(!--words)continue;
    }
    if(tail)words--;
    while(words--)*dst++=colors[*row++];
    if(tail){
     unsigned mask=UINT32_MAX>>(tail*8u);
     *dst=(*dst&~mask)|colors[*row++];
    }
   }
  }
 }
}

static inline int hd_fighter_key_order(HdFighterKey a,HdFighterKey b){
 if(a.body!=b.body)return a.body<b.body?-1:1;
 if(a.action!=b.action)return a.action<b.action?-1:1;
 return 0;
}
