/* SPDX-License-Identifier: GPL-3.0-only
 * Flat project transactions: FPC1 payloads inside FPS1 sectors.
 * Include after both codecs. Main-loop only; caller owns scratch and
 * must capture/apply live state under the established audio guard.
 * No legacy records, implicit formatting or preset reads.
 */
_Static_assert(FPC_MAX==FPS_RECORD_MAX,"snapshot/store capacity");
enum { FPT_OK=0, FPT_EMPTY=1, FPT_IO=2, FPT_INVALID=3 };
/* A valid committed FPS1 record (including a tombstone) is the marker
 * written LAST by the new layout formatter. Never mount a blank or
 * legacy partition for normal writes. The directory itself is volatile.
 */
static int fpt_mount_owned(void)
{
    if(fps_mount())return FPT_IO;
    for(uint32_t k=0;k<FLAT_PROJECT_COUNT;k++)
        if(fps_dir.sector[k]!=FPS_NONE)return FPT_OK;
    fps_dir.ready=0;
    return FPT_INVALID;
}
/* Called ONLY after the outer destructive formatter has completed all
 * owned erases, including preset and auxiliary data. Re-read the entire
 * project partition: a partial/foreign/nonblank partition is not blank.
 * A single durable tombstone establishes ownership without consuming a
 * logical project slot. Thereafter overwrites/deletions retain a marker.
 */
static int fpt_initialize_blank(void)
{
    uint8_t page[256];
    fps_dir.ready=0;
    for(uint32_t off=FPS_BASE;off<FPS_END;off+=sizeof page){
        if(fps_read(off,page,sizeof page))return FPT_IO;
        for(uint32_t i=0;i<sizeof page;i++)
            if(page[i]!=255u)return FPT_INVALID;
    }
    if(fps_mount() || fps_save(0u,0,0))return FPT_IO;
    return fpt_mount_owned();
}
static int fpt_commit(uint32_t slot,const uint8_t *wire,uint32_t n)
{
    if(slot>=FLAT_PROJECT_COUNT)return FPT_INVALID;
    if(!fps_dir.ready)return FPT_IO;
    if(fps_save(slot,wire,n)){
        /* A write may actually have committed. Reconstruct the directory
         * before another transaction; do not claim this operation succeeded. */
        (void)fpt_mount_owned();
        return FPT_IO;
    }
    return FPT_OK;
}
static int fpt_save(const project_t *p,const fpc_meta_t *m,uint8_t *wire,uint32_t cap)
{
    if(!m || m->slot>=FLAT_PROJECT_COUNT)return FPT_INVALID;
    if(!fps_dir.ready)return FPT_IO;
    uint32_t n=fpc_encode(p,m,wire,cap);
    if(!n)return FPT_INVALID;
    return fpt_commit(m->slot,wire,n);
}
/* Outputs are caller-owned staging, NEVER the live performance. Only
 * FPT_OK permits publication. Empty, wrong-slot, malformed and unreadable
 * records leave the sounding performance alone.
 */
static int fpt_read(uint32_t slot,uint8_t *wire,uint32_t cap,uint32_t *n)
{
    if(slot>=FLAT_PROJECT_COUNT || !wire || !n || cap<FPC_MAX)return FPT_INVALID;
    if(fps_load(slot,wire,cap,n))return FPT_IO;
    return *n?FPT_OK:FPT_EMPTY;
}
static int fpt_decode(uint32_t slot,const uint8_t *wire,uint32_t n,project_t *p,fpc_meta_t *m)
{
    if(!p || !m || !fpc_decode(wire,n,p,m) || m->slot!=slot)return FPT_INVALID;
    return FPT_OK;
}
static int fpt_load(uint32_t slot,project_t *p,fpc_meta_t *m,uint8_t *wire,uint32_t cap)
{
    uint32_t n=0;
    int rc=fpt_read(slot,wire,cap,&n);
    return rc?rc:fpt_decode(slot,wire,n,p,m);
}
static int fpt_clear(uint32_t slot)
{
    return fpt_commit(slot,0,0);
}
static int fpt_rename(uint32_t slot,const char *name,project_t *p,fpc_meta_t *m,
                      uint8_t *wire,uint32_t cap)
{
    if(!name)return FPT_INVALID;
    int rc=fpt_load(slot,p,m,wire,cap);
    if(rc)return rc;
    memset(m->name,0,sizeof m->name);
    for(uint32_t i=0;i<MPR_NAME && name[i];i++)m->name[i]=(uint8_t)name[i];
    return fpt_save(p,m,wire,cap);
}
