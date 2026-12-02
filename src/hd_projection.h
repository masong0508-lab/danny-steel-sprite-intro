#pragma once
/* Shared exact cardinal Q8 floor sample. The near-to-far room mesh and
   the town's inverse-depth floor both retain integer coordinates. */
static inline int hd_ground_sample_q(int origin,int sign,int column,int unit){
 return origin*256+sign*(column-120)*unit+(sign<0?255:0);
}
static inline int hd_ground_depth(int row,int horizon,int product,int limit){
 int d=row-horizon;
 if(d<=0)return limit;
 int z=product/d;
 return z>limit?limit:z;
}
