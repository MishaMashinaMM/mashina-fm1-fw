/* SPDX-License-Identifier: GPL-3.0-only
 * Flat, self-contained project sector pool. Stage 1: host-tested, not yet
 * wired into the device. Caller must establish ownership/format of the
 * partition before mounting it. Never mount a legacy partition as this one.
 * One latest committed record (or deletion tombstone) per logical slot.
 * Write data into a non-current sector, then commit its checked header.
 * The directory is reconstructed from flash; no mutable on-flash index.
 */
#include <stdint.h>
#ifndef FLAT_PROJECT_COUNT
#define FLAT_PROJECT_COUNT 27u
#endif
enum { FPS_SECTORS=32, FPS_SECTOR=4096, FPS_PAYLOAD_OFF=256,
       FPS_PAYLOAD_MAX=FPS_SECTOR-FPS_PAYLOAD_OFF,
       FPS_SOUND_BYTES=192+112, FPS_SETTINGS_MAX=1792,
       FPS_RECORD_MAX=32+6*FPS_SOUND_BYTES+FPS_SETTINGS_MAX };
#define FPS_BASE 0xA0000u
#define FPS_END 0xC0000u
#define FPS_MAGIC 0x31535046u /* FPS1 */
#define FPS_NONE 255u
_Static_assert(FLAT_PROJECT_COUNT>0 && FLAT_PROJECT_COUNT<=27,"reserve at least five sectors");
_Static_assert(FPS_BASE+FPS_SECTORS*FPS_SECTOR==FPS_END,"partition boundary");
_Static_assert(FPS_RECORD_MAX<=FPS_PAYLOAD_MAX,"six complete sounds and project settings fit");
typedef struct {
    uint32_t magic,slot,sequence,length,crc,reserved[2],header_crc;
} fps_header_t;
_Static_assert(sizeof(fps_header_t)==32,"commit header ABI");
static int fps_read(uint32_t off,void *dst,uint32_t n);
static int fps_erase(uint32_t off);
static int fps_prog(uint32_t off,const void *src,uint32_t n);
static struct {
    uint8_t sector[FLAT_PROJECT_COUNT],next,ready;
    uint32_t sequence[FLAT_PROJECT_COUNT],latest;
} fps_dir;
static uint32_t fps_crc_add(uint32_t c,const void *src,uint32_t n)
{
    const uint8_t *p=src;
    while(n--){
        c^=*p++;
        for(uint32_t j=0;j<8;j++)c=(c>>1)^((c&1u)?0xEDB88320u:0u);
    }
    return c;
}
static uint32_t fps_crc(const void *src,uint32_t n)
{
    return ~fps_crc_add(0xFFFFFFFFu,src,n);
}
static uint32_t fps_address(uint32_t sector)
{
    return FPS_BASE+sector*FPS_SECTOR;
}
static int fps_newer(uint32_t a,uint32_t b)
{
    return a!=b && (uint32_t)(a-b)<0x80000000u;
}
/* 1 valid, 0 erased/torn/invalid, -1 physical read failure. A zero length
 * committed record is a deletion, not an absent sector. */
static int fps_validate(uint32_t sector,fps_header_t *h)
{
    uint8_t page[256];
    uint32_t base=fps_address(sector),c=0xFFFFFFFFu;
    if(fps_read(base,h,sizeof *h))return -1;
    if(h->magic!=FPS_MAGIC || h->slot>=FLAT_PROJECT_COUNT ||
       h->length>FPS_RECORD_MAX || h->reserved[0] || h->reserved[1] ||
       h->header_crc!=fps_crc(h,28u))return 0;
    for(uint32_t off=0;off<h->length;off+=sizeof page){
        uint32_t n=h->length-off;
        if(n>sizeof page)n=sizeof page;
        if(fps_read(base+FPS_PAYLOAD_OFF+off,page,n))return -1;
        c=fps_crc_add(c,page,n);
    }
    return ~c==h->crc;
}
/* Mount only an explicitly initialized FPS1-owned partition. The future
 * device formatter/marker will enforce ownership independently. */
static int fps_mount(void)
{
    memset(&fps_dir,0,sizeof fps_dir);
    memset(fps_dir.sector,FPS_NONE,sizeof fps_dir.sector);
    int have=0;
    for(uint32_t s=0;s<FPS_SECTORS;s++){
        fps_header_t h;
        int v=fps_validate(s,&h);
        if(v<0)return 2;
        if(!v)continue;
        uint32_t k=h.slot;
        if(fps_dir.sector[k]!=FPS_NONE && h.sequence==fps_dir.sequence[k])return 2;
        if(fps_dir.sector[k]==FPS_NONE || fps_newer(h.sequence,fps_dir.sequence[k])){
            fps_dir.sector[k]=(uint8_t)s;
            fps_dir.sequence[k]=h.sequence;
        }
        if(!have || fps_newer(h.sequence,fps_dir.latest)){
            have=1;fps_dir.latest=h.sequence;fps_dir.next=(uint8_t)((s+1u)%FPS_SECTORS);
        }
    }
    fps_dir.ready=1;
    return 0;
}
static int fps_live_sector(uint32_t s)
{
    for(uint32_t k=0;k<FLAT_PROJECT_COUNT;k++)
        if(fps_dir.sector[k]==s)return 1;
    return 0;
}
/* Return 0 success (length 0 for empty/deleted), 1 invalid argument,
 * 2 storage failure. Validate before reading and verify read-back bytes. */
static int fps_load(uint32_t slot,uint8_t *dst,uint32_t cap,uint32_t *length)
{
    if(slot>=FLAT_PROJECT_COUNT || !length || (!dst && cap))return 1;
    if(!fps_dir.ready)return 2;
    *length=0;
    uint32_t s=fps_dir.sector[slot];
    if(s==FPS_NONE)return 0;
    fps_header_t h;
    if(fps_validate(s,&h)!=1 || h.slot!=slot ||
       h.sequence!=fps_dir.sequence[slot])return 2;
    if(h.length>cap)return 1;
    if(h.length && fps_read(fps_address(s)+FPS_PAYLOAD_OFF,dst,h.length))return 2;
    if(fps_crc(dst,h.length)!=h.crc)return 2;
    *length=h.length;
    return 0;
}
/* Main-loop serialized operation; no audio ISR callers. After ANY write
 * failure, remount before retrying: a header may have committed even if
 * the driver returned an error. Never erase the latest slot/tombstone. */
static int fps_save(uint32_t slot,const uint8_t *src,uint32_t length)
{
    if(slot>=FLAT_PROJECT_COUNT || length>FPS_RECORD_MAX || (!src && length))return 1;
    if(!fps_dir.ready)return 2;
    uint32_t s=FPS_NONE;
    for(uint32_t i=0;i<FPS_SECTORS;i++){
        uint32_t candidate=(fps_dir.next+i)%FPS_SECTORS;
        if(!fps_live_sector(candidate)){s=candidate;break;}
    }
    if(s==FPS_NONE)return 2;
    uint32_t base=fps_address(s);
    fps_header_t h={FPS_MAGIC,slot,fps_dir.latest+1u,length,fps_crc(src,length),{0,0},0};
    h.header_crc=fps_crc(&h,28u);
    fps_dir.ready=0;
    if(fps_erase(base))return 2;
    for(uint32_t off=0;off<length;off+=256u){
        uint32_t n=length-off;
        if(n>256u)n=256u;
        if(fps_prog(base+FPS_PAYLOAD_OFF+off,src+off,n))return 2;
    }
    if(fps_prog(base,&h,sizeof h))return 2;
    fps_header_t verify;
    if(fps_validate(s,&verify)!=1 || memcmp(&h,&verify,sizeof h))return 2;
    fps_dir.sector[slot]=(uint8_t)s;
    fps_dir.sequence[slot]=h.sequence;
    fps_dir.latest=h.sequence;
    fps_dir.next=(uint8_t)((s+1u)%FPS_SECTORS);
    fps_dir.ready=1;
    return 0;
}
