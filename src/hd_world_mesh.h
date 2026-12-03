#pragma once
#include "hd_poly3d.h"
/* Small original solid furniture at the existing town world anchors.
   Depth-sort the parts, then the caller restores the original occluding
   wall columns. Local extent fits the existing billboard radius. */
typedef struct {int16_t x,z,low,high,w,d;uint8_t main,dark,light;} HdMeshPart;
/* ROM part tables are shared by anchored town objects and world-space
   arena instances. Keep model space centred at z=256. */
static inline const HdMeshPart *hd_world_mesh_model(char kind,unsigned *n){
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
 if(kind=='j'){*n=sizeof lamp/sizeof lamp[0];return lamp;}
 if(kind=='u'){*n=sizeof bench/sizeof bench[0];return bench;}
 if(kind=='i'){*n=sizeof info/sizeof info[0];return info;}
 *n=0;return 0;
}
static inline int hd_mesh_scale(int n,unsigned scale){return n*(int)scale/256;}
static inline Hd3 hd_mesh_origin(const HdMeshPart *part,int x,int z,unsigned scale){
 return (Hd3){x+hd_mesh_scale(part->x,scale),0,z+hd_mesh_scale(part->z-256,scale)};
}
/* Scale and translate each part once, then depth-sort it in the SAME
   camera space used by the other geometry. Small bounded stack only. */
static inline int hd_world_mesh_instance(uint8_t *p,Hd3Camera c,char kind,int x,int z,unsigned scale){
 unsigned n;const HdMeshPart *parts=hd_world_mesh_model(kind,&n);
 if(!parts||scale<64u||scale>256u||x< -1024||x>1024||z<HD3_NEAR||z>HD3_FAR)return 0;
 Hd3 origin[6];unsigned order[6];int depth[6];
 for(unsigned i=0;i<n;i++){
  origin[i]=hd_mesh_origin(&parts[i],x,z,scale);
  int v=hd3_view(c,origin[i]).z;
  unsigned j=i;while(j&&depth[j-1u]<v){order[j]=order[j-1u];depth[j]=depth[j-1u];j--;}
  order[j]=i;depth[j]=v;
 }
 for(unsigned j=0;j<n;j++){
  unsigned index=order[j];const HdMeshPart *m=&parts[index];Hd3 at=origin[index];
  int w=hd_mesh_scale(m->w,scale),d=hd_mesh_scale(m->d,scale);
  if(w<1)w=1;
  if(d<1)d=1;
  Hd3 a={at.x,hd_mesh_scale(m->low,scale),at.z};
  Hd3 b={at.x,hd_mesh_scale(m->high,scale),at.z};
  hd3_solid(p,c,a,b,w,d,w,d,m->main,m->dark,m->light);
 }
 return 1;
}
static inline int hd_world_mesh_draw(uint8_t *p,int sx,int ground,int h,char kind,unsigned facing){
 if(h<8||h>115||(kind!='j'&&kind!='u'&&kind!='i'))return 0;
 Hd3Camera c=hd3_anchor(sx,ground,(unsigned)h,(facing&3u)*64u+8u);
 hd_ellipse(p,sx,ground,h/5+2,2,HD_SHADOW);
 return hd_world_mesh_instance(p,c,kind,0,256,256u);
}
