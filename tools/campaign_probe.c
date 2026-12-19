/* Play The Spare Chair, the workshops and The Lending Shelf with a real mGBA core.
 * No cheats, emulator states,
 * ROM patches or emulated memory writes. The host map supplies directions.
 * Build: cc -std=c11 -O2 -Wall -Wextra -Werror -Isrc tools/campaign_probe.c
 *        src/story.c src/studio.c -lmgba -o /tmp/campaign_probe
 * Run:   /tmp/campaign_probe ROM MATCHING_ELF NEW_DIRECTORY ROUTE
 * Routes: notes, outside, workshops, lending, combat, combat-matched, spar, quick.
 * Every route starts at cartridge boot with a fresh, in-memory SRAM.
 * All PNGs are native 240x160 scanouts. clinic-entry-000..143 are
 * consecutive frames spanning the exterior-to-consultation cut.
 */
#define _XOPEN_SOURCE 700
#include "story.h"
#include "story_brawl.h"
#include "interior_tasks.h"
#include "interior_save.h"
#include "studio.h"
#include <mgba/core/core.h>
#include <mgba/core/blip_buf.h>
#include <mgba/core/log.h>
#include <mgba/core/version.h>
#include <elf.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <fcntl.h>
#include <mgba-util/vfs.h>

enum { WIDTH=240, HEIGHT=160, A=1, B=2, SELECT=4, START=8, RIGHT=16, LEFT=32,
       UP=64, DOWN=128, R=256, L=512 };
typedef struct { uint32_t address, size; } Symbol;
typedef struct { Symbol game, ticks, active, read, write, dropped, world, patch; } Symbols;
typedef struct {
    Story game;
    uint32_t video, ticks, active, depth, dropped, display;
} Sample;

static unsigned emulator_errors;
/* Same header exception and ELF symbol ownership checks as opening_film.c. */
static void log_errors(struct mLogger *logger, int category,
                       enum mLogLevel level, const char *format, va_list args) {
    (void)logger; (void)category;
    if (level & (mLOG_FATAL|mLOG_ERROR)) {
        ++emulator_errors;
        vfprintf(stderr,format,args); fputc('\n',stderr);
    }
}
static struct mLogger logger={.log=log_errors,.filter=NULL};

/* IEEE CRC32, matching Python zlib.crc32 without another link dependency.
   Fingerprint every ELF byte, including non-ROM symbols and debug data. */
static uint32_t crc32_bytes(const uint8_t *data, size_t size) {
    uint32_t crc=0xffffffffu;
    for (size_t i=0;i<size;i++) {
        crc^=data[i];
        for (unsigned bit=0;bit<8u;bit++)
            crc=(crc>>1)^((crc&1u)?0xedb88320u:0u);
    }
    return ~crc;
}

static uint8_t *read_file(const char *path, size_t *size) {
    FILE *file=fopen(path,"rb");
    if (!file) { perror(path); return NULL; }
    if (fseek(file,0,SEEK_END)) { fclose(file); return NULL; }
    long length=ftell(file);
    if (length<=0 || length>64*1024*1024) { fclose(file); return NULL; }
    rewind(file);
    uint8_t *data=malloc((size_t)length);
    if (!data) { fclose(file); return NULL; }
    int ok=fread(data,1,(size_t)length,file)==(size_t)length;
    fclose(file);
    if (!ok) { free(data); return NULL; }
    *size=(size_t)length;
    return data;
}
static int in_file(size_t size, uint32_t offset, uint32_t length) {
    return (uint64_t)offset+length<=size;
}
static int section(const uint8_t *data, size_t size, const Elf32_Ehdr *header,
                   unsigned index, Elf32_Shdr *out) {
    uint64_t at=(uint64_t)header->e_shoff+(uint64_t)index*header->e_shentsize;
    if (index>=header->e_shnum || at+sizeof(*out)>size) return 0;
    memcpy(out,data+(size_t)at,sizeof(*out));
    return 1;
}
static const char *basename_of(const char *path) {
    const char *slash=strrchr(path,'/');
    return slash?slash+1:path;
}
static Symbol find_symbol(const uint8_t *data, size_t size,
                          const Elf32_Ehdr *header, const char *name,
                          const char *owner) {
    Symbol absent={0,0};
    for (unsigned i=0;i<header->e_shnum;i++) {
        Elf32_Shdr table,strings;
        if (!section(data,size,header,i,&table) || table.sh_type!=SHT_SYMTAB)
            continue;
        if (table.sh_entsize<sizeof(Elf32_Sym) ||
            !in_file(size,table.sh_offset,table.sh_size) ||
            !section(data,size,header,table.sh_link,&strings) ||
            !in_file(size,strings.sh_offset,strings.sh_size)) return absent;
        const char *file="";
        for (unsigned j=0;j<table.sh_size/table.sh_entsize;j++) {
            Elf32_Sym sym;
            memcpy(&sym,data+table.sh_offset+j*table.sh_entsize,sizeof(sym));
            if (sym.st_name>=strings.sh_size) continue;
            const char *s=(const char *)data+strings.sh_offset+sym.st_name;
            if (!memchr(s,0,strings.sh_size-sym.st_name)) return absent;
            if (ELF32_ST_TYPE(sym.st_info)==STT_FILE) file=basename_of(s);
            if (sym.st_shndx!=SHN_UNDEF &&
                ELF32_ST_TYPE(sym.st_info)==STT_OBJECT && !strcmp(s,name) &&
                (!owner || !strcmp(file,owner)))
                return (Symbol){sym.st_value,sym.st_size};
        }
    }
    return absent;
}
static int is_ram(Symbol symbol, uint32_t size) {
    uint64_t end=(uint64_t)symbol.address+symbol.size;
    return symbol.size==size &&
        ((symbol.address>=0x02000000u && end<=0x02040000u) ||
         (symbol.address>=0x03000000u && end<=0x03008000u));
}
static int load_symbols(const char *rom_path, const char *elf_path,
                        Symbols *symbols, size_t *matched_bytes,
                        uint32_t *elf_crc) {
    size_t size=0,rom_size=0;
    uint8_t *data=read_file(elf_path,&size), *rom=read_file(rom_path,&rom_size);
    Elf32_Ehdr header;
    int ok=data && rom && size>=sizeof(header);
    if (ok) {
        memcpy(&header,data,sizeof(header));
        ok=!memcmp(header.e_ident,ELFMAG,SELFMAG) &&
            header.e_ident[EI_CLASS]==ELFCLASS32 &&
            header.e_ident[EI_DATA]==ELFDATA2LSB && header.e_machine==EM_ARM &&
            header.e_shentsize>=sizeof(Elf32_Shdr) &&
            header.e_phentsize>=sizeof(Elf32_Phdr);
    }
    *matched_bytes=0;
    for (unsigned i=0;ok && i<header.e_phnum;i++) {
        Elf32_Phdr segment;
        uint64_t at=(uint64_t)header.e_phoff+(uint64_t)i*header.e_phentsize;
        if (at+sizeof(segment)>size) { ok=0; break; }
        memcpy(&segment,data+(size_t)at,sizeof(segment));
        if (segment.p_type!=PT_LOAD || !segment.p_filesz ||
            segment.p_paddr<0x08000000u || segment.p_paddr>=0x0a000000u)
            continue;
        uint32_t offset=segment.p_paddr-0x08000000u;
        if (!in_file(size,segment.p_offset,segment.p_filesz) ||
            !in_file(rom_size,offset,segment.p_filesz)) { ok=0; break; }
        for (uint32_t j=0;j<segment.p_filesz;j++) {
            /* gbafix fills the official header after ELF-to-ROM conversion.
               The entry instruction and all executable/data bytes must match. */
            if (offset+j>=4u && offset+j<0xc0u) continue;
            if (rom[offset+j]!=data[segment.p_offset+j]) { ok=0; break; }
            ++*matched_bytes;
        }
    }
    if (ok && *matched_bytes>0) {
        symbols->game=find_symbol(data,size,&header,"game","play.c");
        symbols->ticks=find_symbol(data,size,&header,"clock_ticks","play.c");
        symbols->active=find_symbol(data,size,&header,"active","frame_runtime.c");
        symbols->read=find_symbol(data,size,&header,"frame_runtime_read",NULL);
        symbols->write=find_symbol(data,size,&header,"frame_runtime_write",NULL);
        symbols->dropped=find_symbol(data,size,&header,"frame_runtime_dropped",NULL);
        symbols->world=find_symbol(data,size,&header,"world","story.c");
        symbols->patch=find_symbol(data,size,&header,"patch","studio.c");
        ok=symbols->world.size>=4u && is_ram(symbols->world,symbols->world.size) &&
            is_ram(symbols->game,sizeof(Story)) && is_ram(symbols->ticks,4u) &&
            is_ram(symbols->active,4u) && is_ram(symbols->read,4u) &&
            is_ram(symbols->write,4u) && is_ram(symbols->dropped,4u) &&
            is_ram(symbols->patch,sizeof(StudioPatch));
    } else ok=0;
    if (ok) *elf_crc=crc32_bytes(data,size);
    free(data); free(rom);
    if (!ok) fputs("Need a matching, unstripped ARM ELF with play.c game/clock_ticks "
                   "and frame_runtime.c symbols; ROM load bytes must match.\n",stderr);
    return ok;
}
static uint32_t word(struct mCore *core, Symbol symbol) {
    return core->busRead32(core,symbol.address);
}
static Sample sample(struct mCore *core, const Symbols *symbols) {
    Sample s;
    memset(&s,0,sizeof(s));
    uint8_t *out=(uint8_t *)&s.game;
    for (unsigned i=0;i<sizeof(Story);i++)
        out[i]=(uint8_t)core->busRead8(core,symbols->game.address+i);
    s.video=core->frameCounter(core);
    s.ticks=word(core,symbols->ticks);
    s.active=word(core,symbols->active);
    s.depth=word(core,symbols->write)-word(core,symbols->read);
    s.dropped=word(core,symbols->dropped);
    s.display=core->busRead16(core,0x04000000u);
    return s;
}

typedef struct {
    struct mCore *core;
    const color_t *pixels;
    Symbols symbols;
    const char *directory;
    FILE *timeline, *inputs, *combat_audio;
    int record_audio;
    const char *clip_prefix;
    unsigned clip_frames;
    double seconds_per_frame;
    unsigned seed, outside, moves;
} Run;

static Story state(Run *r) { return sample(r->core,&r->symbols).game; }

static void require(Run *r, int ok, const char *message) {
    if (ok) return;
    Sample s=sample(r->core,&r->symbols);
    fprintf(stderr,"FAIL %s at video %u, tick %u, tile (%u,%u), facing %u, "
            "flags %02x, day %u/%u, stage %u, cinema %u, dialogue %u/%u, "
            "activity %u, pause %u, old_keys %u, relay %02x, takes %u\n",message,s.video,s.ticks,
            s.game.x,s.game.y,s.game.facing,s.game.flags,s.game.day_number,
            s.game.day_frame,s.game.life_stage,s.game.cinema,s.game.dialogue,
            s.game.page,s.game.activity,s.game.paused,s.game.old_keys,
            s.game.relay_state,s.game.song_steps);
    exit(1);
}
static void capture(Run *r, const char *name, int announce);
static void frames(Run *r, unsigned n) {
    while (n--) {
        uint32_t frame=r->core->frameCounter(r->core);
        r->core->runFrame(r->core);
        require(r,r->core->frameCounter(r->core)==frame+1u,"one native video frame");
        require(r,!word(r->core,r->symbols.dropped) && !emulator_errors,
                "no dropped samples or emulator errors");
        if (r->combat_audio) {
            struct blip_t *left=r->core->getAudioChannel(r->core,0);
            struct blip_t *right=r->core->getAudioChannel(r->core,1);
            short stereo[2048*2];
            int n=blip_samples_avail(left);
            require(r,n>=0 && n<=2048 && blip_samples_avail(right)==n,
                    "stereo samples fit one video frame");
            require(r,blip_read_samples(left,stereo,n,1)==n &&
                      blip_read_samples(right,stereo+1,n,1)==n,"drain both audio channels");
            if (r->record_audio && r->clip_prefix) {
                require(r,r->clip_frames<2400,"continuous recording fits 40 seconds");
                char name[32];
                snprintf(name,sizeof name,"%s-frame-%04u",r->clip_prefix,r->clip_frames++);
                capture(r,name,0);
            }
            if (r->record_audio)
                require(r,fwrite(stereo,sizeof(short)*2u,(size_t)n,r->combat_audio)==(size_t)n,
                        "write real game audio");
        } else {
            for (int ch=0;ch<2;ch++) {
                struct blip_t *audio=r->core->getAudioChannel(r->core,ch);
                if (audio) blip_clear(audio);
            }
        }
    }
}
static void input(Run *r, unsigned value) {
    require(r,fprintf(r->inputs,"%u,%u\n",r->core->frameCounter(r->core),value)>0,
            "record controller transition");
    r->core->setKeys(r->core,value);
}
static void press(Run *r, unsigned key, unsigned held, unsigned released) {
    input(r,key); frames(r,held);
    input(r,0); frames(r,released);
}
static void tap(Run *r, unsigned key) { press(r,key,1u,26u); }
static void capture(Run *r, const char *name, int announce) {
    Sample s=sample(r->core,&r->symbols);
    char path[1024];
    int n=snprintf(path,sizeof(path),"%s/%s.png",r->directory,name);
    require(r,n>0 && (size_t)n<sizeof(path),"capture path fits");
    struct VFile *vf=VFileOpen(path,O_WRONLY|O_CREAT|O_EXCL);
    require(r,vf!=NULL,"new capture file");
    int ok=mCoreTakeScreenshotVF(r->core,vf);
    vf->close(vf);
    require(r,ok,"capture actual 240x160 scanout");
    fprintf(r->timeline,"%s,%u,%.6f,%u,%u,%u,%u,%u,%u,%02x,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            name,s.video,s.video*r->seconds_per_frame,s.ticks,s.game.day_number,
            s.game.day_frame,s.game.life_stage,s.game.x,s.game.y,s.game.flags,
            s.game.cinema,s.game.cinema_frame,s.game.dialogue,s.game.page,
            s.game.activity,s.game.activity_choice,s.depth,s.dropped,r->seed);
    require(r,!fflush(r->timeline),"record capture");
    if (!announce) return;
    printf("%s: video %u, day %u:%u, scene %u, page %u, flags %02x\n",
           name,s.video,s.game.day_number,s.game.day_frame,s.game.cinema,
           s.game.page,s.game.flags);
    fflush(stdout);
}
static void picture(Run *r, const char *name) { capture(r,name,1); }

/* Preserve every native scanout across the decision to enter the room.
 * A single one-frame A is sent only after the final exterior line. */
static void enter_consultation(Run *r) {
    for (unsigned i=0;i<3u && state(r).page<2u;i++) tap(r,A);
    Story threshold=state(r);
    require(r,threshold.cinema==CINE_FOLLOWUP && threshold.page==2u,
            "final clinic-steps line before consultation");
    for (unsigned i=0;i<144u;i++) {
        if (i==60u) input(r,A);
        if (i==61u) input(r,0);
        frames(r,1u);
        char name[32];
        snprintf(name,sizeof(name),"clinic-entry-%03u",i);
        capture(r,name,0);
    }
}
static void dismiss(Run *r) {
    for (unsigned i=0;i<30u && state(r).dialogue;i++) tap(r,A);
    require(r,!state(r).dialogue,"dialogue ended through A");
}
static const int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
static const unsigned direction[]={RIGHT,DOWN,LEFT,UP};

/* The bus can be visited before the creative waypoints. After the clinic,
 * the cafe reflection is optional. Walk to each named station on the actual
 * generated map, with one ordinary D-pad tap for each tile. */
static void walk(Run *r, int source_x, int source_y, char station) {
    int gx=source_x,gy=source_y;
    story_world_place(&gx,&gy);
    require(r,station?story_tile(gx,gy)==station:!story_solid(gx,gy),"destination exists in this layout");
    Story s=state(r);
    int prev[STORY_H*STORY_W],queue[STORY_H*STORY_W],path[STORY_H*STORY_W];
    for (unsigned i=0;i<STORY_H*STORY_W;i++) prev[i]=-1;
    int start=s.y*STORY_W+s.x,end=gy*STORY_W+gx;
    unsigned head=0,tail=0,count=0;
    prev[start]=start; queue[tail++]=start;
    while (head<tail && prev[end]<0) {
        int p=queue[head++],x=p%STORY_W,y=p/STORY_W;
        for (int d=0;d<4;d++) {
            int nx=x+dx[d],ny=y+dy[d],q=ny*STORY_W+nx;
            if (nx<0 || nx>=STORY_W || ny<0 || ny>=STORY_H) continue;
            if (prev[q]>=0 || (q!=end && story_solid(nx,ny))) continue;
            prev[q]=p; queue[tail++]=q;
        }
    }
    require(r,prev[end]>=0,"station is reachable");
    for (int q=end;q!=start;q=prev[q]) path[count++]=q;
    while (count) {
        int next=path[--count];
        int x=next%STORY_W,y=next/STORY_W,d=0;
        s=state(r);
        while (d<4 && (s.x+dx[d]!=x || s.y+dy[d]!=y)) ++d;
        require(r,d<4,"adjacent walk step");
        tap(r,direction[d]);
        Story after=state(r);
        require(r,!after.dialogue && after.facing==(unsigned)d,"uninterrupted overhead walk");
        if (next==end && station) {
            require(r,after.x==s.x && after.y==s.y,"face station without entering it");
        } else {
            require(r,after.x==x && after.y==y,"one-tile walk");
            ++r->moves;
        }
    }
}
static void test_turn(Run *r) {
    tap(r,L);
    Story s=state(r);
    require(r,s.view==1u,"entered first person");
    for (unsigned i=0;i<4u && story_solid(s.x+dx[s.facing],s.y+dy[s.facing]);i++) {
        tap(r,RIGHT); s=state(r);
    }
    int x=s.x+dx[s.facing],y=s.y+dy[s.facing];
    require(r,!story_solid(x,y),"walkable first-person neighbor");
    input(r,UP); frames(r,1u); input(r,RIGHT); frames(r,1u);
    input(r,0); frames(r,26u);
    Story after=state(r);
    require(r,after.x==x && after.y==y && after.facing==((s.facing+1u)&3u),
            "turn on first cooldown tick moves once and rotates once");
    picture(r,"first-person-turn");
    tap(r,L); require(r,!state(r).view,"overhead camera restored");
}
static void wait_for_day(Run *r, unsigned day, unsigned stage) {
    Story s=state(r);
    require(r,!s.dialogue && !s.paused && s.day_number+1u==day,"free roaming before morning");
    unsigned remain=STORY_DAY_FRAMES-s.day_frame;
    frames(r,remain+40u);
    s=state(r);
    require(r,s.day_number==day && s.life_stage==stage && s.dialogue,"natural morning notice");
}
static void resume(Run *r) {
    Story before=state(r);
    tap(r,START); require(r,state(r).paused,"pause before saving");
    press(r,B,1u,140u);
    require(r,state(r).quit && !word(r->core,r->symbols.active),"returned to cartridge menu");
    picture(r,"return-menu");
    press(r,RIGHT,6u,32u); /* Load Game */
    press(r,A,32u,127u); press(r,A,32u,152u);
    Story after=state(r);
    require(r,word(r->core,r->symbols.active) && !after.quit && after.flags==before.flags &&
            after.life_stage==before.life_stage && after.day_number==before.day_number &&
            after.x==before.x && after.y==before.y && word(r->core,r->symbols.world)==r->seed,
            "Load Game restores story flags, tile, stage, day and seed");
    picture(r,"resumed-slot"); dismiss(r);
}
/* Route over the original room collision data. A workstation is solid, so
 * its last direction turns Danny toward it from an adjacent floor tile. */
static void approach_fixture(Run *r, unsigned id, char target) {
    Story s=state(r);
    unsigned room=s.interior_room, start=s.interior_pos;
    int prev[60],queue[60],path[60],end=-1;
    unsigned head=0,tail=0,count=0;
    require(r,start<60 && room<2 && story_interior_id(&s)==(int)id,"inside expected building");
    for (int pos=0;pos<60;pos++) {
        prev[pos]=-1;
        if (story_interior_tile(id,room,pos%10,pos/10)==target) end=pos;
    }
    require(r,end>=0,"fixture exists in room");
    prev[start]=(int)start; queue[tail++]=(int)start;
    while (head<tail && prev[end]<0) {
        int p=queue[head++];
        for (unsigned d=0;d<4;d++) {
            int x=p%10+dx[d],y=p/10+dy[d],q=y*10+x;
            if ((unsigned)x>=10 || (unsigned)y>=6 || prev[q]>=0) continue;
            char tile=story_interior_tile(id,room,x,y);
            if (tile!='.' && tile!='D' && tile!='>' && tile!='<') {
                if (q!=end || story_interior_tile(id,room,p%10,p/10)!='.') continue;
            }
            prev[q]=p; queue[tail++]=q;
        }
    }
    require(r,prev[end]>=0,"workshop fixture reachable");
    for (int q=end;q!=(int)start;q=prev[q]) path[count++]=q;
    while (count) {
        int q=path[--count],pos=state(r).interior_pos;
        unsigned d=0;
        while (d<4 && (pos%10+dx[d]!=q%10 || pos/10+dy[d]!=q/10)) d++;
        require(r,d<4,"adjacent workshop step");
        tap(r,direction[d]);
        s=state(r);
        require(r,s.interior_pos==(target>='1' && target<='3' && q==end?pos:q),"physical room collision");
    }
    s=state(r);
    require(r,story_interior_action(&s)==target,"workstation or door faces Danny");
}

static void finish_workshop(Run *r, unsigned id, const char *picture_prefix) {
    Story s=state(r);
    require(r,story_interior_id(&s)==(int)id && !s.interior_room,"entered expected workshop");
    approach_fixture(r,id,'>'); tap(r,A);
    require(r,state(r).interior_room==1u,"walked through workroom door");
    char name[80];
    if (picture_prefix) {
        snprintf(name,sizeof(name),"%s-room",picture_prefix); picture(r,name);
    }
    for (unsigned step=0;step<3;step++) {
        approach_fixture(r,id,(char)('1'+step)); tap(r,A);
        s=state(r);
        require(r,s.activity_choice==step && s.page==IN_GAME,"new workstation round");
        switch (interior_mode(id,step)) {
        case IN_DIAL:
            for (unsigned i=0;i<8 && state(r).choice!=interior_dial_target(id,step);i++) tap(r,RIGHT);
            tap(r,A); break;
        case IN_PATTERN:
            for (unsigned i=0;i<3;i++) tap(r,direction[interior_pattern(id,step,i)]);
            break;
        case IN_TIMING:
            /* Read the actual cartridge needle. Await its target instead of
             * guessing from emulator frames while the renderer catches up. */
            for (unsigned retry=0;retry<3;retry++) {
                unsigned wait=0;
                do {
                    frames(r,1); s=state(r);
                } while (interior_timing_position(&s)!=interior_timing_target(id,step) && ++wait<160);
                require(r,wait<160,"needle reaches target during one cycle");
                tap(r,A);
                if (state(r).page!=IN_RETRY) break;
                tap(r,A);
            }
            break;
        }
        s=state(r);
        require(r,s.page==IN_RESULT && s.activity_choice==step+1,"cartridge awards workstation round");
        if (step==2 && picture_prefix) {
            snprintf(name,sizeof(name),"%s-result",picture_prefix); picture(r,name);
        }
        tap(r,A);
    }
    tap(r,B);
    require(r,!state(r).activity,"building exit");
}

static void complete_workshop(Run *r, unsigned id, int first) {
    /* The journal entrance also works when a nearby actor owns the B button. */
    tap(r,START); tap(r,SELECT); tap(r,R);
    finish_workshop(r,id,first?"workshop":NULL);
}

static void workshops(Run *r) {
    Story before=state(r);
    const unsigned id=0; /* Elsie's laundry, with one dial, timing and pattern round. */
    int x,y;
    require(r,story_neighborhood_position(id,&x,&y) && (x!=2 || y!=2),"laundry moved from the canonical door");
    walk(r,2,2,0);
    Story street=state(r);
    require(r,street.x==x && street.y==y && street.interior_done==(1u<<STORY_POTHEADS_WORKSHOP),"seeded laundry door after the staff-room job");
    complete_workshop(r,id,1);
    Story earned=state(r);
    unsigned reward=interior_tasks[id].reward;
    require(r,earned.interior_done==(before.interior_done|(1u<<id)) && earned.x==x && earned.y==y &&
            earned.bond==before.bond+(reward==IN_REWARD_BOND) &&
            earned.spark==before.spark+(reward==IN_REWARD_SPARK) &&
            earned.work==before.work+2u*(reward==IN_REWARD_WORK),"first completion grants one reward");
    uint8_t record[INTERIOR_EXT_LEN];
    for (unsigned i=0;i<sizeof(record);i++) record[i]=(uint8_t)r->core->busRead8(r->core,
        0x0e000000u+INTERIOR_EXT_OFFSET+earned.slot*INTERIOR_EXT_LEN+i);
    Story saved={.slot=earned.slot};
    require(r,interior_save_decode(&saved,record) && saved.interior_done==earned.interior_done,
            "CRC-checked workshop already persisted before pause or exit-to-menu");
    resume(r);
    Story loaded=state(r);
    require(r,loaded.slot==earned.slot && loaded.interior_done==earned.interior_done &&
            loaded.bond==earned.bond && loaded.spark==earned.spark && loaded.work==earned.work,
            "Load Game restores workshop progress and reward");
    complete_workshop(r,id,0);
    Story replay=state(r);
    require(r,replay.interior_done==earned.interior_done && replay.bond==earned.bond &&
            replay.spark==earned.spark && replay.work==earned.work && replay.flags==earned.flags,
            "replaying all three rounds preserves progress without another reward");
    printf("PASS workshop %s, world %u, source (%d,%d), door (%d,%d), slot %u, mask %04x; "
           "opening staff job and 3 laundry rounds twice, SRAM CRC, reload, zero dropped input or emulator errors\n",
           story_neighborhood_name(id),r->seed,2,2,x,y,replay.slot,replay.interior_done);
}

/* Observation is read-only: the ROM owns the active patch and SRAM writes. */
static StudioPatch cartridge_patch(Run *r) {
    StudioPatch patch;
    uint8_t *bytes=(uint8_t *)&patch;
    for (unsigned i=0;i<sizeof(patch);i++)
        bytes[i]=(uint8_t)r->core->busRead8(r->core,r->symbols.patch.address+i);
    return patch;
}

static void relay_saved(Run *r) {
    Story current=state(r), saved={.slot=current.slot};
    uint8_t record[INTERIOR_EXT_LEN];
    for (unsigned i=0;i<sizeof(record);i++) record[i]=(uint8_t)r->core->busRead8(r->core,
        0x0e000000u+INTERIOR_EXT_OFFSET+current.slot*INTERIOR_EXT_LEN+i);
    require(r,record[2]==2u && interior_save_decode(&saved,record) &&
            saved.interior_done==current.interior_done &&
            saved.relay_state==current.relay_state,
            "chapter and workshops immediately saved in a CRC-checked v2 slot record");
}

static void relay_action(Run *r, unsigned phase, unsigned alternate, const char *name) {
    Story before=state(r);
    require(r,story_relay_phase(&before)==phase && !before.dialogue && !before.activity,
            "chapter action begins on the street at the expected phase");
    tap(r,A);
    require(r,state(r).activity==STORY_ACT_RELAY,"chapter handoff menu");
    if (alternate) tap(r,RIGHT);
    char shot[80];
    snprintf(shot,sizeof(shot),"%s-menu",name); picture(r,shot);
    tap(r,A);
    Story scene=state(r);
    require(r,scene.dialogue && story_relay_scene(&scene)==phase+1u &&
            scene.relay_state==before.relay_state && scene.bond==before.bond &&
            scene.spark==before.spark,"caption starts before durable chapter progress");
    snprintf(shot,sizeof(shot),"%s-scene",name); picture(r,shot);
    for (unsigned page=0;page<30u && state(r).dialogue;page++) {
        tap(r,A); scene=state(r);
        if (scene.dialogue) require(r,scene.relay_state==before.relay_state &&
            scene.bond==before.bond && scene.spark==before.spark,
            "intermediate caption A cannot commit the handoff");
    }
    scene=state(r);
    require(r,!scene.dialogue && !scene.activity &&
            story_relay_phase(&scene)==(phase<8u?phase+1u:8u),
            "final caption A completes one chapter handoff");
    relay_saved(r);
}

static void relay_workshop(Run *r, unsigned id, const char *name) {
    Story before=state(r);
    require(r,!(before.interior_done&(1u<<id)),"fresh chapter needs this workshop");
    tap(r,A);
    Story inside=state(r);
    require(r,story_interior_id(&inside)==(int)id,"tracked chapter A enters required workshop");
    finish_workshop(r,id,name);
    Story after=state(r);
    require(r,(after.interior_done&(1u<<id)) && after.relay_state==before.relay_state &&
            after.x==before.x && after.y==before.y,
            "three real rounds preserve the explicit handoff and physical return");
    relay_saved(r);
}

static void lending(Run *r) {
    Story initial=state(r);
    require(r,story_relay_available(&initial) && !initial.relay_state &&
            !initial.interior_done && !initial.song_steps,"fresh optional chapter after Mara");
    tap(r,START); tap(r,A);
    Story guide=state(r);
    for (unsigned i=0;i<STORY_TRACK_COUNT &&
         story_track_selected(&guide)!=STORY_TRACK_RELAY_INDEX;i++) {
        tap(r,DOWN); guide=state(r);
    }
    require(r,guide.paused && story_track_selected(&guide)==STORY_TRACK_RELAY_INDEX &&
            story_track_available(&guide,STORY_TRACK_RELAY_INDEX),"sixth guide destination is available");
    picture(r,"relay-guide"); tap(r,A);
    require(r,state(r).neighborhood_target==STORY_TRACK_RELAY && !state(r).paused,
            "guide tracks The Lending Shelf");

    walk(r,13,8,0); tap(r,A);
    require(r,state(r).activity==STORY_ACT_RELAY,"Annex offers a copy");
    tap(r,A|B);
    Story canceled=state(r);
    require(r,!canceled.activity && !canceled.dialogue && !canceled.relay_state,
            "simultaneous A+B cancels the opening handoff");
    relay_action(r,0u,0u,"relay-01-copy");

    walk(r,21,3,0); relay_workshop(r,3u,"relay-repair");
    relay_action(r,1u,0u,"relay-02-player");

    walk(r,19,7,'M');
    StudioPatch original=cartridge_patch(r);
    for (unsigned take=0;take<STORY_PROJECT_DONE;take++) {
        tap(r,A);
        Story editor=state(r);
        require(r,editor.activity==STORY_ACT_STUDIO && editor.song_steps==take,
                "tracked chapter opens the next real studio take");
        if (!take) {
            tap(r,R); tap(r,UP);
            StudioPatch changed=cartridge_patch(r);
            require(r,state(r).studio_tab==STUDIO_NOTES &&
                    changed.notes[0]==original.notes[0]+1u,
                    "D-pad changes the cartridge's saved melody");
            picture(r,"relay-studio-edit");
        }
        tap(r,START); dismiss(r);
        Story recorded=state(r);
        require(r,recorded.song_steps==take+1u && story_relay_phase(&recorded)==2u,
                "START saves a take without silently copying the master");
    }
    StudioPatch master=cartridge_patch(r);
    require(r,master.notes[0]==original.notes[0]+1u,"four takes retain the edited melody");
    relay_action(r,2u,0u,"relay-03-master");

    walk(r,13,8,0); relay_workshop(r,7u,"relay-annex");
    relay_action(r,3u,1u,"relay-04-credit"); /* OUR STREET */
    require(r,(state(r).relay_state&0x10u)!=0,"OUR STREET credit saved");
    walk(r,2,5,0); relay_workshop(r,4u,"relay-post");
    relay_action(r,4u,1u,"relay-05-venue"); /* PARK */
    Story chosen=state(r);
    require(r,(chosen.relay_state&0x30u)==0x30u && story_relay_venue(&chosen)==10,
            "PARK venue and shared credit saved together");

    uint8_t studio_record[STUDIO_EXT_LEN];
    for (unsigned i=0;i<sizeof(studio_record);i++) studio_record[i]=(uint8_t)r->core->busRead8(r->core,
        0x0e000000u+STUDIO_EXT_OFFSET+chosen.slot*STUDIO_EXT_LEN+i);
    require(r,studio_save_decode(chosen.slot,studio_record) &&
            !memcmp(studio_patch(),&master,sizeof(master)),"edited master has a valid independent SRAM record");
    resume(r);
    Story loaded=state(r);
    StudioPatch restored=cartridge_patch(r);
    require(r,loaded.relay_state==chosen.relay_state &&
            loaded.interior_done==chosen.interior_done && loaded.song_steps==chosen.song_steps &&
            loaded.neighborhood_target==STORY_TRACK_RELAY &&
            loaded.bond==chosen.bond && loaded.spark==chosen.spark && loaded.work==chosen.work &&
            !memcmp(&master,&restored,sizeof(master)),
            "Load Game restores chapter, both choices, workshops, master and rewards");
    relay_saved(r);

    walk(r,2,12,0); relay_workshop(r,10u,"relay-park");
    relay_action(r,5u,0u,"relay-06-shelf");
    tap(r,A); tap(r,A);
    Story listening=state(r);
    require(r,listening.dialogue && story_relay_listening(&listening),
            "ordinary park neighbors listen to the saved master");
    picture(r,"relay-first-listen");
    tap(r,B); canceled=state(r);
    require(r,!canceled.dialogue && story_relay_phase(&canceled)==6u,
            "canceling the listening captions keeps the unfinished visit");
    relay_action(r,6u,0u,"relay-07-neighbors");

    walk(r,13,8,0);
    Story before_reward=state(r);
    relay_action(r,7u,0u,"relay-08-receipt");
    Story finished=state(r);
    unsigned bond=before_reward.bond<STORY_STAT_MAX?before_reward.bond+1u:STORY_STAT_MAX;
    unsigned spark=before_reward.spark<STORY_STAT_MAX?before_reward.spark+1u:STORY_STAT_MAX;
    require(r,finished.bond==bond && finished.spark==spark &&
            finished.work==before_reward.work && finished.flags==before_reward.flags,
            "receipt grants exactly one capped bond and spark without altering story flags");
    require(r,finished.interior_done==((1u<<3)|(1u<<7)|(1u<<4)|(1u<<10)) &&
            finished.song_steps==STORY_PROJECT_DONE,"four real workshops and four saved takes completed");

    walk(r,2,12,0); relay_action(r,8u,0u,"relay-09-replay");
    Story replayed=state(r);
    require(r,replayed.relay_state==finished.relay_state && replayed.bond==finished.bond &&
            replayed.spark==finished.spark && replayed.work==finished.work &&
            replayed.flags==finished.flags,"listening again never grants the receipt reward again");
    restored=cartridge_patch(r);
    require(r,!memcmp(&master,&restored,sizeof(master)),"chapter playback preserves the edited master");
    tap(r,START); tap(r,SELECT); tap(r,R);
    Story room=state(r);
    require(r,story_interior_id(&room)==10 && story_relay_on_shelf(&room,10u),
            "ordinary selected-venue workshop retains the completed listening shelf");
    picture(r,"relay-permanent-shelf"); tap(r,B);
    printf("PASS LENDING SHELF, OUR STREET / PARK, world %u, %u walked tiles, slot %u, "
           "relay %02x, workshop mask %04x; 12 real rounds, 4 saved takes, edited master, "
           "final-A handoffs, A+B/B cancellation, SRAM CRC, Load Game, one reward, replay; "
           "zero dropped input or emulator errors\n",
           r->seed,r->moves,finished.slot,finished.relay_state,finished.interior_done);
}

/* Measure actual cartridge scanout while the player moves inside the
   active 3D fight. Reach the rival through the ordinary seeded street
   route, retreat out of contact range to keep the sampling window safe,
   and verify both lateral extremes. No game state is ever written. */
static int combat_mode4(uint32_t d){
    return (d&7u)==4u && (d&0x400u) && !(d&0x80u);
}
/* Main can be between dequeuing an input and incrementing its tick counter. */
static int combat_clock_matches(Sample start, Sample end) {
    int64_t elapsed=(int64_t)end.ticks-start.ticks+(int64_t)end.depth-start.depth;
    int64_t video=(int64_t)end.video-start.video;
    return elapsed>=video-1 && elapsed<=video+1;
}
static void combat_cadence(Run *r){
    walk(r,3,7,'P');
    Story approach=state(r);
    require(r,!approach.battle,"approach Ratio Rat from the seeded map");
    picture(r,"approach");
    press(r,A,1u,0u);
    input(r,DOWN);frames(r,60u);
    Story ready=state(r);
    require(r,ready.battle==BATTLE_DODGE&&ready.cult_enemy==0&&ready.battle_range&&
             !ready.battle_depth_ticks&&story_brawl_z(&ready)==BRAWL_FAR,
             "real active fight, settled retreat");
    picture(r,"retreated");
    enum { WINDOW=600 };
    Sample start=sample(r->core,&r->symbols),prior=start;
    unsigned flips=0,valid=0,longest=0,last_flip=0,over_two=0;
    int min_x=story_brawl_x(&start.game),max_x=min_x;
    for(unsigned i=1;i<=WINDOW;i++){
        if((i-1u)%48u==0)
            input(r,DOWN|(((i-1u)/48u)&1u?RIGHT:LEFT));
        frames(r,1u);
        Sample now=sample(r->core,&r->symbols);
        require(r,now.game.battle==BATTLE_DODGE&&now.game.battle_range&&
                 !now.game.battle_depth_ticks&&now.game.battle_focus==ready.battle_focus&&
                 now.game.battle_progress==ready.battle_progress&&
                 now.game.battle_damage==ready.battle_damage,
                 "safe moving fight does not earn a victory or take a hit");
        if(combat_mode4(now.display))valid++;
        if(combat_mode4(now.display)&&combat_mode4(prior.display)&&
           ((now.display^prior.display)&0x10u)){
            if(flips){unsigned gap=i-last_flip;if(gap>longest)longest=gap;if(gap>2u)over_two++;}
            last_flip=i;flips++;
        }
        int x=story_brawl_x(&now.game);
        if(x<min_x)min_x=x;
        if(x>max_x)max_x=x;
        prior=now;
        /* Keep every actual scanout for a source-matched continuous clip.
           This is host capture only and never adds emulated cycles. */
        char name[32];snprintf(name,sizeof name,"motion-%03u",i-1u);
        capture(r,name,0);
        if(i==48u)picture(r,"left");
        if(i==96u)picture(r,"right");
    }
    input(r,0);
    require(r,valid==WINDOW&&flips>0&&prior.video-start.video==WINDOW&&
             min_x<=-40&&max_x>=40&&combat_clock_matches(start,prior),
             "complete moving-brawler cadence window and both sidesteps");
    printf("Active 3D combat (retreated, held lateral movement): %u video frames, %u displayed pages, %.3f page changes/s, longest complete gap %u, %u gaps over two, %u simulated ticks, x=%d..%d\n",
           WINDOW,flips,flips/(WINDOW*r->seconds_per_frame),longest,over_two,
           prior.ticks-start.ticks,min_x,max_x);
    picture(r,"moving-end");
    press(r,START,1u,90u);
    Story exited=state(r);
    require(r,!exited.battle&&exited.x==approach.x&&exited.y==approach.y&&
             exited.cult_pre_wins==approach.cult_pre_wins&&exited.flags==approach.flags,
             "safe exit from the actual fight without awarding a win");
    picture(r,"exit");
}
/* Each bout is a single uninterrupted recording. Enter the district and let
 * the battle page settle before starting its clock. Every attack below is
 * a real one-frame input, timed relative to the A that began the round. */
enum { BOUT_FRAMES=180, COMBAT_AUDIO_HZ=48000 };
static unsigned bout_keys(unsigned enemy, unsigned i) {
    if (i==0) return DOWN|LEFT;
    if (i==24) return DOWN|RIGHT;
    if (i<40) return DOWN;
    /* Lore Warden: let go of UP for a moment, then tap UP and B together
       so the first jab is driven through the raised high guard. */
    if (enemy==2 && i==59) return 0;
    /* Each rival keeps its own rhythm, so the second jab waits for that
       rival's next opening. Badge Lord's inputs stay as published. */
    if (i==60 || i==(enemy==0 ? 136u : enemy==2 ? 128u : 120u)) return UP|B;
    /* Badge takes the kick during jab recovery. The other two rivals
       each receive a standalone kick in the following ordinary opening. */
    if (i==(enemy==1 ? 70u : 90u)) return UP|L;
    /* Ratio Rat's second jab lands late, so its sidestep waits until
       that jab has finished; a jab thrown mid-step is not prebaked. */
    unsigned step=enemy==0 ? 150u : 145u;
    if (i<step) return UP;
    if (i==step) return RIGHT|DOWN;
    if (i==164) return LEFT|DOWN;
    return DOWN;
}
static void combat_bout(Run *r, FILE *observations, unsigned enemy) {
    static const struct { int x,y; char station; } locations[]={
        {3,7,'P'},{17,7,'V'},{18,12,'Q'}
    };
    if (state(r).dialogue) dismiss(r);
    walk(r,locations[enemy].x,locations[enemy].y,locations[enemy].station);
    Story approach=state(r);
    require(r,!approach.battle,"approach district rival");
    press(r,A,1u,0u);
    input(r,DOWN); frames(r,60u);
    Sample start=sample(r->core,&r->symbols), previous=start;
    require(r,start.game.battle==BATTLE_DODGE && start.game.cult_enemy==enemy && !start.game.battle_damage &&
              story_brawl_z(&start.game)==BRAWL_FAR && combat_mode4(start.display),
              "active combat settled before filming");
    unsigned flips=0, last_flip=0, longest=0, jab_hits=0, kick_hits=0, linked_hits=0;
    /* The framebuffer can trail the software state by a rendered page.
       Read the four solid enemy HP bars directly from native scanout. */
    color_t full_hp=r->pixels[14*WIDTH+149];
    unsigned last_keys=DOWN;
    int min_x=0,max_x=0,max_z=BRAWL_FAR;
    r->record_audio=1;
    for (unsigned i=0;i<BOUT_FRAMES;i++) {
        unsigned keys=bout_keys(enemy,i);
        if (keys!=last_keys) input(r,keys);
        last_keys=keys;
        frames(r,1);
        Sample now=sample(r->core,&r->symbols);
        require(r,now.game.battle==BATTLE_DODGE && now.game.cult_enemy==enemy &&
                  now.game.battle_progress==0 && combat_mode4(now.display),
                  "stay in the active round throughout the filmed cadence window");
        int flip=!!((now.display^previous.display)&0x10u);
        if (flip) {
            unsigned gap=i-last_flip;
            if (flips && gap>longest) longest=gap;
            ++flips; last_flip=i;
        }
        int x=story_brawl_x(&now.game),z=story_brawl_z(&now.game);
        if (x<min_x) min_x=x;
        if (x>max_x) max_x=x;
        if (z>max_z) max_z=z;
        unsigned contact=0;
        if (now.game.battle_damage>previous.game.battle_damage) {
            unsigned reaction=brawl_impact_kind(now.game.battle_impact);
            require(r,now.game.battle_damage==previous.game.battle_damage+1 &&
                      (reaction==BRAWL_HIT || reaction==BRAWL_LINK_HIT || reaction==BRAWL_BREAK),
                      "observed rival hit reaction on a single confirmed contact");
            /* A queued L can start a kick on the same scanout where the
               jab's contact is first visible. Its leg has not reached the
               contact pose yet. Keep the read-only sample and the event
               that actually changed the rival's health separate. */
            if (reaction==BRAWL_LINK_HIT) {
                ++linked_hits; ++kick_hits; contact=3;
            } else if (story_brawl_is_kick(&now.game) &&
                       story_brawl_attack_ticks(&now.game)<=STORY_BRAWL_KICK_CONTACT) {
                ++kick_hits; contact=2;
            } else {
                ++jab_hits; contact=1;
            }
        }
        unsigned visible_damage=0;
        for (unsigned bar=0;bar<STORY_BRAWL_HP;bar++)
            visible_damage+=r->pixels[14*WIDTH+149+bar*22u]!=full_hp;
        unsigned film_index=enemy*BOUT_FRAMES+i;
        char name[32];
        snprintf(name,sizeof name,"bout-%03u",film_index); capture(r,name,0);
        require(r,fprintf(observations,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
                film_index,enemy,now.video,now.ticks,keys,!!(now.display&0x10u),flip,
                now.game.battle_timer,now.game.battle_focus,x,z,now.game.battle_damage,
                story_brawl_attack_ticks(&now.game),story_brawl_is_kick(&now.game),
                brawl_impact_kind(now.game.battle_impact),now.depth,now.dropped,
                now.ticks-previous.ticks,contact,visible_damage)>0,"write per-frame combat observations");
        previous=now;
    }
    r->record_audio=0;
    require(r,flips>1 && combat_clock_matches(start,previous) &&
              min_x==-BRAWL_SIDE && max_x==BRAWL_SIDE &&
              max_z==BRAWL_CLOSE && jab_hits==2 && kick_hits==1 && linked_hits==(enemy==1),
              "lateral extremes, close jab, kick and three observed hit reactions");
    printf("Active street bout %s (world %u, tile %u,%u facing %u): %u native frames, "
           "%u displayed pages, %.3f page changes/s, longest complete gap %u, "
           "%u simulated ticks; %u jab and %u kick hits (%u linked), focus %u, dropped %u\n",
           story_enemy_name(&start.game),r->seed,approach.x,approach.y,approach.facing,BOUT_FRAMES,flips,
           flips/(BOUT_FRAMES*r->seconds_per_frame),longest,previous.ticks-start.ticks,
           jab_hits,kick_hits,linked_hits,previous.game.battle_focus,previous.dropped);
    press(r,START,1u,90u);
    Story exit=state(r);
    require(r,!exit.battle && exit.x==approach.x && exit.y==approach.y && exit.flags==approach.flags &&
              exit.cult_pre_wins==approach.cult_pre_wins,"leave the filmed bout without a win");
}
static void combat_films(Run *r) {
    char path[1024];
    int n=snprintf(path,sizeof(path),"%s/bouts.csv",r->directory);
    require(r,n>0 && (size_t)n<sizeof(path),"combat CSV path fits");
    FILE *observations=fopen(path,"wx");
    require(r,observations!=NULL,"new combat observations file");
    fputs("film_frame,rival,video_frame,story_ticks,keys,display_page,flip,battle_timer,focus,"
          "fighter_x,fighter_z,damage,attack_ticks,kick,impact,queue_depth,dropped,tick_delta,contact,visible_damage\n",
          observations);
    for (unsigned enemy=0;enemy<3;enemy++) combat_bout(r,observations,enemy);
    require(r,!ferror(observations) && !fclose(observations),"finish combat observations");
    puts("PASS active combat presentation probe; ordinary inputs, no game-memory writes, zero dropped samples or emulator errors");
}
/* Film a whole voluntary street encounter, including the first A and the
 * transition between rounds. The independent timing windows above start
 * after setup; this visit keeps the travel, first draw and result on screen. */
static void street_quick(Run *r) {
    walk(r,17,7,'V');
    Story before=state(r);
    require(r,!before.battle && !before.dialogue,"Badge Lord street approach");
    r->record_audio=1;
    frames(r,1); picture(r,"quick-approach"); frames(r,44);
    unsigned last=0, first=0, stance=0, deflect=0, link=0, round_two=0, finish=0, win=0;
    int min_x=0,max_z=BRAWL_FAR,pushed=0;
    for (unsigned i=0;i<270;i++) {
        unsigned keys=0;
        if (i==0) keys=A;
        else if (i<60) {
            keys=DOWN;
            if (i==1) keys|=LEFT;
            if (i==25) keys|=RIGHT;
            if (i==40) keys|=R;
        } else {
            keys=UP;
            /* Badge covers a center-line jab in this guard window. The next
               beat exposes the target and lets Danny link his follow-up. */
            if (i==72 || (i>=90 && i%STORY_BATTLE_BEAT==0)) keys|=B;
            if (i>=90 && i%STORY_BATTLE_BEAT==10) keys|=L;
        }
        if (finish) keys=0; /* Let the last impact play out at native speed. */
        if (keys!=last) input(r,keys);
        last=keys; frames(r,1);
        Story now=state(r);
        require(r,now.battle!=BATTLE_MENU,"no tactics interruption on street entry or round transition");
        if (now.battle==BATTLE_DODGE) {
            require(r,now.cult_enemy==1 && !now.dialogue && now.x==before.x && now.y==before.y,
                    "fight stays active at the original Badge Lord encounter");
            if (!first) {
                require(r,i<32 && !now.battle_choice,"one A starts a FACTS fight");
                first=i+1; picture(r,"quick-start");
            }
            if (!stance && now.battle_choice==1) {
                stance=1; picture(r,"quick-stance");
            }
            if (!deflect && brawl_impact_kind(now.battle_impact)==BRAWL_DEFLECT) {
                deflect=1; picture(r,"quick-deflect");
            }
            if (!link && brawl_impact_kind(now.battle_impact)==BRAWL_LINK_HIT) {
                link=1; picture(r,"quick-link");
            }
            if (!round_two && now.battle_progress==1) {
                require(r,now.battle_choice==1,"live CARE stance carries into round two");
                round_two=1; picture(r,"quick-round-two");
            }
            int x=story_brawl_x(&now),z=story_brawl_z(&now);
            if (x<min_x) min_x=x;
            if (z>max_z) max_z=z;
            if (deflect && !link && z<BRAWL_CLOSE) pushed=1;
        } else if (now.battle==BATTLE_STREET_FINISH) {
            require(r,round_two && (now.cult_pre_wins&2u),"last contact earns the real street win");
            if (!finish) picture(r,"quick-finish");
            ++finish;
        } else if (first) {
            require(r,!now.battle && !now.dialogue && now.cult_pre_wins==(before.cult_pre_wins|2u) &&
                      now.flags==before.flags && now.x==before.x && now.y==before.y,
                      "two-round victory returns to the same location with the Badge win");
            win=1; break;
        }
    }
    require(r,first && stance && deflect && pushed && link && round_two && finish && win && min_x==-BRAWL_SIDE &&
              max_z==BRAWL_CLOSE,"uninterrupted quick-start, sidestep, live stance, linked kick and win");
    input(r,0); frames(r,28); picture(r,"quick-result"); frames(r,35);
    tap(r,B); require(r,state(r).dialogue,"optional outcome conversation on B after control returns");
    picture(r,"quick-conversation"); frames(r,75);
    r->record_audio=0;
    printf("PASS street quick-start, Badge Lord world %u at %u,%u: one A entered active control "
           "with entry latency %u VBlank intervals; live CARE stance, sidestep, guarded jab, two rounds, linked kick, "
           "winning impact observed for %u frames, no tactics interruption, dropped inputs or emulator errors\n",
           r->seed,before.x,before.y,first,finish);
}
#include "park_spar_probe.h"

/* This calls the actual New Game menu on the probe's in-memory slot.
 * The source game removes each selected layout from its 192-entry bag. */
static void draw_next_world(Run *r) {
    tap(r,START); press(r,B,1u,140u);
    require(r,state(r).quit && !word(r->core,r->symbols.active),"return fresh slot to menu");
    press(r,A,32u,127u); press(r,A,32u,152u);
    r->seed=word(r->core,r->symbols.world);
    require(r,r->seed<STORY_WORLD_LAYOUTS && state(r).cinema==CINE_OPEN,"new cartridge world");
    story_world_set(r->seed); tap(r,B);
    require(r,!state(r).dialogue,"dismiss new opening");
}

enum CampaignRoute {
    CAMPAIGN, WORKSHOPS, LENDING, STREET_COMBAT, PARK_SPAR, STREET_QUICK, MATCHED_COMBAT
};
static void campaign(Run *r, enum CampaignRoute mode) {
    int workshop_run=mode==WORKSHOPS, lending_run=mode==LENDING;
    frames(r,1650u);
    press(r,START,32u,127u); press(r,A,32u,127u); press(r,A,32u,152u);
    r->seed=word(r->core,r->symbols.world);
    require(r,r->seed<STORY_WORLD_LAYOUTS && state(r).cinema==CINE_OPEN,"fresh New Game");
    story_world_set(r->seed);
    tap(r,B); require(r,!state(r).dialogue,"B skips opening");
    if (mode==STREET_COMBAT || mode==MATCHED_COMBAT) {
        if (mode==MATCHED_COMBAT) {
            /* Match the published previous film's district and approach. */
            unsigned draws=1;
            while (r->seed!=152u && draws<STORY_WORLD_LAYOUTS) {
                draw_next_world(r); ++draws;
            }
            require(r,r->seed==152u,"previous release comparison layout selected through New Game");
            printf("Matched previous release world %u after %u ordinary New Game draw(s)\n",r->seed,draws);
        }
        combat_cadence(r);combat_films(r);return;
    }
    if(mode==PARK_SPAR){park_spar(r);return;}
    if(mode==STREET_QUICK){street_quick(r);return;}
    if (workshop_run) {
        /* Some layouts keep all workshop doors in place. Use New Game on
         * the probe's fresh in-memory slot until the laundry actually moves.
         * The game's own nonrepeating pool bounds the number of attempts. */
        for (unsigned draws=1;;draws++) {
            int x,y;
            require(r,story_neighborhood_position(0,&x,&y),"find laundry in New Game");
            if (x!=2 || y!=2) break;
            require(r,draws<STORY_WORLD_LAYOUTS,"a relocated door in the seed pool");
            draw_next_world(r);
        }
        /* Use the storefront control before earning a single story flag. */
        tap(r,B);
        require(r,state(r).paused && state(r).neighborhood_cursor==STORY_POTHEADS_WORKSHOP,
                "fresh storefront job board selects the staff room");
        picture(r,"job-board");
        tap(r,A);
        require(r,!state(r).paused && state(r).neighborhood_target==STORY_POTHEADS_WORKSHOP+1u,
                "track the staff room from the board");
        walk(r,20,9,0);tap(r,A);
        finish_workshop(r,STORY_POTHEADS_WORKSHOP,"first-job");
        Story first_job=state(r);
        require(r,!first_job.flags && !first_job.neighborhood_target &&
                first_job.work==2u && first_job.interior_done==(1u<<STORY_POTHEADS_WORKSHOP),
                "first job pays before letter and restores main route");
    } else if (!lending_run) test_turn(r);
    walk(r,4,5,'L'); tap(r,A);
    require(r,state(r).cinema==CINE_LETTER,"letter scene"); dismiss(r);
    walk(r,11,7,'C'); tap(r,A);
    require(r,state(r).cinema==CINE_BORE,"BORE clerk");
    if (!workshop_run && !lending_run) {
        tap(r,A); press(r,A,1u,5u);
        require(r,state(r).page==2u,"stamp page reached");
        for (unsigned i=0;i<19;i++) {
            char name[28]; snprintf(name,sizeof(name),"stamp-%02u",i);
            picture(r,name); frames(r,6u);
        }
    }
    dismiss(r); walk(r,8,11,'F'); tap(r,A);
    require(r,state(r).cinema==CINE_MARA,"Mara promise"); dismiss(r);
    require(r,state(r).flags==STORY_ALL,"earned letter, stamp, promise");
    if (workshop_run) { workshops(r); return; }
    if (lending_run) { lending(r); return; }
    walk(r,19,5,'B'); tap(r,A); dismiss(r);
    require(r,state(r).choosing && !state(r).choice,"BOARD choice offered");
    picture(r,"board"); tap(r,A); dismiss(r);
    require(r,state(r).life_stage==STORY_LIFE_WAIT && state(r).day_number==1,"numbered day one");
    wait_for_day(r,2u,STORY_LIFE_CLINIC); picture(r,"day-two"); dismiss(r);
    walk(r,16,5,'K'); tap(r,A);
    require(r,state(r).cinema==CINE_CLINIC,"first clinic consultation");
    picture(r,"first-clinic"); dismiss(r);
    walk(r,8,11,'F'); tap(r,A);
    require(r,state(r).activity==STORY_ACT_CHAIR_CAFE,"cafe agreement offered");
    picture(r,"cafe-offer"); tap(r,A);
    require(r,state(r).activity==STORY_ACT_CHAIR_PLAN,"choice menu opened");
    Story before=state(r);
    tap(r,RIGHT); tap(r,A|B);
    Story after=state(r);
    require(r,!after.activity && !after.dialogue && after.flags==before.flags &&
            after.energy==before.energy && after.bond==before.bond,"A+B cancels without cost");
    tap(r,A); tap(r,A); if (r->outside) tap(r,RIGHT);
    require(r,state(r).activity==STORY_ACT_CHAIR_PLAN &&
            state(r).activity_choice==r->outside,"selected requested option");
    picture(r,"plan-choice"); tap(r,A);
    unsigned expected=STORY_ALL|STORY_CHAIR_AGREED|(r->outside?STORY_CHAIR_OUTSIDE:0u);
    require(r,state(r).flags==expected && state(r).dialogue,"agreement committed");
    picture(r,"agreement"); dismiss(r);
    walk(r,14,6,'R'); tap(r,A);
    require(r,state(r).activity==STORY_ACT_CHAIR_ROOF,"rooftop menu");
    picture(r,"roof-menu"); tap(r,A); tap(r,A);
    require(r,state(r).dialogue && state(r).page==1,"rehearsal question");
    picture(r,"roof-question"); dismiss(r);
    require(r,state(r).flags==(expected|STORY_CHAIR_PREPARED),"rehearsal committed");
    resume(r);
    wait_for_day(r,3u,STORY_LIFE_FINAL_CLINIC); tap(r,A);
    require(r,state(r).cinema==CINE_NOTICE && state(r).page==1u,"appointment call before the walk");
    picture(r,"day-three"); dismiss(r);
    walk(r,16,5,'K'); tap(r,A);
    require(r,state(r).cinema==CINE_FOLLOWUP,"clinic threshold scene");
    picture(r,"clinic-steps"); tap(r,A|B);
    require(r,!state(r).dialogue && state(r).life_stage==STORY_LIFE_FINAL_CLINIC,
            "threshold cancellation preserves appointment");
    tap(r,A);
    enter_consultation(r);
    require(r,state(r).cinema==CINE_LAST_CLINIC && state(r).dialogue &&
            !state(r).page,"consultation starts");
    Story consult=state(r);
    int page_count=0;
    const StoryPage *pages=story_pages(&consult,&page_count);
    require(r,page_count==5 && strstr(pages[0].line2,"cancer") &&
            (strstr(pages[4].line1,"roof") || strstr(pages[4].line2,"roof")),
            "prepared consultation script");
    unsigned mara_lines=0;
    for (int page=0;page<page_count;page++) {
        if (!strcmp(pages[page].speaker,"MARA")) ++mara_lines;
    }
    require(r,mara_lines==(r->outside?0u:1u) &&
            !!story_clinic_mara_present(&consult)==!r->outside,"consultation attendance");
    for (unsigned i=0;i<5;i++) {
        char name[32]; snprintf(name,sizeof(name),"consultation-%u",i);
        require(r,state(r).cinema==CINE_LAST_CLINIC && state(r).page==i,"consultation dialogue order");
        picture(r,name); tap(r,A);
    }
    require(r,!state(r).dialogue && state(r).life_stage==STORY_LIFE_LAST_WORK,"consultation ended");
    walk(r,8,11,'F'); tap(r,A);
    Story menu=state(r);
    require(r,menu.activity && !menu.dialogue &&
            !strcmp(story_chair_menu_option(&menu,0),"REFLECT") &&
            !strcmp(story_chair_menu_option(&menu,1),"CAFE TIME"),"reflection or cafe time menu");
    picture(r,"reflection-menu");
    tap(r,A|B);
    after=state(r);
    require(r,!after.activity && !after.dialogue && after.flags==menu.flags &&
            after.energy==menu.energy && after.bond==menu.bond,"cancel reflection menu without cost");
    tap(r,A); tap(r,RIGHT); tap(r,A);
    Story ordinary=state(r);
    require(r,ordinary.dialogue && !ordinary.activity,"ordinary cafe conversation");
    pages=story_pages(&ordinary,&page_count);
    /* The new four-page optional farewell replaces the old two-page
       walking invitation. Check the new story and keep the distinct
       branch-specific Spare Chair reflection assertion below. */
    require(r,page_count==4 && !strcmp(pages[0].speaker,"MARA") &&
            !strcmp(pages[0].line1,"You made it back.") &&
            !strcmp(pages[3].line2,"I'll tell you where."),
            "ordinary post-clinic visit");
    require(r,ordinary.life_stage==STORY_LIFE_LAST_WORK &&
            ordinary.flags==menu.flags && ordinary.energy==menu.energy &&
            ordinary.bond==menu.bond,"farewell changes no campaign rewards");
    picture(r,"ordinary-cafe"); dismiss(r);
    tap(r,A); tap(r,A);
    Story reflection=state(r);
    pages=story_pages(&reflection,&page_count);
    require(r,reflection.cinema==CINE_MARA && reflection.dialogue && page_count==3 &&
            story_chair_stage(&reflection)==STORY_CHAIR_REFLECTION &&
            (strstr(pages[0].line1,r->outside?"umbrella":"pencil") ||
             strstr(pages[0].line2,r->outside?"umbrella":"pencil")),"branch-specific cafe reflection");
    picture(r,"reflection"); dismiss(r);
    printf("PASS %s, %u walked tiles, world %u, zero dropped input and emulator errors\n",
           r->outside?"WAIT OUTSIDE":"TAKE NOTES",r->moves,r->seed);
}
int main(int argc, char **argv) {
    static const struct { const char *name; enum CampaignRoute mode; } routes[]={
        {"notes",CAMPAIGN}, {"outside",CAMPAIGN}, {"workshops",WORKSHOPS}, {"lending",LENDING},
        {"combat",STREET_COMBAT}, {"combat-matched",MATCHED_COMBAT}, {"spar",PARK_SPAR}, {"quick",STREET_QUICK}
    };
    unsigned route_count=sizeof(routes)/sizeof(routes[0]), selected=0;
    while (argc==5 && selected<route_count && strcmp(argv[4],routes[selected].name)) ++selected;
    if (argc!=5 || selected==route_count) {
        fprintf(stderr,"usage: %s ROM MATCHING_ELF NEW_DIRECTORY notes|outside|workshops|lending|combat|combat-matched|spar|quick\n",argv[0]);
        return 2;
    }
    enum CampaignRoute mode=routes[selected].mode;
    Run r={.directory=argv[3],.outside=!strcmp(argv[4],"outside")};
    if (mode==PARK_SPAR) r.clip_prefix="park";
    if (mode==STREET_QUICK) r.clip_prefix="quick";
    uint32_t elf_crc=0,rom_crc=0; size_t matched=0;
    if (!load_symbols(argv[1],argv[2],&r.symbols,&matched,&elf_crc)) return 2;
    if (mkdir(r.directory,0777)) { perror(r.directory); return 2; }
    char path[1024];
    int n=snprintf(path,sizeof(path),"%s/frames.csv",r.directory);
    if (n<0 || (size_t)n>=sizeof(path) || !(r.timeline=fopen(path,"wx"))) return 2;
    n=snprintf(path,sizeof(path),"%s/inputs.csv",r.directory);
    if (n<0 || (size_t)n>=sizeof(path) || !(r.inputs=fopen(path,"wx"))) return 2;
    fputs("capture,video_frame,seconds,story_ticks,day,day_frame,stage,x,y,flags_hex,cinema,cinema_frame,dialogue,page,activity,choice,queue_depth,dropped,seed\n",r.timeline);
    fputs("video_frame,keys\n",r.inputs);
    mLogSetDefaultLogger(&logger); r.core=mCoreFind(argv[1]);
    if (!r.core) return 2;
    mCoreInitConfig(r.core,NULL);
    if (!r.core->init(r.core) || r.core->platform(r.core)!=mPLATFORM_GBA ||
        !mCoreLoadFile(r.core,argv[1])) return 2;
    unsigned width=0,height=0;
    r.core->desiredVideoDimensions(r.core,&width,&height);
    if (width!=WIDTH || height!=HEIGHT) return 2;
    color_t *pixels=calloc(WIDTH*HEIGHT,sizeof(*pixels));
    if (!pixels) return 2;
    r.pixels=pixels;
    r.core->setVideoBuffer(r.core,pixels,WIDTH); r.core->reset(r.core);
    if (mode==STREET_COMBAT || mode==MATCHED_COMBAT || r.clip_prefix) {
        n=snprintf(path,sizeof(path),"%s/game.s16le",r.directory);
        if (n<0 || (size_t)n>=sizeof(path) || !(r.combat_audio=fopen(path,"wbx"))) return 2;
        /* Both supported capture hosts are little-endian; the raw audio
           format below is also passed explicitly to the encoder. */
        uint16_t endian=1;
        if (*(uint8_t *)&endian!=1 || sizeof(short)!=2) return 2;
        r.core->setAudioBufferSize(r.core,2048);
        for (int ch=0;ch<2;ch++)
            blip_set_rates(r.core->getAudioChannel(r.core,ch),r.core->frequency(r.core),COMBAT_AUDIO_HZ);
        require(&r,r.core->frequency(r.core)==16777216 && r.core->frameCycles(r.core)==280896,
                "exact GBA frame clock for combat MP4");
    }
    r.core->checksum(r.core,&rom_crc,mCHECKSUM_CRC32);
    r.seconds_per_frame=(double)r.core->frameCycles(r.core)/r.core->frequency(r.core);
    printf("mGBA %s, ROM CRC32 %08x, ELF CRC32 %08x, %zu matching load bytes, %.9f Hz\n",
           projectVersion,rom_crc,elf_crc,matched,1/r.seconds_per_frame);
    campaign(&r,mode);
    int error=ferror(r.timeline) || ferror(r.inputs);
    if (fclose(r.timeline)) error=1;
    if (fclose(r.inputs)) error=1;
    if (r.combat_audio && fclose(r.combat_audio)) error=1;
    mCoreConfigDeinit(&r.core->config); r.core->deinit(r.core); free(pixels);
    return error?1:0;
}
