#include "hd_cinema_street_motion.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static struct {uint8_t before[16],p[HD_BYTES],after[16];} sample;
static uint8_t parked[HD_BYTES];
static void clear(void){memset(&sample,0xa6,sizeof sample);memset(sample.p,HD_ROAD,HD_BYTES);}
static void guards(void){
 for(unsigned i=0;i<16u;i++)assert(sample.before[i]==0xa6&&sample.after[i]==0xa6);
 for(unsigned i=0;i<HD_BYTES;i++)assert(sample.p[i]<64u);
}
static unsigned changed(void){unsigned n=0;for(unsigned i=0;i<HD_BYTES;i++)n+=sample.p[i]!=HD_ROAD;return n;}
int main(void){
 HdCinemaBusPose previous=hd_cinema_bus_pose(0u);
 assert(previous.x==260&&previous.door==0u);
 for(unsigned t=0;t<=220u;t++){
  HdCinemaBusPose pose=hd_cinema_bus_pose(t);
  assert(pose.x<=previous.x&&pose.x>=74&&previous.x-pose.x<=4);
  assert(pose.wheel==((unsigned)(260-pose.x)/3u&7u));
  assert(pose.door<=12u&&pose.door>=previous.door);
  if(t<=116u)assert(!pose.door);
  if(t>=116u)assert(pose.x==74);
  if(t>=152u)assert(pose.door==12u);
  clear();hd_cinema_bus_draw(sample.p,pose,67);guards();
  if(t==152u)memcpy(parked,sample.p,HD_BYTES);
  if(t>152u)assert(!memcmp(parked,sample.p,HD_BYTES));
  previous=pose;
 }
 /* Wheel frames must differ when the chassis moves but remain frozen
    after arrival. The doorway's center changes from closed to open. */
 HdCinemaBusPose closed=hd_cinema_bus_pose(116),open=hd_cinema_bus_pose(152);
 clear();hd_cinema_bus_draw(sample.p,closed,67);unsigned center=sample.p[85*HD_W+148];
 clear();hd_cinema_bus_draw(sample.p,open,67);assert(sample.p[85*HD_W+148]!=center);guards();
 for(int x=-116;x<=244;x+=3){clear();hd_cinema_bus_draw(sample.p,(HdCinemaBusPose){x,3,6},67);guards();}
 int prior=hd_cinema_passer_x(0u);
 for(unsigned t=0;t<2650u;t+=5u){
  int x=hd_cinema_passer_x(t);
  assert(t==0u||x==prior-1||(prior==-12&&x==252));
  clear();hd_cinema_passer_draw(sample.p,t);guards();
  if(x<-9||x>248)assert(!changed());
  if(x>=10&&x<=230)assert(changed()>30u);
  prior=x;
 }
 clear();hd_cinema_passer_draw(sample.p,1320u);assert(!changed());
 clear();hd_cinema_passer_draw(sample.p,1325u);assert(!changed());
 puts("Street cinematics: 221 bus timeline ticks, 121 clipped bus positions, 530 passer samples; parked bus and off-screen loop exact");
 return 0;
}
