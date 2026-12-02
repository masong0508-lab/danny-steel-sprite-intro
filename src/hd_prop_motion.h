#pragma once
/* Scene-local integer motion tracks; never alter Story or dialogue time. */
typedef struct { int x,y; } HdPropHand;
static inline unsigned hd_prop_ease(unsigned t,unsigned start,unsigned span){
 if(t<=start)return 0u;
 unsigned elapsed=t-start;
 if(elapsed>=span)return 256u;
 unsigned q=elapsed*256u/span;
 return q*q*(768u-2u*q)>>16;
}
static inline int hd_prop_mix(int a,int b,unsigned q){
 return a+(b-a)*(int)q/256;
}
/* Danny has reached the letter counter by tick 80. Keep the paper fixed;
   the hand, not the envelope, travels to the original contact point. */
static inline HdPropHand hd_letter_hand(unsigned t,int x,int torso){
 unsigned q=hd_prop_ease(t,85u,25u);
 return (HdPropHand){hd_prop_mix(x+16,166,q),hd_prop_mix(torso-28,97,q)};
}
/* Walk first, then raise the phone from a low held position into view. */
static inline HdPropHand hd_notice_hand(unsigned t,int x,int torso){
 unsigned q=hd_prop_ease(t,84u,30u);
 return (HdPropHand){hd_prop_mix(x+16,x+21,q),hd_prop_mix(torso-28,torso-55,q)};
}
