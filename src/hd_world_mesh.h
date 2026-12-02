#pragma once
#include "hd_poly3d.h"
/* Small original solid furniture at the existing town world anchors.
   Depth-sort the parts, then the caller restores the original occluding
   wall columns. Local extent fits the existing billboard radius. */
typedef struct {int16_t x,z,low,high,w,d;uint8_t main,dark,light;} HdMeshPart;
static inline int hd_world_mesh_draw(uint8_t *p,int sx,int ground,int h,char kind,unsigned facing){
 static const HdMeshPart lamp[]={
  {0,256,0,8,14,13,HD_STONE,HD_SHADOW,HD_STONE_LIT},
  {0,256,8,222,5,5,HD_BARK,HD_INK,HD_COPPER},
  {0,256,222,246,17,12,HD_LAMP,HD_COPPER,HD_PAPER},
  {0,256,246,255,22,16,HD_BARK,HD_SHADOW,HD_GOLD}};
 static const HdMeshPart bench[]={
  {-45,256,0,38,5,14,HD_BARK,HD_INK,HD_COPPER},
  {45,256,0,38,5,14,HD_BARK,HD_INK,HD_COPPER},
  {0,256,35,46,64,19,HD_BARK,HD_SHADOW,HD_COPPER},
  {-48,269,38,100,4,4,HD_BARK,HD_INK,HD_COPPER},
  {48,269,38,100,4,4,HD_BARK,HD_INK,HD_COPPER},
  {0,270,74,99,64,5,HD_BARK,HD_SHADOW,HD_COPPER}};
 static const HdMeshPart info[]={
  {0,256,0,10,13,13,HD_STONE,HD_SHADOW,HD_STONE_LIT},
  {0,256,8,125,6,6,HD_BARK,HD_INK,HD_COPPER},
  {0,256,112,175,40,8,HD_STONE_DARK,HD_SHADOW,HD_COPPER},
  {0,247,120,165,33,2,HD_PLASTER,HD_STONE,HD_PAPER},
  {0,265,120,165,33,2,HD_PLASTER,HD_STONE,HD_PAPER}};
 const HdMeshPart *parts;unsigned n;
 if(kind=='j'){parts=lamp;n=sizeof lamp/sizeof lamp[0];}
 else if(kind=='u'){parts=bench;n=sizeof bench/sizeof bench[0];}
 else if(kind=='i'){parts=info;n=sizeof info/sizeof info[0];}
 else return 0;
 if(h<8||h>115)return 0;
 Hd3Camera c=hd3_anchor(sx,ground,(unsigned)h,(facing&3u)*64u+8u);
 hd_ellipse(p,sx,ground,h/5+2,2,HD_SHADOW);
 unsigned order[6];int depth[6];
 for(unsigned i=0;i<n;i++){
  int z=hd3_view(c,(Hd3){parts[i].x,0,parts[i].z}).z;
  unsigned j=i;while(j&&depth[j-1u]<z){order[j]=order[j-1u];depth[j]=depth[j-1u];j--;}
  order[j]=i;depth[j]=z;
 }
 for(unsigned j=0;j<n;j++){
  const HdMeshPart *m=&parts[order[j]];
  hd3_solid(p,c,(Hd3){m->x,m->low,m->z},(Hd3){m->x,m->high,m->z},m->w,m->d,m->w,m->d,m->main,m->dark,m->light);
 }
 return 1;
}
