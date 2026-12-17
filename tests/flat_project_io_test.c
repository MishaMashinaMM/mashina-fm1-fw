/* SPDX-License-Identifier: GPL-3.0-only */
#define FLAT_PROJECT_IO_FIXTURE 1
#include "flat_project_codec_test.c"
#include "../firmware/src/flat_project_store.c"
#include "../firmware/src/flat_project_io.c"
static uint8_t nor[FPS_END-FPS_BASE];
static uint32_t writes;
static int fail_read,fail_prog;
static int fps_read(uint32_t off,void *dst,uint32_t n)
{
    if(fail_read || off<FPS_BASE || off>=FPS_END || n>FPS_END-off)return -1;
    memcpy(dst,nor+off-FPS_BASE,n);return 0;
}
static int fps_erase(uint32_t off)
{
    if(off<FPS_BASE || off>=FPS_END || off%FPS_SECTOR)return -1;
    writes++;memset(nor+off-FPS_BASE,255,FPS_SECTOR);return 0;
}
static int fps_prog(uint32_t off,const void *src,uint32_t n)
{
    if(off<FPS_BASE || off>=FPS_END || n>FPS_END-off || (off%256u)+n>256u)return -1;
    const uint8_t *p=src;
    writes++;
    if(fail_prog==1)return -1;
    for(uint32_t i=0;i<n;i++){
        uint8_t *d=nor+off-FPS_BASE+i;
        if((*d&p[i])!=p[i])return -1;
        *d&=p[i];
    }
    if(fail_prog==2 && off%FPS_SECTOR==0)return -1;
    return 0;
}
int main(void)
{
    int bad=0,ok=1;
    fixture();
    memset(nor,255,sizeof nor);
    bad+=ck("blank partition not owned, normal save locked",fpt_mount_owned()==FPT_INVALID &&
        fpt_save(&src,&meta,r,sizeof r)==FPT_IO && !writes);
    nor[0]=0;
    bad+=ck("legacy/foreign data rejected without erasure",fpt_initialize_blank()==FPT_INVALID && !writes);
    nor[0]=255;fail_read=1;
    bad+=ck("read error cannot initialize or unlock",fpt_initialize_blank()==FPT_IO && !writes);
    fail_read=0;
    bad+=ck("explicit blank initialization commits durable ownership",!fpt_initialize_blank()&&!fpt_mount_owned());
    bad+=ck("initial marker does not occupy logical project 01",fpt_load(0,&dst,&decoded,r,sizeof r)==FPT_EMPTY);
    for(uint32_t k=0;k<FLAT_PROJECT_COUNT;k++){
        meta.slot=(uint8_t)k;src.t[0].p[P_ATK]=(int16_t)k;
        if(fpt_save(&src,&meta,r,sizeof r))ok=0;
    }
    bad+=ck("all 27 independent project snapshots saved",ok&&!fpt_mount_owned());
    for(uint32_t k=0;k<FLAT_PROJECT_COUNT;k++)
        if(fpt_load(k,&dst,&decoded,r,sizeof r)||decoded.slot!=k||dst.t[0].p[P_ATK]!=k||
           decoded.source[0]!=45 || dst.t[5].engine!=ENGI_FM6)ok=0;
    bad+=ck("all snapshots reload with shared provenance but distinct sounds",ok);
    bad+=ck("rename preserves sound and source",!fpt_rename(26,"RENAMED",&dst,&decoded,r,sizeof r)&&
        !fpt_load(26,&dst,&decoded,r,sizeof r)&&!memcmp(decoded.name,"RENAMED",7)&&
        dst.t[0].p[P_ATK]==26&&decoded.source[0]==45);
    meta.slot=0;src.t[0].p[P_ATK]=99;
    fail_prog=1;
    bad+=ck("torn write reports failure and remounts",fpt_save(&src,&meta,r,sizeof r)==FPT_IO);
    fail_prog=0;
    bad+=ck("torn write leaves prior snapshot",!fpt_load(0,&dst,&decoded,r,sizeof r)&&dst.t[0].p[P_ATK]==0);
    fail_prog=2;
    bad+=ck("ambiguous commit reports failure but directory recovers",fpt_save(&src,&meta,r,sizeof r)==FPT_IO);
    fail_prog=0;
    bad+=ck("fully committed replacement survives reported driver error",!fpt_load(0,&dst,&decoded,r,sizeof r)&&dst.t[0].p[P_ATK]==99);
    /* A valid FPS envelope with an invalid or wrong-slot FPC payload is
     * not a valid project. Staging outputs must be discarded. */
    meta.slot=1;
    uint32_t n=fpc_encode(&src,&meta,r,sizeof r);
    bad+=ck("wrong logical slot rejected",n&&!fps_save(2,r,n)&&fpt_load(2,&dst,&decoded,r,sizeof r)==FPT_INVALID);
    r[80]^=1;
    bad+=ck("inner checksum corruption rejected",!fps_save(1,r,n)&&fpt_load(1,&dst,&decoded,r,sizeof r)==FPT_INVALID);
    bad+=ck("clear and reboot preserves deletion",!fpt_clear(26)&&!fpt_mount_owned()&&
        fpt_load(26,&dst,&decoded,r,sizeof r)==FPT_EMPTY);
    uint32_t before=writes;
    bad+=ck("cannot initialize over an owned pool",fpt_initialize_blank()==FPT_INVALID&&writes==before);
    bad+=ck("explicit remount restores access after refused format",!fpt_mount_owned()&&
        !fpt_load(0,&dst,&decoded,r,sizeof r)&&dst.t[0].p[P_ATK]==99);
    return !!bad;
}
