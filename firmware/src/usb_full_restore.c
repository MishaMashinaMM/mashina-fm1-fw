/* SPDX-License-Identifier: GPL-3.0-only
 * MFB1 adapter for the existing flat-project Web Library commit paths.
 * Include after editor.c, or with editor_backup.c in the simulated NOR test.
 * This is exclusively main-loop work; caller must block external MIDI and
 * modal UI input, stop voices and prevent competing editor/autosave calls.
 */
#include "usb_full_backup.h"
_Static_assert(UP_SLOTS==MFB_USERS && FLAT_PROJECT_COUNT==MFB_PROJECTS &&
               LIB_ENTRY==304u && FPC_MAX==3648u &&
               sizeof ED_BK_RAW>=MFB_SCRATCH,"MFB1 geometry");
static int mfb_apply_record(void *ctx,uint32_t i,uint8_t *raw,uint32_t n,int dry){
    (void)ctx;
    if(raw!=ED_BK_RAW || !flash_ok || !fps_dir.ready || !clean_layout_normal_writes)return 1;
    if(i<MFB_USERS)return ed_flat_user_record(i,raw,n,dry);
    if(i<MFB_SETTINGS)return ed_flat_project_record(i-MFB_USERS,n,dry);
    if(i==MFB_SETTINGS){
        ed_bk_pos=ed_bk_len=n;ed_bk_crc=st_crc32(raw,n);
        return ed_flat_state_commit(1u,n,dry);
    }
    if(i==MFB_LIVE)return ed_flat_state_commit(0u,n,dry);
    return 1;
}
static int mashina_full_restore(mfb_read_t read,void *source,uint32_t size,
                                mfb_progress_t progress,void *ctx){
    if(!flash_ok||!fps_dir.ready||!clean_layout_normal_writes||mpr_busy||transport_busy())return MFB_LOCKED;
    /* Retire any incomplete browser transactions before taking shared scratch. */
    ed_bk_put=ed_bk_valid=ed_flat_list_valid=ed_flat_state_valid=0;
    proj_wire_gen++;
    int rc=mfb_restore(read,source,size,ED_BK_RAW,sizeof ED_BK_RAW,st_crc32,mfb_apply_record,ctx,progress);
    ed_bk_put=ed_bk_valid=ed_flat_list_valid=ed_flat_state_valid=0;
    proj_wire_gen++;sync_reload=1;ui.force=1;
    return rc;
}

/* Capture the same records as the Web Library. Two passes detect mutation
 * before publication; only the existing wire scratch holds record data. */
static void mfb_put32(uint8_t *p,uint32_t v){
    for(uint32_t j=0;j<4;j++)p[j]=(uint8_t)(v>>(8*j));
}
static int mfb_capture(uint32_t i,uint32_t *n){
    *n=0;fm1_wdt_feed();
    if(i<MFB_USERS){
        if(!up_used(i))return 0;
        const up_rec_t *src=up_rec(i);
        memset(ED_BK_RAW,0,LIB_ENTRY);memcpy(ED_BK_RAW,src,sizeof *src);
        if(src->engine==ENGI_FM6){
            if(!upf_valid(&upf)||!(upf.used&(1u<<i))||upf.e[i].tag!=upf_tag(src))return -1;
            memcpy(ED_BK_RAW+sizeof *src,upf.e[i].pk,UPF_PK);
        }
        *n=LIB_ENTRY;
    }else if(i<MFB_SETTINGS){
        int rc=fpt_read(i-MFB_USERS,ED_BK_RAW,sizeof ED_BK_RAW,n);
        if(rc!=FPT_OK&&rc!=FPT_EMPTY)return -1;
    }else if(i==MFB_SETTINGS){
        ed_bk_settings=persist_saved;settings_export(&ed_bk_settings);
        *n=sizeof ed_bk_settings;memcpy(ED_BK_RAW,&ed_bk_settings,*n);
    }else *n=flat_live_capture_unsaved();
    return mfb_apply_record(0,i,ED_BK_RAW,*n,1)?-1:0;
}
static int mfb_prepare(uint8_t *h){
    memcpy(h,"MFB1",4);mfb_put32(h+4,1);mfb_put32(h+12,MFB_RECORDS);
    uint32_t size=MFB_HEADER;
    for(uint32_t i=0;i<MFB_RECORDS;i++){
        uint32_t n;if(mfb_capture(i,&n))return -1;
        mfb_put32(h+16+8*i,n);mfb_put32(h+20+8*i,st_crc32(ED_BK_RAW,n));size+=n;
    }
    mfb_put32(h+8,size);mfb_put32(h+MFB_HEADER-4,st_crc32(h,MFB_HEADER-4));
    return mfb_header_valid(h,size,st_crc32)?0:-1;
}
typedef int (*mfb_sink_t)(void *,const uint8_t *,uint32_t);
static int mfb_emit(const uint8_t *h,mfb_sink_t sink,void *ctx){
    if(sink(ctx,h,MFB_HEADER))return -1;
    for(uint32_t i=0;i<MFB_RECORDS;i++){
        uint32_t n;if(mfb_capture(i,&n)||n!=mfb_u32(h+16+8*i)||
           st_crc32(ED_BK_RAW,n)!=mfb_u32(h+20+8*i)||(n&&sink(ctx,ED_BK_RAW,n)))return -1;
    }return 0;
}
static int mfb_verify(const uint8_t *h,mfb_read_t read,void *ctx){
    if(read(ctx,0,ED_BK_RAW,MFB_HEADER)||memcmp(h,ED_BK_RAW,MFB_HEADER))return -1;
    uint32_t pos=MFB_HEADER;
    for(uint32_t i=0;i<MFB_RECORDS;i++){
        uint32_t n=mfb_u32(h+16+8*i);fm1_wdt_feed();
        if((n&&read(ctx,pos,ED_BK_RAW,n))||st_crc32(ED_BK_RAW,n)!=mfb_u32(h+20+8*i))return -1;
        pos+=n;
    }return 0;
}
