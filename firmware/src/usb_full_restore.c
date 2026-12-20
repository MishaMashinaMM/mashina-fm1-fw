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
