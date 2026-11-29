/* Play The Spare Chair and the workshops with a real mGBA core. No cheats, emulator states,
 * ROM patches or emulated memory writes. The host map supplies directions.
 * Build: cc -std=c11 -O2 -Wall -Wextra -Werror -Isrc tools/campaign_probe.c
 *        src/story.c src/studio.c -lmgba -o /tmp/campaign_probe
 * Run:   /tmp/campaign_probe ROM MATCHING_ELF NEW_DIRECTORY notes|outside|workshops
 * Both choices start at cartridge boot with a fresh, in-memory SRAM.
 * All PNGs are native 240x160 scanouts. clinic-entry-000..143 are
 * consecutive frames spanning the exterior-to-consultation cut.
 */
#define _XOPEN_SOURCE 700
#include "story.h"
#include "interior_tasks.h"
#include "interior_save.h"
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
typedef struct { Symbol game, ticks, active, read, write, dropped, world; } Symbols;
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
        ok=symbols->world.size>=4u && is_ram(symbols->world,symbols->world.size) &&
            is_ram(symbols->game,sizeof(Story)) && is_ram(symbols->ticks,4u) &&
            is_ram(symbols->active,4u) && is_ram(symbols->read,4u) &&
            is_ram(symbols->write,4u) && is_ram(symbols->dropped,4u);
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
    Symbols symbols;
    const char *directory;
    FILE *timeline, *inputs;
    double seconds_per_frame;
    unsigned seed, outside, moves;
} Run;

static Story state(Run *r) { return sample(r->core,&r->symbols).game; }

static void require(Run *r, int ok, const char *message) {
    if (ok) return;
    Sample s=sample(r->core,&r->symbols);
    fprintf(stderr,"FAIL %s at video %u, tick %u, tile (%u,%u), facing %u, "
            "flags %02x, day %u/%u, stage %u, cinema %u, dialogue %u/%u, "
            "activity %u, pause %u, old_keys %u\n",message,s.video,s.ticks,
            s.game.x,s.game.y,s.game.facing,s.game.flags,s.game.day_number,
            s.game.day_frame,s.game.life_stage,s.game.cinema,s.game.dialogue,
            s.game.page,s.game.activity,s.game.paused,s.game.old_keys);
    exit(1);
}
static void frames(Run *r, unsigned n) {
    while (n--) {
        uint32_t frame=r->core->frameCounter(r->core);
        r->core->runFrame(r->core);
        require(r,r->core->frameCounter(r->core)==frame+1u,"one native video frame");
        require(r,!word(r->core,r->symbols.dropped) && !emulator_errors,
                "no dropped samples or emulator errors");
        for (int ch=0;ch<2;ch++) {
            struct blip_t *audio=r->core->getAudioChannel(r->core,ch);
            if (audio) blip_clear(audio);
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
            "Load Game restores full chair flags, tile, stage, day and seed");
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

static void complete_workshop(Run *r, unsigned id, int first) {
    /* The journal entrance also works when a nearby actor owns the B button. */
    tap(r,START); tap(r,SELECT); tap(r,R);
    Story s=state(r);
    require(r,story_interior_id(&s)==(int)id && !s.interior_room,"entered from the street journal");
    approach_fixture(r,id,'>'); tap(r,A);
    require(r,state(r).interior_room==1u,"walked through workroom door");
    if (first) picture(r,"workshop-room");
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
        if (step==2 && first) picture(r,"workshop-result");
        tap(r,A);
    }
    tap(r,B);
    require(r,!state(r).activity,"building exit");
}

static void workshops(Run *r) {
    Story before=state(r);
    const unsigned id=0; /* Elsie's laundry, with one dial, timing and pattern round. */
    int x,y;
    require(r,story_neighborhood_position(id,&x,&y) && (x!=2 || y!=2),"laundry moved from the canonical door");
    walk(r,2,2,0);
    Story street=state(r);
    require(r,street.x==x && street.y==y && !street.interior_done,"new slot at seeded workshop door");
    complete_workshop(r,id,1);
    Story earned=state(r);
    unsigned reward=interior_tasks[id].reward;
    require(r,earned.interior_done==(1u<<id) && earned.x==x && earned.y==y &&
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
           "3 rounds twice, SRAM CRC, reload, zero dropped input or emulator errors\n",
           story_neighborhood_name(id),r->seed,2,2,x,y,replay.slot,replay.interior_done);
}

static void campaign(Run *r, int workshop_run) {
    frames(r,1650u);
    press(r,START,32u,127u); press(r,A,32u,127u); press(r,A,32u,152u);
    r->seed=word(r->core,r->symbols.world);
    require(r,r->seed<STORY_WORLD_LAYOUTS && state(r).cinema==CINE_OPEN,"fresh New Game");
    story_world_set(r->seed);
    tap(r,B); require(r,!state(r).dialogue,"B skips opening");
    if (workshop_run) {
        /* Some layouts keep all workshop doors in place. Use New Game on
         * the probe's fresh in-memory slot until the laundry actually moves.
         * The game's own nonrepeating pool bounds the number of attempts. */
        for (unsigned draws=1;;draws++) {
            int x,y;
            require(r,story_neighborhood_position(0,&x,&y),"find laundry in New Game");
            if (x!=2 || y!=2) break;
            require(r,draws<STORY_WORLD_LAYOUTS,"a relocated door in the seed pool");
            tap(r,START); press(r,B,1u,140u);
            require(r,state(r).quit && !word(r->core,r->symbols.active),"return fresh slot to menu");
            press(r,A,32u,127u); press(r,A,32u,152u);
            r->seed=word(r->core,r->symbols.world);
            require(r,r->seed<STORY_WORLD_LAYOUTS && state(r).cinema==CINE_OPEN,"new cartridge world");
            story_world_set(r->seed); tap(r,B);
            require(r,!state(r).dialogue,"dismiss new opening");
        }
    } else test_turn(r);
    walk(r,4,5,'L'); tap(r,A);
    require(r,state(r).cinema==CINE_LETTER,"letter scene"); dismiss(r);
    walk(r,11,7,'C'); tap(r,A);
    require(r,state(r).cinema==CINE_BORE,"BORE clerk");
    if (!workshop_run) {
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
    require(r,page_count>0 && strstr(pages[0].line2,"walk"),"ordinary post-clinic visit");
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
    if (argc!=5 || (strcmp(argv[4],"notes") && strcmp(argv[4],"outside") && strcmp(argv[4],"workshops"))) {
        fprintf(stderr,"usage: %s ROM MATCHING_ELF NEW_DIRECTORY notes|outside|workshops\n",argv[0]); return 2;
    }
    Run r={.directory=argv[3],.outside=!strcmp(argv[4],"outside")};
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
    r.core->setVideoBuffer(r.core,pixels,WIDTH); r.core->reset(r.core);
    r.core->checksum(r.core,&rom_crc,mCHECKSUM_CRC32);
    r.seconds_per_frame=(double)r.core->frameCycles(r.core)/r.core->frequency(r.core);
    printf("mGBA %s, ROM CRC32 %08x, ELF CRC32 %08x, %zu matching load bytes, %.9f Hz\n",
           projectVersion,rom_crc,elf_crc,matched,1/r.seconds_per_frame);
    campaign(&r,!strcmp(argv[4],"workshops"));
    int error=ferror(r.timeline) || ferror(r.inputs);
    if (fclose(r.timeline)) error=1;
    if (fclose(r.inputs)) error=1;
    mCoreConfigDeinit(&r.core->config); r.core->deinit(r.core); free(pixels);
    return error?1:0;
}
