#include "hd_prop_motion.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
int main(void){
 unsigned cases=0;
 for(int b=0;b<2;b++){
  HdPropHand prior_l=hd_letter_hand(0,141,145+b),prior_n=hd_notice_hand(0,91,142+b);
  for(unsigned t=0;t<512u;t++){
   HdPropHand l=hd_letter_hand(t,141,145+b),n=hd_notice_hand(t,91,142+b);
   assert(l.x>=157&&l.x<=166&&l.y>=97&&l.y<=117+b);
   assert(n.x>=107&&n.x<=112&&n.y>=87+b&&n.y<=114+b);
   assert(l.x>=prior_l.x&&l.y<=prior_l.y&&n.x>=prior_n.x&&n.y<=prior_n.y);
   assert(abs(l.x-prior_l.x)<=2&&abs(l.y-prior_l.y)<=2);
   assert(abs(n.x-prior_n.x)<=2&&abs(n.y-prior_n.y)<=2);
   if(t<=85u)assert(l.x==157&&l.y==117+b);
   if(t>=110u)assert(l.x==166&&l.y==97);
   if(t<=84u)assert(n.x==107&&n.y==114+b);
   if(t>=114u)assert(n.x==112&&n.y==87+b);
   prior_l=l;prior_n=n;cases+=2;
  }
 }
 assert(hd_letter_hand(UINT_MAX,141,145).y==97);
 assert(hd_notice_hand(UINT_MAX,91,142).y==87);
 puts("Letter/phone motion: 2048 bounded monotone hand poses; endpoints and saturated clocks pass");
 assert(cases==2048u);
 return 0;
}
