/* Read-only cycle observer for the Potheads window in frame_cadence.c.
   Supply hd_isometric_draw's Thumb address from EACH ROM's matching ELF.
   All storage is in the host observer. The two GBA binaries run unmodified. */
#define _POSIX_C_SOURCE 200809L
#include <mgba/core/core.h>
#include <mgba/core/blip_buf.h>
#include <mgba/core/timing.h>
#include <mgba/core/log.h>
#include <mgba/core/version.h>
#include <mgba/internal/arm/arm.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "story.h"

enum { WINDOW=600, A=1, B=2, START=8 };
typedef struct { unsigned tick,cycles; } Call;
typedef struct { Call calls[WINDOW]; unsigned count; } Trace;

static unsigned emulator_errors;
static void log_errors(struct mLogger *logger,int category,enum mLogLevel level,
                       const char *format,va_list args){
 (void)logger;(void)category;
 if(level&(mLOG_FATAL|mLOG_ERROR)){
  vfprintf(stderr,format,args);fputc('\n',stderr);emulator_errors++;
 }
}
static struct mLogger logger={.log=log_errors};

static void discard_audio(struct mCore *core){
 for(int i=0;i<2;i++){
  struct blip_t *channel=core->getAudioChannel(core,i);
  if(channel)blip_clear(channel);
 }
}
static void advance(struct mCore *core,unsigned frames){
 while(frames--){core->runFrame(core);discard_audio(core);}
}
static void press(struct mCore *core,unsigned key){
 core->setKeys(core,key);advance(core,32);
 core->setKeys(core,0);advance(core,32);
}

static int record(struct mCore *core,uint32_t entry,Trace *trace){
 struct ARMCore *cpu=core->cpu;
 uint32_t caller=0,start=0,tick=0;
 uint32_t first_frame=core->frameCounter(core),frame=first_frame;
 uint32_t window_start=(uint32_t)mTimingCurrentTime(core->timing);
 while(frame-first_frame<WINDOW){
  /* Between instructions prefetch[0] is next to execute. ThumbWritePC
     in mGBA puts its address plus one Thumb instruction in ARM_PC. */
  if(cpu->executionMode==MODE_THUMB){
   uint32_t pc=(uint32_t)cpu->gprs[ARM_PC]-2u;
   if(pc==entry){
    uint32_t story=(uint32_t)cpu->gprs[1];
    if(caller||cpu->prefetch[0]!=core->busRead16(core,pc)||
       core->busRead8(core,story+offsetof(Story,x))!=20u||
       core->busRead8(core,story+offsetof(Story,y))!=11u){
     fputs("Unexpected renderer entry or camera position\n",stderr);return 0;
    }
    caller=(uint32_t)cpu->gprs[ARM_LR]&~1u;
    tick=(uint32_t)cpu->gprs[2];
    start=(uint32_t)mTimingCurrentTime(core->timing);
   }else if(caller&&pc==caller){
    uint32_t elapsed=(uint32_t)mTimingCurrentTime(core->timing)-start;
    if(cpu->prefetch[0]!=core->busRead16(core,pc)||trace->count==WINDOW){
     fputs("Unexpected renderer return\n",stderr);return 0;
    }
    trace->calls[trace->count++]=(Call){tick,elapsed};
    caller=0;
   }
  }
  core->step(core);
  uint32_t next_frame=core->frameCounter(core);
  if(next_frame!=frame){discard_audio(core);frame=next_frame;}
 }
 uint32_t duration=(uint32_t)mTimingCurrentTime(core->timing)-window_start;
 uint32_t nominal=WINDOW*(unsigned)core->frameCycles(core);
 printf("window_cycles=%u nominal=%u complete_calls=%u\n",duration,nominal,trace->count);
 /* runFrame and step can stop at different instructions on the first
    or last scanline. Allow one scanline across the two window edges. */
 return trace->count>0&&duration+1232u>=nominal&&duration<=nominal+1232u;
}
static int capture(const char *rom,const char *hex,Trace *trace){
 char *end;
 unsigned long entry=strtoul(hex,&end,16);
 if(!hex[0]||*end||entry<0x08000000ul||entry>=0x0a000000ul||(entry&1u)){
  fputs("Expected an even ROM address from arm-none-eabi-nm\n",stderr);return 0;
 }
 struct mCore *core=mCoreFind(rom);
 if(!core)return 0;
 mCoreInitConfig(core,NULL);
 if(!core->init(core))return 0;
 int ok=0;
 static color_t video[240*160];
 if(core->platform(core)==mPLATFORM_GBA&&mCoreLoadFile(core,rom)){
  unsigned w,h;
  core->desiredVideoDimensions(core,&w,&h);
  if(w==240&&h==160){
   core->setVideoBuffer(core,video,w);core->reset(core);
   advance(core,1650);press(core,START);advance(core,95);
   press(core,A);advance(core,95);press(core,A);advance(core,120);
   advance(core,WINDOW); /* ordinary opening cadence window */
   press(core,B);advance(core,120);
   printf("ROM %s renderer=%08lx\n",rom,entry);
   ok=record(core,(uint32_t)entry,trace);
  }
 }
 mCoreConfigDeinit(&core->config);core->deinit(core);
 return ok;
}
int main(int argc,char **argv){
 if(argc!=5){
  fprintf(stderr,"Usage: %s baseline.gba baseline_address candidate.gba candidate_address\n",argv[0]);
  return 2;
 }
 mLogSetDefaultLogger(&logger);
 Trace before={0},after={0};
 printf("mGBA %s, uninstrumented stationary overhead draws\n",projectVersion);
 if(!capture(argv[1],argv[2],&before)||!capture(argv[3],argv[4],&after))return 1;
 if(emulator_errors)return 1;
 if(before.count!=after.count){fputs("Different sample counts\n",stderr);return 1;}
 puts("tick,baseline_cycles,candidate_cycles,saved_cycles");
 int minimum[3]={0},maximum[3]={0};
 double sum[3]={0};
 for(unsigned i=0;i<before.count;i++){
  Call a=before.calls[i],b=after.calls[i];
  if(a.tick!=b.tick||(i&&a.tick<=before.calls[i-1].tick)){
   fputs("Renderer calls do not have matching increasing ticks\n",stderr);return 1;
  }
  int row[3]={(int)a.cycles,(int)b.cycles,(int)a.cycles-(int)b.cycles};
  printf("%u,%d,%d,%d\n",a.tick,row[0],row[1],row[2]);
  for(unsigned j=0;j<3;j++){
   if(!i||row[j]<minimum[j])minimum[j]=row[j];
   if(!i||row[j]>maximum[j])maximum[j]=row[j];
   sum[j]+=row[j];
  }
 }
 const char *names[]={"baseline","candidate","saved"};
 for(unsigned j=0;j<3;j++)
  printf("%s min=%d mean=%.2f max=%d cycles\n",names[j],minimum[j],sum[j]/before.count,maximum[j]);
 return 0;
}
