#pragma once
#include "hd_canvas.h"
#include "hd_projection.h"
#include "hd_matrix_q14.h"
#include "hd_mesh_math.h"
#include "hd_battle_location.h"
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
typedef struct {int x;int16_t c,s,sx,sy;uint16_t scale;int16_t street_depth;} Hd3Camera;
#include "hd_poly3d_scale.inc"
#include "hd_mesh_recip.inc"
static inline Hd3Camera hd3_camera(int x,unsigned yaw){
 return (Hd3Camera){.x=x,.c=(int16_t)hd14_sin(yaw+64u),.s=(int16_t)hd14_sin(yaw)};
}
static inline Hd3Camera hd3_street_camera(void){
 Hd3Camera c=hd3_camera(HD_BATTLE_SIDE,0);c.street_depth=HD_BATTLE_DEPTH_BIAS;return c;
}
static inline Hd3Camera hd3_anchor(int sx,int sy,unsigned scale,unsigned yaw){
 Hd3Camera c=hd3_camera(0,yaw);c.sx=(int16_t)sx;c.sy=(int16_t)sy;c.scale=(uint16_t)scale;return c;
}
static inline Hd3 hd3_view(Hd3Camera c,Hd3 v){
 int pivot=c.scale?256:0;v.x-=c.x;v.z-=pivot;
 if(c.c||c.s)v=hd14_rotate_y(v,c.c,c.s);
 v.z+=pivot+c.street_depth;return v;
}
static inline int hd3_project_view(Hd3Camera c,Hd3 v,Hd3Screen *out){
 if(v.z<HD3_NEAR||v.z>HD3_FAR||v.x<-2048||v.x>2048||v.y<-2048||v.y>2048)return 0;
 if(c.street_depth){
  int nx=v.x*HD_BATTLE_FOCAL,ny=HD_BATTLE_GROUND_PRODUCT-v.y*HD_BATTLE_FOCAL;
  unsigned inv=hd_mesh_recip[v.z-HD3_NEAR];
  out->x=120+(hd_mesh_abs(nx)<262144u?hd_mesh_divide(nx,(unsigned)v.z,inv):nx/v.z);
  out->y=HD_BATTLE_HORIZON+(hd_mesh_abs(ny)<262144u?hd_mesh_divide(ny,(unsigned)v.z,inv):ny/v.z);
 }else if(c.scale){
  /* Existing anchored town meshes use scale <=115. Q18 division is
     exact after one correction for |numerator| < 262144; retain the
     general signed divide for other anchor-camera clients. */
  int nx=v.x*(int)c.scale,ny=v.y*(int)c.scale;
  if(c.scale<=115u){
   unsigned inv=hd_mesh_recip[v.z-HD3_NEAR];
   out->x=c.sx+hd_mesh_divide(nx,(unsigned)v.z,inv);
   out->y=c.sy-hd_mesh_divide(ny,(unsigned)v.z,inv);
  }else{out->x=c.sx+nx/v.z;out->y=c.sy-ny/v.z;}
 }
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
#include "hd_edge_steps.inc"
/* Reuse the active edges until the next vertex row. In the ordinary
   two-edge case there is no all-edge search on every scanline. */
static __attribute__((noinline,unused)) void hd3_screen_poly(uint8_t *p,const Hd3Screen *v,unsigned n,unsigned ink){
 struct {int first,last,x,step;} e[HD3_CLIP_VERTS];
 unsigned used=0;int top=HD_H,bottom=0;
 if(n<3u||n>HD3_CLIP_VERTS)return;
 for(unsigned i=0;i<n;i++){
  Hd3Screen a=v[i],b=v[i+1u==n?0u:i+1u];
  if(a.y>b.y){Hd3Screen t=a;a=b;b=t;}
  if(a.y==b.y||b.y<=0||a.y>=HD_H)continue;
  int step=hd3_step(b.x-a.x,b.y-a.y);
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
 if(cull){int area=0;for(unsigned i=0;i<n;i++){unsigned j=i+1u==n?0u:i+1u;area+=q[i].x*q[j].y-q[j].x*q[i].y;}if(area>=0)return;}
 hd3_screen_poly(p,q,n,ink);
}
static inline void hd3_quad(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,Hd3 d,Hd3 e,unsigned ink){
 Hd3 v[4]={hd3_view(c,a),hd3_view(c,b),hd3_view(c,d),hd3_view(c,e)};Hd3Screen q[4];
 for(unsigned i=0;i<4u;i++)if(!hd3_project_view(c,v[i],q+i)){hd3_face_view(p,c,v,4u,ink,0);return;}
 hd3_screen_poly(p,q,4u,ink);
}
/* Paint a bevelled prism with two eight-vertex rings. Horizontal solids
   keep their original side/top culling. Oriented limbs also close their
   lower cap; their faces use full signed area for edge-on degeneracies. */
static const int8_t hd3_ring[8][2]={{-1,-2},{1,-2},{2,-1},{2,1},{1,2},{-1,2},{-2,1},{-2,-1}};
static inline int hd3_polygon_facing(const Hd3Screen *q,unsigned n){
 int area=0;
 for(unsigned i=0;i<n;i++){unsigned j=i+1u==n?0u:i+1u;area+=q[i].x*q[j].y-q[j].x*q[i].y;}
 return area<0;
}
/* Native, on-screen fighter faces are usually only a few rows high.
   Each edge walks once. Taking both row extrema also handles the one-pixel
   non-convexities introduced by integer projection. Larger/clipped faces
   continue through the general active-edge renderer. The canvas is EWRAM. */
static __attribute__((noinline,unused)) void hd3_prism_face(uint8_t *p,const Hd3Screen *v,unsigned n,unsigned ink){
 enum { ROWS=32 };
 int top=v[0].y,bottom=top;
 for(unsigned i=0;i<n;i++){
  if((unsigned)v[i].x>=HD_W){hd3_screen_poly(p,v,n,ink);return;}
  if(v[i].y<top)top=v[i].y;
  if(v[i].y>bottom)bottom=v[i].y;
 }
 if(top<0||bottom>HD_H||bottom-top>ROWS){hd3_screen_poly(p,v,n,ink);return;}
 int rows=bottom-top;
 if(!rows)return;
 uint8_t lo[ROWS],hi[ROWS];
 for(int i=0;i<rows;i++){lo[i]=255;hi[i]=0;}
 Hd3Screen previous=v[n-1u];
 for(unsigned i=0;i<n;i++){
  Hd3Screen a=previous,b=v[i];previous=b;
  if(a.y==b.y)continue;
  if(a.y>b.y){Hd3Screen t=a;a=b;b=t;}
  int step=hd3_step(b.x-a.x,b.y-a.y),x=a.x*256;
  for(int row=a.y-top;row<b.y-top;row++,x+=step){
   unsigned edge=(unsigned)x>>8;
   if(edge<lo[row])lo[row]=(uint8_t)edge;
   if(edge>hi[row])hi[row]=(uint8_t)edge;
  }
 }
 uint8_t *row=p+top*HD_W;
 typedef uint16_t Hd3Half __attribute__((may_alias));
 unsigned pair=(ink&255u)*257u;
 for(int i=0;i<rows;i++,row+=HD_W){
  int width=hi[i]-lo[i]+1;
  if(width<=0)continue;
  uint8_t *out=row+lo[i];
  if((uintptr_t)out&1u){*out++=(uint8_t)ink;width--;}
  while(width>=2){*(volatile Hd3Half *)(void *)out=(Hd3Half)pair;out+=2;width-=2;}
  if(width)*out=(uint8_t)ink;
 }
}
/* For a four-vertex polygon, the cross product of its diagonals is
   exactly its doubled signed area, including non-planar projected quads. */
static inline int hd3_side_visible(Hd3Screen a,Hd3Screen b,Hd3Screen c,Hd3Screen d,int closed){
 if(closed)return (c.x-a.x)*(d.y-b.y)-(c.y-a.y)*(d.x-b.x)<0;
 return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x)<0;
}
static __attribute__((noinline,unused)) void hd3_prism_projected(uint8_t *p,const Hd3Screen v[16],
                                    unsigned main,unsigned dark,unsigned light,int closed){
 for(unsigned i=0;i<8u;i++){
  unsigned j=(i+1u)&7u;
  if(hd3_side_visible(v[i],v[j],v[j+8u],v[i+8u],closed)){
   Hd3Screen q[4]={v[i],v[j],v[j+8u],v[i+8u]};
   hd3_prism_face(p,q,4u,i==0u?main:i<4u?dark:light);
  }
 }
 if(closed?hd3_polygon_facing(v+8,8u):hd3_facing(v+8))
  hd3_prism_face(p,v+8,8u,light);
 if(closed){
  Hd3Screen bottom[8];
  for(unsigned k=0;k<8u;k++)bottom[k]=v[7u-k];
  if(hd3_polygon_facing(bottom,8u))hd3_prism_face(p,bottom,8u,dark);
 }
}
static __attribute__((noinline,unused)) void hd3_prism(uint8_t *p,Hd3Camera c,const Hd3 v[16],
                           unsigned main,unsigned dark,unsigned light,int closed){
 Hd3Screen projected[16];unsigned k=0;
 for(;k<16u;k++)if(!hd3_project_view(c,v[k],projected+k))break;
 if(k==16u){hd3_prism_projected(p,projected,main,dark,light,closed);return;}
 for(unsigned i=0;i<(closed?10u:9u);i++){
  Hd3 face[8];unsigned n=i>=8u?8u:4u;
  if(i==8u){for(k=0;k<8u;k++)face[k]=v[k+8u];}
  else if(i==9u){for(k=0;k<8u;k++)face[k]=v[7u-k];}
  else{unsigned j=(i+1u)&7u;face[0]=v[i];face[1]=v[j];face[2]=v[j+8u];face[3]=v[i+8u];}
  hd3_face_view(p,c,face,n,i==0u?main:i<4u||i==9u?dark:light,1);
 }
}
/* The cardinal street camera translates each endpoint once. A bounded
   prism can project directly without staging sixteen view-space vertices.
   Keep the original clipped path for other cameras and models. */
static inline int hd3_street_span(Hd3Camera c,Hd3 at,int radius){
 int z=at.z+c.street_depth;
 return (unsigned)radius<=64u&&hd_mesh_abs(at.x-c.x)<=960u&&hd_mesh_abs(at.y)<=960u&&
        z>=HD3_NEAR+radius&&z<=HD3_FAR-radius;
}
static inline int hd3_cardinal_street(Hd3Camera c){
 return c.street_depth&&!c.scale&&!c.s&&c.c==HD14_ONE;
}
static inline Hd3Screen hd3_street_point(int x,int y,int z){
 unsigned inv=hd_mesh_recip[z-HD3_NEAR];
 return (Hd3Screen){120+hd_mesh_divide(x*HD_BATTLE_FOCAL,(unsigned)z,inv),
         HD_BATTLE_HORIZON+hd_mesh_divide(HD_BATTLE_GROUND_PRODUCT-y*HD_BATTLE_FOCAL,(unsigned)z,inv)};
}
static inline void hd3_street_pair(int x,int width,int ny,int z,Hd3Screen *l,Hd3Screen *r){
 unsigned inv=hd_mesh_recip[z-HD3_NEAR];
 l->y=r->y=HD_BATTLE_HORIZON+hd_mesh_divide(ny,(unsigned)z,inv);
 l->x=120+hd_mesh_divide((x-width)*HD_BATTLE_FOCAL,(unsigned)z,inv);
 r->x=120+hd_mesh_divide((x+width)*HD_BATTLE_FOCAL,(unsigned)z,inv);
}
static inline void hd3_street_ring(Hd3Camera c,Hd3 at,int w,int d,Hd3Screen *q){
 int x=at.x-c.x,z=at.z+c.street_depth,ny=HD_BATTLE_GROUND_PRODUCT-at.y*HD_BATTLE_FOCAL;
 hd3_street_pair(x,w/2,ny,z-d,q+0,q+1);
 hd3_street_pair(x,w,ny,z-d/2,q+7,q+2);
 hd3_street_pair(x,w,ny,z+d/2,q+6,q+3);
 hd3_street_pair(x,w/2,ny,z+d,q+5,q+4);
}
/* Live ring camera: retain the low Q14 fractions at the joint origin
   before adding a vertex offset, then round only the combined position. */
typedef struct {int x,z;} Hd3YawOrigin;
static inline Hd3YawOrigin hd3_yaw_origin(Hd3Camera c,Hd3 a){
 int x=a.x-c.x;return (Hd3YawOrigin){x*c.c-a.z*c.s,x*c.s+a.z*c.c};
}
static inline int hd3_yaw_inside(Hd3YawOrigin q,int r){
 int z=hd14_rescale(q.z);
 return hd_mesh_abs(hd14_rescale(q.x))<=2048u-(unsigned)r&&z>=HD3_NEAR+r&&z<=HD3_FAR-r;
}
static inline Hd3Screen hd3_yaw_pixel(int x,int y,int z){
 int scale=hd3_scale[hd14_rescale(z)-HD3_NEAR];
 return (Hd3Screen){120+hd14_rescale(x)*scale/4096,HD3_HORIZON+(HD3_EYE-y)*scale/4096};
}
static inline void hd3_yaw_pair(Hd3YawOrigin q,int y,int wx,int wz,int dx,int dz,Hd3Screen *l,Hd3Screen *r){
 int x=q.x+dx,z=q.z+dz;
 *l=hd3_yaw_pixel(x-wx,y,z-wz);
 *r=hd3_yaw_pixel(x+wx,y,z+wz);
}
static inline void hd3_yaw_ring(Hd3Camera c,Hd3YawOrigin at,int y,int w,int d,Hd3Screen *q){
 int wx=c.c*w,wz=c.s*w,dx=-c.s*d,dz=c.c*d;
 int hx=c.c*(w/2),hz=c.s*(w/2),sx=-c.s*(d/2),sz=c.c*(d/2);
 hd3_yaw_pair(at,y,hx,hz,-dx,-dz,q+0,q+1);
 hd3_yaw_pair(at,y,wx,wz,-sx,-sz,q+7,q+2);
 hd3_yaw_pair(at,y,wx,wz,sx,sz,q+6,q+3);
 hd3_yaw_pair(at,y,hx,hz,dx,dz,q+5,q+4);
}
/* Original horizontal solid remains the same geometry and face order. */
static __attribute__((noinline,unused)) void hd3_solid(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,int aw,int ad,int bw,int bd,
                      unsigned main,unsigned dark,unsigned light){
 Hd3 v[16];
 if(a.y>b.y){Hd3 t=a;a=b;b=t;int k=aw;aw=bw;bw=k;k=ad;ad=bd;bd=k;}
 if(a.y==b.y)b.y++;
 if(hd3_cardinal_street(c)&&(unsigned)aw<=64u&&(unsigned)bw<=64u&&
    hd3_street_span(c,a,ad)&&hd3_street_span(c,b,bd)){
  Hd3Screen q[16];hd3_street_ring(c,a,aw,ad,q);hd3_street_ring(c,b,bw,bd,q+8);
  hd3_prism_projected(p,q,main,dark,light,0);return;
 }
 if(!c.street_depth&&!c.scale&&(c.c||c.s)&&(unsigned)aw<=64u&&(unsigned)bw<=64u&&
    (unsigned)ad<=64u&&(unsigned)bd<=64u&&hd_mesh_abs(a.y)<=2048u&&hd_mesh_abs(b.y)<=2048u){
  Hd3YawOrigin lo=hd3_yaw_origin(c,a),hi=hd3_yaw_origin(c,b);
  if(hd3_yaw_inside(lo,aw+ad)&&hd3_yaw_inside(hi,bw+bd)){
   Hd3Screen q[16];hd3_yaw_ring(c,lo,a.y,aw,ad,q);hd3_yaw_ring(c,hi,b.y,bw,bd,q+8);
   hd3_prism_projected(p,q,main,dark,light,0);return;
  }
 }
 for(unsigned i=0;i<8u;i++){
  Hd3 x={a.x+hd3_ring[i][0]*aw/2,a.y,a.z+hd3_ring[i][1]*ad/2};
  Hd3 y={b.x+hd3_ring[i][0]*bw/2,b.y,b.z+hd3_ring[i][1]*bd/2};
  v[i]=hd3_view(c,x);v[i+8u]=hd3_view(c,y);
 }
 hd3_prism(p,c,v,main,dark,light,0);
}
/* Real transverse rings avoid the collapsed silhouette of horizontal
   fists/forearms. Share the endpoints of adjacent segments. */
static __attribute__((noinline,unused)) void hd3_limb(uint8_t *p,Hd3Camera c,Hd3 a,Hd3 b,int aw,int bw,
                     unsigned main,unsigned dark,unsigned light){
 HdMeshVector u,w,delta={b.x-a.x,b.y-a.y,b.z-a.z};Hd3 v[16];
 if(aw<1||aw>32||bw<1||bw>32||!hd_mesh_basis(delta,&u,&w))return;
 for(unsigned i=0;i<8u;i++){
  HdMeshVector lo=hd_mesh_offset(u,w,hd3_ring[i][0],hd3_ring[i][1],aw);
  HdMeshVector hi=hd_mesh_offset(u,w,hd3_ring[i][0],hd3_ring[i][1],bw);
  v[i]=hd3_view(c,(Hd3){a.x+lo.x,a.y+lo.y,a.z+lo.z});
  v[i+8u]=hd3_view(c,(Hd3){b.x+hi.x,b.y+hi.y,b.z+hi.z});
 }
 hd3_prism(p,c,v,main,dark,light,1);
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
