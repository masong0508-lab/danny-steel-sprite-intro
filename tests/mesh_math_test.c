#include "hd_mesh_math.h"
#include <assert.h>
#include <stdio.h>
static int dot(HdMeshVector a,HdMeshVector b){return a.x*b.x+a.y*b.y+a.z*b.z;}
int main(void){
 unsigned long long divisions=0;
 for(unsigned z=64;z<=512;z++){
  unsigned reciprocal=(1u<<18)/z;
  for(int n=0;n<=2048*115;n++){
   assert(hd_mesh_divide(n,z,reciprocal)==n/(int)z);
   assert(hd_mesh_divide(-n,z,reciprocal)==-n/(int)z);divisions+=2;
  }
 }
 unsigned bases=0;
 for(int x=-64;x<=64;x+=4)for(int y=-64;y<=64;y+=4)for(int z=-64;z<=64;z+=4){
  HdMeshVector a={x,y,z},u,v;
  if(!x&&!y&&!z){assert(!hd_mesh_basis(a,&u,&v));continue;}
  assert(hd_mesh_basis(a,&u,&v));
  assert(dot(u,u)>=64000&&dot(u,u)<=68000);
  assert(dot(v,v)>=64000&&dot(v,v)<=68000);
  assert(hd_mesh_abs(dot(u,v))<=600u);
  assert(hd_mesh_abs(dot(a,u))<=256u);
  assert(hd_mesh_abs(dot(a,v))<=512u);
  HdMeshVector orientation=hd_mesh_cross(u,v);
  assert(dot(orientation,a)<0);
  for(int w=3;w<=12;w+=3){HdMeshVector p=hd_mesh_offset(u,v,1,2,w);assert(hd_mesh_abs(dot(p,a))<=256u);}
  bases++;
 }
 printf("Mesh math: %llu exact signed divisions; %u perpendicular limb frames\n",divisions,bases);
}
