#pragma once
#include "hd_canvas.h"
#include "hd_projection.h"
#include "hd_matrix_q14.h"
/* Camera-space depth clipping and bounded convex scanline painting.
   No heap, second framebuffer, or per-pixel depth allocation. */
#define HD3_NEAR 64
#define HD3_FAR 512
#define HD3_FOCAL 112
#define HD3_EYE 165
#define HD3_HORIZON 34
#define HD3_CLIP_VERTS 12u
typedef struct {int x,y;} Hd3Screen;
/* Zero initialization retains the original combat projection. An anchor
   camera projects a local mesh at the city renderer's existing ground
   point and apparent height; its depth pivot is 256 model units. */
typedef struct {int x;int16_t c,s,sx,sy;uint16_t scale;} Hd3Camera;
#include "hd_poly3d_scale.inc"
static inline Hd3Camera hd3_camera(int x,unsigned yaw){
 return (Hd3Camera){.x=x,.c=(int16_t)hd14_sin(yaw+64u),.s=(int16_t)hd14_sin(yaw)};
}
static inline Hd3Camera hd3_anchor(int sx,int sy,unsigned scale,unsigned yaw){
 Hd3Camera c=hd3_camera(0,yaw);c.sx=(int16_t)sx;c.sy=(int16_t)sy;c.scale=(uint16_t)scale;return c;
}
static inline Hd3 hd3_view(Hd3Camera c,Hd3 v){
 int pivot=c.scale?256:0;v.x-=c.x;v.z-=pivot;
 if(c.c||c.s)v=hd14_rotate_y(v,c.c,c.s);
 v.z+=pivot;return v;
}
static inline int hd3_project_view(Hd3Camera c,Hd3 v,Hd3Screen *out){
 if(v.z<HD3_NEAR||v.z>HD3_FAR||v.x<-2048||v.x>2048||v.y<-2048||v.y>2048)return 0;
 if(c.scale){out->x=c.sx+v.x*(int)c.scale/v.z;out->y=c.sy-v.y*(int)c.scale/v.z;}
 else{
  int k=hd3_scale[v.z-HD3_NEAR];
  out->x=120+v.x*k/4096;out->y=HD3_HORIZON+(HD3_EYE-v.y)*k/4096;
 }
 return 1;
}
static inline int hd3_project(Hd3Camera c,Hd3 v,Hd3Screen *out){return hd3_project_view(c,hd3_view(c,v),out);}
/* Canonical low-z endpoint gives adjacent faces identical intersections
   even when they traverse their shared edge in opposite directions. */
static inline Hd3 hd3_depth_cross(Hd3 a,Hd3 b,int z){
 if(a.z>b.z){Hd3 v=a;a=b;b=v;}
 int n=z-a.z,d=b.z-a.z;
 return (Hd3){a.x+(b.x-a.x)*n/d,a.y+(b.y-a.y)*n/d,z};
}
static inline unsigned hd3_clip_plane(const Hd3 *in,unsigned n,Hd3 *out,int z,int near){
 unsigned used=0;if(!n||n>HD3_CLIP_VERTS)return 0;
 Hd3 a=in[n-1u];int ai=near?a.z>=z:a.z<=z;
 for(unsigned i=0;i<n;i++){
  Hd3 b=in[i];int bi=near?b.z>=z:b.z<=z;
  /* Do not emit a duplicate when a crossing lands exactly on a vertex. */
  if(ai!=bi&&a.z!=z&&b.z!=z){if(used==HD3_CLIP_VERTS)return 0;out[used++]=hd3_depth_cross(a,b,z);}
  if(bi){if(used==HD3_CLIP_VERTS)return 0;out[used++]=b;}
  a=b;ai=bi;
 }
 return used;
}
/* Reuse the active edges until the next vertex row. In the ordinary
   two-edge case there is no all-edge search on every scanline. */
static __attribute__((noinline,unused)) void hd3_screen_poly(uint8_t *p,const Hd3Screen *v,unsigned n,unsigned ink){
 struct {int first,last,x,step;} e[HD3_CLIP_VERTS];
 unsigned used=0;int top=HD_H,bottom=0;
 if(n<3u||n>HD3_CLIP_VERTS)return;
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
 for(int y=top;y<bottom;){
  unsigned active[HD3_CLIP_VERTS],count=0;int until=bottom;
  for(unsigned i=0;i<used;i++){
   if(e[i].first>y){if(e[i].first<until)until=e[i].first;continue;}
   if(e[i].last<=y)continue;
   active[count++]=i;if(e[i].last<until)until=e[i].last;
  }
  if(count==2u){
   unsigned a=active[0],b=active[1];int x=e[a].x,r=e[b].x;
   for(;y<until;y++){
    int l=(x<r?x:r)/256,h=(x<r?r:x)/256;
    if(h>=0&&l<HD_W)hd_rect(p,l,y,h-l+1,1,ink);
    x+=e[a].step;r+=e[b].step;
   }
   e[a].x=x;e[b].x=r;
  }else for(;y<until;y++){
   int lo=0x7fffffff,hi=-0x7fffffff;
   for(unsigned j=0;j<count;j++){
    unsigned i=active[j];int x=e[i].x;if(x<lo)lo=x;if(x>hi)hi=x;e[i].x+=e[i].step;
   }
   if(lo<=hi&&hi/256>=0&&lo/256<HD_W)hd_rect(p,lo/256,y,hi/256-lo/256+1,1,ink);
  }
 }
}
static inline int hd3_facing(const Hd3Screen *q){
 return (q[1].x-q[0].x)*(q[2].y-q[0].y)-(q[1].y-q[0].y)*(q[2].x-q[0].x)<0;
}
static __attribute__((noinline,unused)) void hd3_face_view(uint8_t *p,Hd3Camera c,const Hd3 *v,unsigned n,unsigned ink,int cull){
 Hd3 a[HD3_CLIP_VERTS],b[HD3_CLIP_VERTS];Hd3Screen q[HD3_CLIP_VERTS];
 n=hd3_clip_plane(v,n,a,HD3_NEAR,1);if(n<3u)return;
 n=hd3_clip_plane(a,n,b,HD3_FAR,0);if(n<3u)return;
 for(unsigned i=0;i<n;i++)if(!hd3_project_view(c,b[i],q+i))return;
 if(cull){int area=0;for(unsigned i=0;i<n;i++){unsigned j=(i+1u)%n;area+=q[i].x*q[j].y-q[j].x*q[i].y;}if(area>=0)return;}
 hd3_screen_poly(p,q,n,ink);
}
static inline void hd3_quad(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,Hd3 d,Hd3 e,unsigned ink){
 Hd3 v[4]={hd3_view(c,a),hd3_view(c,b),hd3_view(c,d),hd3_view(c,e)};Hd3Screen q[4];
 for(unsigned i=0;i<4u;i++)if(!hd3_project_view(c,v[i],q+i)){hd3_face_view(p,c,v,4u,ink,0);return;}
 hd3_screen_poly(p,q,4u,ink);
}
/* Transform all 16 vertices once. Cache projected vertices on the common
   in-frustum path; only boundary-crossing faces need polygon clipping. */
static __attribute__((noinline,unused)) void hd3_solid(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,int aw,int ad,int bw,int bd,
                      unsigned main,unsigned dark,unsigned light){
 static const int8_t ring[8][2]={{-1,-2},{1,-2},{2,-1},{2,1},{1,2},{-1,2},{-2,1},{-2,-1}};
 Hd3 v[16],face[8];Hd3Screen projected[16],q[8];int inside=1;
 if(a.y>b.y){Hd3 t=a;a=b;b=t;int k=aw;aw=bw;bw=k;k=ad;ad=bd;bd=k;}
 if(a.y==b.y)b.y++;
 for(unsigned i=0;i<8u;i++){
  Hd3 x={a.x+ring[i][0]*aw/2,a.y,a.z+ring[i][1]*ad/2};
  Hd3 y={b.x+ring[i][0]*bw/2,b.y,b.z+ring[i][1]*bd/2};
  v[i]=hd3_view(c,x);v[i+8u]=hd3_view(c,y);
  if(!hd3_project_view(c,v[i],projected+i)||!hd3_project_view(c,v[i+8u],projected+i+8u))inside=0;
 }
 for(unsigned i=0;i<9u;i++){
  unsigned ids[8],n=i==8u?8u:4u,ink=i==0u?main:i<4u?dark:light;
  if(i==8u){for(unsigned k=0;k<8u;k++)ids[k]=k+8u;}
  else{unsigned j=(i+1u)&7u;ids[0]=i;ids[1]=j;ids[2]=j+8u;ids[3]=i+8u;}
  if(inside){for(unsigned k=0;k<n;k++)q[k]=projected[ids[k]];if(hd3_facing(q))hd3_screen_poly(p,q,n,ink);}
  else{for(unsigned k=0;k<n;k++)face[k]=v[ids[k]];hd3_face_view(p,c,face,n,ink,1);}
 }
}
static inline void hd3_line(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,unsigned ink){
 a=hd3_view(c,a);b=hd3_view(c,b);
 if((a.z<HD3_NEAR&&b.z<HD3_NEAR)||(a.z>HD3_FAR&&b.z>HD3_FAR))return;
 if(a.z<HD3_NEAR)a=hd3_depth_cross(a,b,HD3_NEAR);
 if(b.z<HD3_NEAR)b=hd3_depth_cross(a,b,HD3_NEAR);
 if(a.z>HD3_FAR)a=hd3_depth_cross(a,b,HD3_FAR);
 if(b.z>HD3_FAR)b=hd3_depth_cross(a,b,HD3_FAR);
 Hd3Screen x,y;if(hd3_project_view(c,a,&x)&&hd3_project_view(c,b,&y))hd_line(p,x.x,x.y,y.x,y.y,ink);
}
