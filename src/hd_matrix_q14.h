#pragma once
#include <stdint.h>
/* Independent Q14 implementation: 256 angle positions, generated quarter
   sine, signed multiply/accumulate followed by an arithmetic rescale.
   Inputs to the dot products are bounded camera/model coordinates. */
#define HD14_ONE 16384
typedef struct {int x,y,z;} Hd3;
typedef struct {int16_t row[3][3];} Hd14Matrix;
static const int16_t hd14_quarter[65]={
 0,402,804,1205,1606,2006,2404,2801,3196,3590,3981,4370,4756,5139,5520,5897,
 6270,6639,7005,7366,7723,8076,8423,8765,9102,9434,9760,10080,10394,10702,11003,11297,
 11585,11866,12140,12406,12665,12916,13160,13395,13623,13842,14053,14256,14449,14635,14811,14978,
 15137,15286,15426,15557,15679,15791,15893,15986,16069,16143,16207,16261,16305,16340,16364,16379,
 16384,
};
static inline int hd14_sin(unsigned angle){
 unsigned q=(angle>>6)&3u,i=angle&63u;
 int n=hd14_quarter[(q&1u)?64u-i:i];
 return q>=2u?-n:n;
}
static inline int hd14_rescale(int n){
 /* Star Cruiser's signed Q14 accumulator keeps the high result after
    the sum of products. ARM's arithmetic shift gives that floor exactly,
    including negative fractions, in one instruction. */
#if (-1 >> 1) == -1
 return n>>14;
#else
 return n>=0?n/HD14_ONE:-1-(-(n+1)/HD14_ONE);
#endif
}
static inline int hd14_dot(const int16_t a[3],Hd3 b){
 return hd14_rescale(a[0]*b.x+a[1]*b.y+a[2]*b.z);
}
static inline Hd14Matrix hd14_yaw(unsigned angle){
 int c=hd14_sin(angle+64u),s=hd14_sin(angle);
 return (Hd14Matrix){{{c,0,-s},{0,HD14_ONE,0},{s,0,c}}};
}
static inline Hd3 hd14_transform(Hd14Matrix m,Hd3 p){
 return (Hd3){hd14_dot(m.row[0],p),hd14_dot(m.row[1],p),hd14_dot(m.row[2],p)};
}
static inline Hd14Matrix hd14_compose(Hd14Matrix a,Hd14Matrix b){
 Hd14Matrix out;
 for(unsigned x=0;x<3u;x++)for(unsigned y=0;y<3u;y++){
  Hd3 col={b.row[0][y],b.row[1][y],b.row[2][y]};
  out.row[x][y]=(int16_t)hd14_dot(a.row[x],col);
 }
 return out;
}
/* Exact fast yaw path; zero angle is the original unrotated camera. */
static inline Hd3 hd14_rotate_y(Hd3 p,int c,int s){
 if(!s&&c==HD14_ONE)return p;
 return (Hd3){hd14_rescale(c*p.x-s*p.z),p.y,
              hd14_rescale(s*p.x+c*p.z)};
}
