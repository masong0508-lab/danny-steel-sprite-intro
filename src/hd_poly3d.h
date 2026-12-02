#pragma once
#include "hd_canvas.h"
#include "hd_projection.h"
/* Native perspective geometry. Bounded convex pieces, no heap, z buffer,
   floating point, texture copy or second framebuffer. The room and actors
   remain inside the near plane; an invalid polygon is rejected safely. */
#define HD3_NEAR 64
#define HD3_FAR 512
#define HD3_FOCAL 112
#define HD3_EYE 165
#define HD3_HORIZON 34
typedef struct {int x,y,z;} Hd3;
typedef struct {int x,y;} Hd3Screen;
typedef struct {int x;} Hd3Camera;
#include "hd_poly3d_scale.inc"
static inline int hd3_project(Hd3Camera c,Hd3 v,Hd3Screen *out){
 if(v.z<HD3_NEAR||v.z>HD3_FAR||v.x<-1024||v.x>1024||v.y<-1024||v.y>1024)return 0;
 int k=hd3_scale[v.z-HD3_NEAR];
 out->x=120+(v.x-c.x)*k/4096;
 out->y=HD3_HORIZON+(HD3_EYE-v.y)*k/4096;
 return 1;
}
/* Convex screen polygon scan conversion. Each edge divides once; all
   per-row work is bounded addition, comparison and an aligned span fill. */
static void hd3_screen_poly(uint8_t *p,const Hd3Screen *v,unsigned n,unsigned ink){
 struct {int first,last,x,step;} e[8];
 unsigned used=0;int top=HD_H,bottom=0;
 if(n<3u||n>8u)return;
 for(unsigned i=0;i<n;i++){
  Hd3Screen a=v[i],b=v[(i+1u)%n];
  if(a.y>b.y){Hd3Screen t=a;a=b;b=t;}
  if(a.y==b.y||b.y<=0||a.y>=HD_H)continue;
  int step=(b.x-a.x)*256/(b.y-a.y);
  int first=a.y<0?0:a.y,last=b.y>HD_H?HD_H:b.y;
  e[used].first=first;e[used].last=last;
  e[used].x=a.x*256+step*(first-a.y);e[used].step=step;used++;
  if(first<top)top=first;
  if(last>bottom)bottom=last;
 }
 for(int y=top;y<bottom;y++){
  int lo=0x7fffffff,hi=-0x7fffffff;
  for(unsigned i=0;i<used;i++)if(y>=e[i].first&&y<e[i].last){
   int x=e[i].x;if(x<lo)lo=x;if(x>hi)hi=x;e[i].x+=e[i].step;
  }
  if(lo<=hi){int x=lo/256,right=hi/256;hd_rect(p,x,y,right-x+1,1,ink);}
 }
}
static inline int hd3_facing(const Hd3Screen *q){
 return (q[1].x-q[0].x)*(q[2].y-q[0].y)-(q[1].y-q[0].y)*(q[2].x-q[0].x)<0;
}
static void hd3_quad(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,Hd3 d,Hd3 e,unsigned ink){
 Hd3 v[4]={a,b,d,e};Hd3Screen q[4];
 for(unsigned i=0;i<4u;i++)if(!hd3_project(c,v[i],q+i))return;
 hd3_screen_poly(p,q,4u,ink);
}
/* Eight-sided tapered solid: lower/upper rings can move independently.
   This gives connected, bevelled bodies and bending limbs rather than
   textured rectangles or pasted sprites. Only camera-facing faces draw. */
static void hd3_solid(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,int aw,int ad,int bw,int bd,
                      unsigned main,unsigned dark,unsigned light){
 static const int8_t ring[8][2]={{-1,-2},{1,-2},{2,-1},{2,1},{1,2},{-1,2},{-2,1},{-2,-1}};
 Hd3Screen v[16],q[8];
 if(a.y>b.y){Hd3 t=a;a=b;b=t;int k=aw;aw=bw;bw=k;k=ad;ad=bd;bd=k;}
 if(a.y==b.y)b.y++;
 for(unsigned i=0;i<8u;i++){
  Hd3 x={a.x+ring[i][0]*aw/2,a.y,a.z+ring[i][1]*ad/2};
  Hd3 y={b.x+ring[i][0]*bw/2,b.y,b.z+ring[i][1]*bd/2};
  if(!hd3_project(c,x,v+i)||!hd3_project(c,y,v+i+8u))return;
 }
 for(unsigned i=0;i<8u;i++){
  unsigned j=(i+1u)&7u;q[0]=v[i];q[1]=v[j];q[2]=v[j+8u];q[3]=v[i+8u];
  if(hd3_facing(q))hd3_screen_poly(p,q,4u,i==0u?main:i<4u?dark:light);
 }
 for(unsigned i=0;i<8u;i++)q[i]=v[i+8u];
 if(hd3_facing(q))hd3_screen_poly(p,q,8u,light);
}
static inline void hd3_line(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,unsigned ink){
 Hd3Screen x,y;if(hd3_project(c,a,&x)&&hd3_project(c,b,&y))hd_line(p,x.x,x.y,y.x,y.y,ink);
}
