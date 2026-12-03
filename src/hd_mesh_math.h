#pragma once
#include <stdint.h>
/* Floor reciprocal at Q18. For 0 <= n < 2^18, the initial
   unsigned quotient is exact or one below the true quotient. */
static inline int hd_mesh_divide(int n,unsigned z,unsigned reciprocal){
 unsigned a=n<0?(unsigned)(-n):(unsigned)n;
 unsigned q=(a*reciprocal)>>18;
 if((q+1u)*z<=a)++q;
 return n<0?-(int)q:(int)q;
}
/* Original meshes use world units and Q8 transverse basis vectors.
   For a limb, choose a reference axis that cannot be nearly parallel
   to the segment. The two rings share the same perpendicular frame. */
typedef struct {int x,y,z;} HdMeshVector;
static inline unsigned hd_mesh_abs(int a){return (unsigned)(a<0?-a:a);}
static inline unsigned hd_mesh_isqrt(unsigned n){
 unsigned bit=1u<<30,r=0;
 while(bit>n)bit>>=2;
 while(bit){if(n>=r+bit){n-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}
 return r;
}
static inline HdMeshVector hd_mesh_cross(HdMeshVector a,HdMeshVector b){
 return (HdMeshVector){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
static inline HdMeshVector hd_mesh_unit(HdMeshVector a){
 /* Extra fractional precision prevents short segments from producing
    inflated radii. Inputs are bounded authored model offsets. */
 unsigned len=hd_mesh_isqrt((unsigned)(a.x*a.x+a.y*a.y+a.z*a.z)*256u);
 if(!len)return (HdMeshVector){0,0,0};
 return (HdMeshVector){a.x*4096/(int)len,a.y*4096/(int)len,a.z*4096/(int)len};
}
static inline int hd_mesh_basis(HdMeshVector delta,HdMeshVector *u,HdMeshVector *v){
 /* All battle limb differences fit in this range. Bound the public
    helper before products; do not accept arbitrary world coordinates. */
 if(hd_mesh_abs(delta.x)>256u||hd_mesh_abs(delta.y)>256u||hd_mesh_abs(delta.z)>256u)return 0;
 if(!delta.x&&!delta.y&&!delta.z)return 0;
 HdMeshVector axis=hd_mesh_unit(delta);
 HdMeshVector ref=hd_mesh_abs(axis.x)<=hd_mesh_abs(axis.z)?(HdMeshVector){1,0,0}:(HdMeshVector){0,0,1};
 *u=hd_mesh_unit(hd_mesh_cross(axis,ref));
 HdMeshVector normal=hd_mesh_cross(*u,axis);
 /* The cross product is Q16; reduce to Q8 before normalization. */
 normal.x/=256;normal.y/=256;normal.z/=256;
 *v=hd_mesh_unit(normal);
 return 1;
}
static inline HdMeshVector hd_mesh_offset(HdMeshVector u,HdMeshVector v,int a,int b,int radius){
 return (HdMeshVector){(u.x*a+v.x*b)*radius/512,
                       (u.y*a+v.y*b)*radius/512,
                       (u.z*a+v.z*b)*radius/512};
}
