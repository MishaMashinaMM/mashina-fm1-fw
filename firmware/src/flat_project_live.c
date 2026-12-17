/* SPDX-License-Identifier: GPL-3.0-only
 * Actual live SAVE/LOAD bridge for the flat project namespace (0..26).
 * Main-loop only. Included after project_refs_live.c to reuse its
 * serialization and audio-worker guard. The old UI/boot/backup callers
 * are deliberately not switched until the layout cutover is coordinated.
 */
static uint8_t fpl_name_source[NTRK];
static char fpl_track_name[NTRK][MPR_NAME+1u];
static void fpl_name_copy(uint8_t dst[MPR_NAME],const char *src)
{
    memset(dst,0,MPR_NAME);
    for(uint32_t i=0;i<MPR_NAME && src[i];i++)
        dst[i]=(uint8_t)src[i];
}
/* The cached project name is provenance too. A preset overwrite must
 * not silently replace the track name belonging to a loaded snapshot.
 * Preset load/save paths will invalidate this cache at the source hook. */
static void fpl_capture_meta(fpc_meta_t *m,uint32_t slot,const char *name)
{
    memset(m,0,sizeof *m);
    m->slot=(uint8_t)slot;
    fpl_name_copy(m->name,name?name:proj_name);
    for(uint32_t k=0;k<NTRK;k++){
        const track_t *t=&trk[k];
        uint32_t u=t->user,e=t->eng_req;
        char b[MPR_NAME+1u]={0};
        m->source[k]=(uint8_t)(u>=1u && u<=MPR_PRESETS?u-1u:MPR_EMPTY);
        if(fpl_name_source[k]==u && fpl_track_name[k][0])
            str_cpy(b,fpl_track_name[k],sizeof b);
        else if(u && u<=UP_SLOTS && up_used(u-1u))up_name(u-1u,b);
#if FELUCCA_LIB32
        else if(u>UP_SLOTS && u<=MPR_PRESETS)library_track_name(t,b);
#endif
        if(!b[0] && fpc_engine_ok(e)){
            const engine_t *en=ENGINES[e];
            str_cpy(b,en->npresets?en->presets[t->preset%en->npresets].name:en->name,sizeof b);
        }
        fpl_name_copy(m->track_name[k],b);
    }
}
static void fpl_invalidate_name(uint32_t track)
{
    if(track<NTRK)fpl_track_name[track][0]=0;
}
static void fpl_publish(const project_t *p,const fpc_meta_t *m)
{
    mpr_apply_project_settings_mode(p,m->source,m);
    for(uint32_t k=0;k<NTRK;k++){
        fpl_name_source[k]=trk[k].user;
        memcpy(fpl_track_name[k],m->track_name[k],MPR_NAME);
        fpl_track_name[k][MPR_NAME]=0;
#if FELUCCA_LIB32
        library_track_name_set(&trk[k],fpl_track_name[k]);
#endif
    }
    memcpy(proj_name,m->name,MPR_NAME);proj_name[MPR_NAME]=0;
    proj_cur=m->slot;
    live.cur=(int8_t)m->slot;
    random_saved_live(m->slot);
    ui.force=1;
}
static int flat_live_save(uint32_t slot,const char *name)
{
    uint32_t old;
    if(slot>=FLAT_PROJECT_COUNT || transport_busy())return FPT_INVALID;
    if(!mpr_enter(DBG_MPR_SAVE,&old))return FPT_IO;
    fpc_meta_t m;
    fpl_capture_meta(&m,slot,name);
    mpr_capture_settings_mode(&proj_scratch,1);
    proj_wire_gen++;
    mpr_stage(DBG_MPR_COMMIT);
    int rc=fpt_save(&proj_scratch,&m,proj_wire_u.raw,sizeof proj_wire_u.raw);
    if(!rc){
        memcpy(proj_name,m.name,MPR_NAME);proj_name[MPR_NAME]=0;
        proj_cur=m.slot;live.cur=(int8_t)m.slot;
        random_saved_live(slot);
        ui.force=1;
        ui_message("SAVED");
    }else ui_message("SAVE ERROR");
    mpr_leave(old);
    return rc;
}
static int flat_live_load(uint32_t slot)
{
    uint32_t old,n=0;
    if(slot>=FLAT_PROJECT_COUNT)return FPT_INVALID;
    if(!mpr_enter(DBG_MPR_LOAD,&old))return FPT_IO;
    fpc_meta_t m;
    proj_wire_gen++;
    /* Flash owns its own short IRQ/worker parking windows. Do not hold
     * the snapshot guard across I/O or LCD work. */
    int rc=fpt_read(slot,proj_wire_u.raw,sizeof proj_wire_u.raw,&n);
    if(!rc){
        mpr_stage(DBG_MPR_DECODE);
        uint32_t f=mpr_audio_guard();
        rc=fpt_decode(slot,proj_wire_u.raw,n,&proj_scratch,&m);
        motion_unguard(f);
    }
    if(!rc){
        fpl_publish(&proj_scratch,&m);
        ui_message("LOADED");
    }else ui_message(rc==FPT_EMPTY?"EMPTY PROJECT":"LOAD ERROR");
    mpr_leave(old);
    return rc;
}
