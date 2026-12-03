#include "hd_fighter_cache.h"
#ifdef DANNY_FIGHTER_CACHE
extern const uint32_t hd_fighter_cache_bank[];
int hd_fighter_cached(uint8_t *p,Hd3Camera camera,int x,int z,unsigned kind,int rear,
 unsigned strike,int side,int target_x,unsigned tick,int guard,int recoil,int gx,int gz,
 unsigned windup,unsigned kick){
 HdFighterKey key;
 if(((uintptr_t)p&3u)||!hd_fighter_key(&key,camera,x,z,kind,rear,strike,side,target_x,
      tick,guard,recoil,gx,gz,windup,kick))return 0;
 const uint32_t *index=hd_fighter_cache_bank+2;
 unsigned lo=0,hi=hd_fighter_cache_bank[0];
 while(lo<hi){
  unsigned mid=lo+(hi-lo)/2u;
  const uint32_t *entry=index+mid*3u;
  int cmp=hd_fighter_key_order((HdFighterKey){entry[0],entry[1]},key);
  if(cmp<0)lo=mid+1u;
  else if(cmp>0)hi=mid;
  else{
   const uint32_t *colors=index+hd_fighter_cache_bank[0]*3u;
   hd_fighter_replay(p,colors+hd_fighter_cache_bank[1],colors,entry[2]);
   return 1;
  }
 }
 return 0;
}
#endif
