#include "hd_world_mesh.h"
#include "hd_limb_shape.h"
#include "hd_limb_shapes.inc"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
/* Scalar pre-change edge walk, independent of the new active-edge loop. */
static void reference(uint8_t *p,const Hd3Screen *q,unsigned n){
 for(int y=0;y<HD_H;y++){
  int lo=2147483647,hi=-2147483647;
  for(unsigned i=0;i<n;i++){
   Hd3Screen a=q[i],b=q[(i+1u)%n];
   if(a.y>b.y){Hd3Screen t=a;a=b;b=t;}
   if(a.y==b.y||y<a.y||y>=b.y)continue;
   int x=a.x*256+((b.x-a.x)*256/(b.y-a.y))*(y-a.y);
   if(x<lo)lo=x;
   if(x>hi)hi=x;
  }
  if(lo<=hi)hd_rect(p,lo/256,y,hi/256-lo/256+1,1,HD_GOLD);
 }
}
static struct {uint8_t pre[32],p[HD_BYTES],post[32];} shot;
static uint8_t want[HD_BYTES];
static void reset(void){memset(&shot,0xa5,sizeof shot);memset(shot.p,HD_ROAD,HD_BYTES);}
static void guards(void){for(unsigned i=0;i<32u;i++)assert(shot.pre[i]==0xa5&&shot.post[i]==0xa5);}
static int abs_i(int n){return n<0?-n:n;}
int main(void){
 /* A Q14 multiply-accumulate drops its low 14 bits once, including on
    negative nonintegral products. Check the entire signed input domain
    at its limits as well as values immediately around zero and one. */
 static const int accumulators[]={INT_MIN,INT_MIN+1,-32769,-16385,-16384,-16383,
                                  -1,0,1,16383,16384,16385,INT_MAX-1,INT_MAX};
 for(unsigned i=0;i<sizeof accumulators/sizeof accumulators[0];i++){
  int64_t n=accumulators[i];
  int expect=(int)(n>=0?n/16384:-((-n+16383)/16384));
  assert(hd14_rescale((int)n)==expect);
 }

 /* Verify every cached axis against the source cross-section and every
    open-addressed lookup, so the live fallback remains interchangeable. */
 unsigned shapes=sizeof hd_limb_shapes/sizeof hd_limb_shapes[0];
 for(unsigned i=0;i<shapes;i++){
  const HdLimbShape *shape=&hd_limb_shapes[i];uint32_t key=shape->key;
  HdMeshVector axis={(int)(key&255u)-128,(int)((key>>8)&255u)-128,(int)((key>>16)&255u)-128},u,v;
  unsigned slot=hd_limb_slot(key),probes=0;
  while(hd_limb_slots[slot]!=i+1u){
   assert(hd_limb_slots[slot]&&++probes<HD_LIMB_SLOTS);slot=(slot+1u)&(HD_LIMB_SLOTS-1u);
  }
  assert(hd_mesh_basis(axis,&u,&v));
  for(unsigned j=0;j<16u;j++){
   HdMeshVector exact=hd_mesh_offset(u,v,hd3_ring[j&7u][0],hd3_ring[j&7u][1],(int)(key>>24)-(int)(j>>3));
   HdLimbOffset baked=shape->offsets[j];
   assert(baked.x==exact.x&&baked.y==exact.y&&baked.z==exact.z);
  }
 }
 for(int dy=1;dy<64;dy++)for(int dx=-64;dx<=64;dx++)
  assert(hd3_step(dx,dy)==dx*256/dy);
 /* Jagged, flat and folded polygons occur after subpixel vertices project
    to the same screen row. Compare native small spans with scalar edges. */
 unsigned seed=0xf7139u;
 for(unsigned t=0;t<1024u;t++){
  Hd3Screen q[8];unsigned n=t&1u?4u:8u;
  for(unsigned j=0;j<n;j++){
   seed=seed*1664525u+1013904223u;q[j].x=(int)((seed>>24)&31u)+(int)(t%245u)-8;
   seed=seed*1664525u+1013904223u;q[j].y=(int)((seed>>24)&31u)+(int)(t%160u)-8;
  }
  reset();memset(want,HD_ROAD,sizeof want);reference(want,q,n);hd3_prism_face(shot.p,q,n,HD_GOLD);
  guards();assert(!memcmp(want,shot.p,HD_BYTES));
 }
 printf("Fighter geometry: %u exact ROM limb shapes and 1024 reference-equivalent native faces\n",shapes);
 unsigned rotations=0,polygons=0,props=0;
 for(unsigned z=HD3_NEAR;z<=HD3_FAR;z++){
  assert(hd_mesh_recip[z-HD3_NEAR]==(1u<<18)/z);
  for(unsigned scale=8;scale<=115;scale++){
   Hd3Camera c=hd3_anchor(120,125,scale,0);
   for(int x=-2048;x<=2048;x+=257){
    Hd3Screen q;Hd3 v={x,-x,(int)z};
    assert(hd3_project_view(c,v,&q));
    assert(q.x==120+x*(int)scale/(int)z&&q.y==125+x*(int)scale/(int)z);
   }
  }
 }
 /* Horizontal, vertical, diagonal and camera-clipped limb segments.
    Every nonzero segment must actually cover pixels at native size. */
 unsigned limbs=0;
 for(int dx=-32;dx<=32;dx+=16)for(int dy=-32;dy<=32;dy+=16)for(int dz=-32;dz<=32;dz+=16){
  if(!dx&&!dy&&!dz)continue;
  for(unsigned yaw=0;yaw<8u;yaw+=2u){
   reset();hd3_limb(shot.p,hd3_camera(0,yaw),(Hd3){0,100,200},(Hd3){dx,100+dy,200+dz},9,7,HD_RED,HD_RED_SHADE,HD_BRICK_LIT);
   guards();unsigned count=0;
   for(unsigned i=0;i<HD_BYTES;i++){assert(shot.p[i]>=32u&&shot.p[i]<64u);count+=shot.p[i]!=HD_ROAD;}
   assert(count>0);limbs++;
  }
 }
 assert(limbs==496u);
 printf("Oriented limb geometry: %u native clipped/palette-safe poses\n",limbs);
 for(unsigned angle=0;angle<256u;angle++){
  int c=hd14_sin(angle+64u),s=hd14_sin(angle);
  Hd14Matrix m=hd14_yaw(angle),identity=hd14_compose(m,hd14_yaw(256u-angle));
  assert(abs_i(identity.row[0][0]-HD14_ONE)<=3&&abs_i(identity.row[2][2]-HD14_ONE)<=3);
  assert(abs_i(identity.row[0][2])<=1&&abs_i(identity.row[2][0])<=1);
  for(int x=-256;x<=256;x+=64)for(int z=-256;z<=256;z+=64){
   Hd3 a=hd14_transform(m,(Hd3){x,7,z}),b=hd14_rotate_y((Hd3){x,7,z},c,s);
   assert(a.x==b.x&&a.y==7&&a.z==b.z);rotations++;
  }
 }
 for(int x=-180;x<=260;x+=20)for(int y=-70;y<=160;y+=10)for(int w=5;w<=90;w+=17){
  Hd3Screen q[]={{x,y},{x+w,y-7},{x+w+9,y+35},{x+w/2,y+52},{x-13,y+23}};
  reset();memset(want,HD_ROAD,sizeof want);reference(want,q,5);hd3_screen_poly(shot.p,q,5,HD_GOLD);
  guards();assert(!memcmp(want,shot.p,HD_BYTES));polygons++;
 }
 /* A triangle/quad across either depth plane survives; reversed edges
    must produce the same integer intersection. */
 Hd3 a={-30,120,20},b={35,80,128};Hd3 i=hd3_depth_cross(a,b,HD3_NEAR),j=hd3_depth_cross(b,a,HD3_NEAR);
 assert(i.x==j.x&&i.y==j.y&&i.z==HD3_NEAR);
 reset();hd3_quad(shot.p,hd3_camera(0,0),(Hd3){-25,140,32},(Hd3){25,140,128},(Hd3){25,100,128},(Hd3){-25,100,32},HD_GOLD);
 unsigned painted=0;for(unsigned k=0;k<HD_BYTES;k++)painted+=shot.p[k]==HD_GOLD;assert(painted>100);guards();
 reset();hd3_quad(shot.p,hd3_camera(0,0),(Hd3){-25,140,550},(Hd3){25,140,480},(Hd3){25,100,480},(Hd3){-25,100,550},HD_GOLD);
 painted=0;for(unsigned k=0;k<HD_BYTES;k++)painted+=shot.p[k]==HD_GOLD;assert(painted>5);guards();
 for(unsigned facing=0;facing<4u;facing++)for(int h=8;h<=115;h++)for(unsigned k=0;k<3u;k++){
  int radius=h*4/11+4;if(radius<8)radius=8;
  reset();assert(hd_world_mesh_draw(shot.p,120,125,h,"jui"[k],facing));guards();
  unsigned pixels=0;for(int y=0;y<HD_H;y++)for(int x=0;x<HD_W;x++)if(shot.p[y*HD_W+x]!=HD_ROAD){assert(x>=120-radius&&x<=120+radius&&y<=127);pixels++;}
  assert(pixels>0);props++;
 }
 unsigned instances=0;
 for(unsigned yaw=0;yaw<256u;yaw+=32u)for(unsigned k=0;k<3u;k++)
  for(unsigned scale=64;scale<=256u;scale+=64u){
   reset();Hd3Camera c=hd3_camera(0,yaw);
   assert(hd_world_mesh_instance(shot.p,c,"jui"[k],0,260,scale));guards();
   for(unsigned i=0;i<HD_BYTES;i++)assert(shot.p[i]>=32u&&shot.p[i]<64u);
   instances++;
  }
 assert(instances==96u);
 reset();assert(!hd_world_mesh_instance(shot.p,hd3_camera(0,0),'?',0,256,128u));guards();
 /* Unit instance must match the previous sorted anchored part sequence. */
 for(unsigned k=0;k<3u;k++){
  unsigned n;const HdMeshPart *p=hd_world_mesh_model("jui"[k],&n);
  Hd3Camera c=hd3_anchor(120,125,80,8);
  reset();memset(want,HD_ROAD,sizeof want);
  unsigned order[6];int depth[6];
  for(unsigned i=0;i<n;i++){
   int z=hd3_view(c,(Hd3){p[i].x,0,p[i].z}).z;
   unsigned j=i;while(j&&depth[j-1u]<z){order[j]=order[j-1u];depth[j]=depth[j-1u];j--;}
   order[j]=i;depth[j]=z;
  }
  for(unsigned j=0;j<n;j++){
   const HdMeshPart *m=&p[order[j]];
   hd3_solid(want,c,(Hd3){m->x,m->low,m->z},(Hd3){m->x,m->high,m->z},m->w,m->d,m->w,m->d,m->main,m->dark,m->light);
  }
  assert(hd_world_mesh_instance(shot.p,c,"jui"[k],0,256,256u));
  guards();assert(!memcmp(want,shot.p,HD_BYTES));
 }
 printf("World instances: %u guarded transformed meshes; exact old anchored part order retained\n",instances);
 printf("Q14: %u exact generic/fast transforms; %u scanline-equivalent polygons; %u guarded mesh prop views; near/far clipping passed\n",rotations,polygons,props);
 return 0;
}
