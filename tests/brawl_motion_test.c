#include "hd_brawl_motion.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 unsigned cases=0;
 for(unsigned from=0;from<3u;from++)for(unsigned to=0;to<3u;to++){
  int a=((int)from-1)*44,b=((int)to-1)*44;
  for(unsigned n=0;n<=8u;n++){
   int x=brawl_lateral(to,(from<<4)|n);
   assert(x==b+(a-b)*(int)n/8);
   for(unsigned range=0;range<2u;range++)for(unsigned depth=0;depth<=6u;depth++){
    int z=brawl_depth(range,depth);
    int dest=range?139:174,src=range?174:139;
    assert(z==dest+(src-dest)*(int)depth/6);
    assert(brawl_punch_reaches(x,z)==(z>=173&&x>=-18&&x<=18));
    for(unsigned target=0;target<3u;target++){
     int t=((int)target-1)*44;
     assert(brawl_strike_reaches(x,z,target)==(z>=165&&x>=t-18&&x<=t+18));cases++;
    }
   }
  }
 }
 assert(cases==3402u);
 for(unsigned k=1;k<=4u;k++){
  unsigned e=brawl_impact(k);
  for(unsigned i=8u;i;i--){assert(brawl_impact_kind(e)==k&&brawl_impact_left(e)==i);e=brawl_impact_advance(e);}
  assert(!e&&!brawl_impact_kind(e));
 }
 puts("Brawler geometry: 3402 interpolated contact comparisons; four eight-tick impact clocks passed");
 return 0;
}
