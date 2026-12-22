/* SPDX-License-Identifier: GPL-3.0-only
 * Experimental MPR1 clean-break project SAVE/RECALL integration.
 * Included after project_capture/random_saved_live in project.c, only when
 * FELUCCA_PROJECT_REFS=1. Device flash writes remain separately locked.
 * Snapshot sound engines / FM6 voices / drum kit patches are NEVER written
 * into project records. The six byte identities are the sound authority.
 */
/* A project stores a PRESET REFERENCE, not uncommitted edits to the
 * currently loaded sound. Remember the exact live sound at preset load/save
 * and refuse PROJECT SAVE if it was edited without first saving the preset.
 * Project-only mix, zones, pad mappings etc are not part of this fingerprint.
 */
static uint32_t mpr_origin_hash[NTRK];
static uint8_t mpr_origin_valid[NTRK];
static uint32_t mpr_hash_bytes(uint32_t h,const void *src,uint32_t n)
{
    const uint8_t *b=src;
    while(n--){h^=*b++;h*=16777619u;}
    return h;
}
static uint32_t mpr_current_sound_hash(const track_t *t)
{
    uint32_t k=(uint32_t)(t-trk),h=2166136261u;
    if(k>=NTRK)return 0;
    h=mpr_hash_bytes(h,&t->eng_req,sizeof t->eng_req);
    for(uint32_t i=0;i<P_COUNT;i++)
        if(!mpr_is_project_param(i)) {
            int16_t v=motion_base_value(t,i);
            h=mpr_hash_bytes(h,&v,sizeof v);
        }
    if(t->eng_req==ENGI_FM6)
        h=mpr_hash_bytes(h,fm6_patch[k],sizeof fm6_patch[k]);
    if(t->eng_req==ENGI_DRUM){
        h=mpr_hash_bytes(h,dx_kit,sizeof dx_kit);
        h=mpr_hash_bytes(h,dx_kit12,sizeof dx_kit12);
    }
    if(t->eng_req==ENGI_DRUMLAB) {
        drumlab_kit_ensure((track_t *)t);
        h=mpr_hash_bytes(h,drumlab_kit[k],sizeof drumlab_kit[k]);
        h=mpr_hash_bytes(h,&drumlab_kit_dirty[k],sizeof drumlab_kit_dirty[k]);
    }
    if(t->eng_req==ENGI_DRUMAC) {
        ac_patch_ensure((track_t *)t);
        h=mpr_hash_bytes(h,ac_patch[k],sizeof ac_patch[k]);
        h=mpr_hash_bytes(h,ac_override[k],sizeof ac_override[k]);
        h=mpr_hash_bytes(h,&ac_dirty[k],sizeof ac_dirty[k]);
    }
    if(t->eng_req==ENGI_DRUMIND) {
        ind_patch_ensure((track_t *)t);
        h=mpr_hash_bytes(h,ind_patch[k],sizeof ind_patch[k]);
        h=mpr_hash_bytes(h,ind_override[k],sizeof ind_override[k]);
        h=mpr_hash_bytes(h,&ind_dirty[k],sizeof ind_dirty[k]);
    }
    return h;
}
#if MASHINA_SYNTH_ONLY && MASHINA_RENDER_EXPERIMENT
static void fpl_invalidate_name(uint32_t track);
#endif
static void mpr_capture_source(const track_t *t)
{
    uint32_t k=(uint32_t)(t-trk);
    if(k>=NTRK)return;
#if MASHINA_SYNTH_ONLY && MASHINA_RENDER_EXPERIMENT
    fpl_invalidate_name(k);
#endif
    mpr_origin_valid[k]=t->user>=1u && t->user<=MPR_PRESETS;
    mpr_origin_hash[k]=mpr_origin_valid[k]?mpr_current_sound_hash(t):0u;
}
static int mpr_source_modified(const track_t *t)
{
    uint32_t k=(uint32_t)(t-trk);
    return k>=NTRK || !mpr_origin_valid[k] ||
           mpr_current_sound_hash(t)!=mpr_origin_hash[k];
}
static uint32_t mpr_global_section(uint32_t section)
{
    return (uint32_t)song_cur*4u+(section&3u);
}
/* Project operations are main-loop owned. A busy flag prevents accidental
 * re-entry through UI/editor helpers; it is not an ISR or cross-core mutex.
 * Stage breadcrumbs survive in ABOUT after a reset. */
enum {
    DBG_MPR_SAVE=0x40, DBG_MPR_LOAD=0x41, DBG_MPR_VALIDATE=0x42,
    DBG_MPR_ZERO=0x43, DBG_MPR_DECODE=0x44, DBG_MPR_CAPTURE=0x45,
    DBG_MPR_APPLY=0x46, DBG_MPR_COMMIT=0x47, DBG_MPR_META=0x48,
    DBG_MPR_OTHER=0x49, DBG_MPR_PRESETS=0x4A,
    DBG_MPR_GUARD=0x4B, DBG_MPR_CHECK=0x4C
};
static uint8_t mpr_busy;
static uint32_t mpr_stage(uint32_t stage)
{
#if defined(FM1_IRQ_TARGET)
    uint32_t old=felucca_dbg.stage;
    felucca_dbg.stage=stage;
    return old;
#else
    (void)stage;return 0;
#endif
}
static int mpr_enter(uint32_t stage,uint32_t *old)
{
    if(mpr_busy)return 0;
    mpr_busy=1;
    *old=mpr_stage(stage);
    return 1;
}
static void mpr_leave(uint32_t old)
{
    mpr_stage(old);
    mpr_busy=0;
}
/* Stop new audio ISR dispatch, then drain an already outstanding worker job.
 * Never hold this guard over flash I/O, preset loading or LCD transfers:
 * those paths own their own IRQ and flash parking windows. */
static uint32_t mpr_audio_guard(void)
{
    uint32_t f=motion_guard();
#ifdef FL_PARK
    FL_PARK();
#endif
#ifdef FL_LED_QUIET
    FL_LED_QUIET();
#endif
    return f;
}
static int mpr_open_blob(const uint8_t *r,uint32_t section,
                         uint8_t refs[NTRK],uint8_t name[PROJ_NAME_LEN],
                         project_t *p)
{
    uint32_t n=0,len;
    if(!r || section>=4u ||
       mpr_get32(r)!=MPR_MAGIC || r[4]!=MPR_VERSION || r[5]!=section)return 0;
    len=MPR_HEADER+((uint32_t)r[6]|((uint32_t)r[7]<<8));
    if(len>MPR_MAX_RECORD)return 0;
    /* The fixed-size record must be zero-padded after its payload. */
    for(uint32_t i=len;i<MPR_MAX_RECORD;i++)
        if(r[i])return 0;
    uint32_t old=mpr_stage(DBG_MPR_VALIDATE),f=mpr_audio_guard();
    int ok=0;
    if(mpr_validate(r,len,&n)){
        project_t *q=p?p:&proj_scratch;
        mpr_stage(DBG_MPR_ZERO);
        memset(q,0,sizeof *q);
        mpr_stage(DBG_MPR_DECODE);
        if(mpr_project_settings_decode(q,r+MPR_HEADER,n)){
            memcpy(refs,r+8,NTRK);
            memcpy(name,r+14,PROJ_NAME_LEN);
            q->magic=PROJ_MAGIC;q->size=sizeof *q;
            memcpy(q->name,name,PROJ_NAME_LEN);
            q->sum=proj_sum(q);
            ok=1;
        }
    }
    motion_unguard(f);
    mpr_stage(old);
    return ok;
}
/* Keep only metadata, never a second full project_t. Compare the complete
 * header (including CRC) to catch retained-slot resets and song switches;
 * explicit invalidation covers known writes even if the header is identical.
 * Actual LOAD and import always validate the full record again. */
static struct {
    uint8_t header[MPR_HEADER],known,valid,owner;
} mpr_meta[4];
static void mpr_meta_invalidate(uint32_t section)
{
    if(section<4u)mpr_meta[section].known=0;
}
static void mpr_meta_set(uint32_t section,int valid)
{
    memcpy(mpr_meta[section].header,proj_slot[section].raw,MPR_HEADER);
    mpr_meta[section].owner=song_cur;
    mpr_meta[section].valid=(uint8_t)!!valid;
    mpr_meta[section].known=1;
}
static int mpr_cached(uint32_t section,uint8_t refs[NTRK],
                      uint8_t name[PROJ_NAME_LEN],project_t *p)
{
    if(section>=4u)return 0;
    int ok=mpr_open_blob(proj_slot[section].raw,section,refs,name,p);
    mpr_meta_set(section,ok);
    return ok;
}
static int mpr_slot_used(uint32_t section)
{
    if(section>=4u)return 0;
    if(mpr_meta[section].known && mpr_meta[section].owner==song_cur &&
       !memcmp(mpr_meta[section].header,proj_slot[section].raw,MPR_HEADER))
        return mpr_meta[section].valid;
    /* A metadata miss must not replace a live transaction's scratch. */
    if(mpr_busy)return 0;
    uint8_t refs[NTRK],name[PROJ_NAME_LEN];
    uint32_t old;
    if(!mpr_enter(DBG_MPR_META,&old))return 0;
    int ok=mpr_cached(section,refs,name,0);
    mpr_leave(old);
    return ok;
}
static int mpr_pack_live(const project_t *p,uint32_t section,
                         const uint8_t refs[NTRK],const uint8_t name[PROJ_NAME_LEN])
{
    uint8_t *r=proj_wire_u.raw;
    /* Invalidate any chunked editor transfer BEFORE reusing its wire buffer,
     * including when encoding or flash commit subsequently fails. */
    proj_wire_gen++;
    uint32_t n=mpr_project_settings_encode(p,r+MPR_HEADER,MPR_MAX_SETTINGS);
    int len;
    if(!n)return 0;
    /* Settings are already at their destination: mpr_encode is in-place. */
    len=mpr_encode(r,section,refs,name,r+MPR_HEADER,n);
    if(len<=0 || (uint32_t)len>MPR_MAX_RECORD)return 0;
    memset(r+len,0,MPR_MAX_RECORD-(uint32_t)len);
    return 1;
}
static int mpr_commit(uint32_t section)
{
    if(section>=4u)return 2;
    uint32_t old=mpr_stage(DBG_MPR_COMMIT);
#if FELUCCA_FLASH && FELUCCA_PROJECT_REFS_WRITE
    if(flash_ok && mprs_save(mpr_global_section(section),proj_wire_u.raw)){
        mpr_stage(old);return 2;
    }
#endif
    /* On write-locked builds this is intentionally RAM-only (no persistence). */
    mpr_meta_invalidate(section);
    memcpy(proj_slot[section].raw,proj_wire_u.raw,MPR_MAX_RECORD);
    proj_wire_gen++;
    /* Packed settings were already validated by the encoder; the next
     * metadata miss performs a full semantic validation before caching. */
    mpr_stage(old);
    return 0;
}
/* Capture just the MPR1 fields, not the legacy full sound/step snapshot.
 * Clear the scratch before the guard. No patch packing, engine initialization,
 * settings encoding or CRC is needed while the timer/LED scan is stopped. */
static void mpr_capture_settings_mode(project_t *p,int full_sound)
{
    uint32_t i,k;
    uint32_t old=mpr_stage(DBG_MPR_CAPTURE),f=mpr_audio_guard();
    memset(p,0,sizeof *p);
    for(i=0;i<G_COUNT;i++)p->g[i]=song.g[i];
    p->g[G_DJF]=motion_djf_value();
    p->sel=song.sel;
    for(i=0;i<3u;i++)p->eq_gain[i]=(int8_t)clamp(global_eq_gain[i],-15,15);
    p->eq_on=(uint8_t)!!global_eq_on;
    p->eq_present=1u;
#if MASHINA_RENDER_EXPERIMENT
    p->rsv=fx_quality_pack();
    p->performance=mpr_performance_capture();
#endif
    p->rx_on=p->zone_on=1u;
    for(k=0;k<NTRK;k++){
        const track_t *t=&trk[k];
        for(i=0;i<P_COUNT;i++)
            if(full_sound || mpr_is_project_param(i))p->t[k].p[i]=motion_base_value(t,i);
        if(full_sound){
            p->t[k].engine=t->eng_req;
            p->t[k].preset=t->preset;
            if(t->eng_req==ENGI_FM6)fm6_pack(fm6_patch[k],p->fm6[k]);
        }
        p->rx[k]=(uint8_t)midi_rx_channel(k);
    }
    memcpy(p->transpose,midi_transpose,sizeof p->transpose);
    memcpy(p->fine,midi_fine,sizeof p->fine);
    memcpy(p->drum_timing,drum_track_delay,sizeof p->drum_timing);
    memcpy(p->zone,midi_zone,sizeof p->zone);
    memcpy(p->fixed_vel,midi_fixed_vel,sizeof p->fixed_vel);
    p->cm_count=cm_count;
    memcpy(p->cm_rows,cm_rows,sizeof p->cm_rows);
#if !MASHINA_SYNTH_ONLY
    for(k=0;k<NPART;k++){
        uint32_t e=trk[k].eng_req;
        p->lab_note_on[k]=(e==ENGI_DRUMLAB || e==ENGI_DRUMAC || e==ENGI_DRUMIND)?drumlab_midi_custom[k]:0u;
        if(p->lab_note_on[k])memcpy(p->lab_note[k],drumlab_midi_note[k],12u);
        p->dx_note_on[k]=e==ENGI_DRUM?drum_midi_custom[k]:0u;
        if(p->dx_note_on[k])memcpy(p->dx_note[k],drum_midi_note[k],12u);
        if(e==ENGI_DRUM || e==ENGI_DRUMLAB || e==ENGI_DRUMAC || e==ENGI_DRUMIND){
            memcpy(p->pad_pan[k],drum_pad_pan[k],12u);
            memcpy(p->pad_pitch[k],drum_pad_pitch[k],12u);
            memcpy(p->pad_timing[k],drum_pad_delay[k],12u);
        }
        memcpy(p->perf_curve[k],drum_perf_curve[k],12u);
        memcpy(p->perf_sound[k],drum_perf_sound[k],12u);
        memcpy(p->perf_choke[k],drum_perf_choke[k],12u);
        memcpy(p->perf_retrigger[k],drum_retrigger[k],12u);
    }
    p->dx_mute=dx_mute;
#endif
    memcpy(p->pfx_lane,pfx_lane,sizeof p->pfx_lane);
    p->pfx_ltgt=pfx_ltgt;
    memcpy(p->macro,macro_v,sizeof p->macro);
    for(k=0;k<NTRK;k++)memcpy(p->lyr[k],lyr_get(k),LYR_LEN);
    motion_unguard(f);
    mpr_stage(old);
}
static void mpr_capture_settings(project_t *p)
{
    mpr_capture_settings_mode(p,0);
}
/* A non-destructive, byte-exact view of the current *unsaved* performance:
 * the existing backup command's ID 0. It never commits to a project slot. */
static int mpr_capture_unsaved_impl(uint32_t section)
{
    uint8_t refs[NTRK],name[PROJ_NAME_LEN]={0};
    if(section>=4u || transport_busy())return 0;
    for(uint32_t k=0;k<NTRK;k++){
        uint32_t u=trk[k].user;
        refs[k]=(uint8_t)(u>=1u && u<=MPR_PRESETS?u-1u:MPR_EMPTY);
        /* Only muted/inactive tracks may be unassigned. An audible track
         * without a preset reference has a live sound that MPR1 cannot
         * represent; refuse a misleading backup instead of losing it. */
        if(refs[k]==MPR_EMPTY && k<trk_live && !trk[k].p[P_MUTE])return 0;
        if(refs[k]!=MPR_EMPTY && mpr_source_modified(&trk[k]))return 0;
        if(refs[k]<UP_SLOTS && !up_used(refs[k]))return 0;
        if(refs[k]>=UP_SLOTS && refs[k]!=MPR_EMPTY &&
           library_slot_ready(refs[k]-UP_SLOTS))return 0;
    }
    for(uint32_t k=0;k<PROJ_NAME_LEN && proj_name[k];k++)
        name[k]=(uint8_t)proj_name[k];
    mpr_capture_settings(&proj_scratch);
    return mpr_pack_live(&proj_scratch,section,refs,name);
}
static int mpr_live_save_impl(uint32_t section,const char *rename)
{
    uint8_t refs[NTRK],name[PROJ_NAME_LEN]={0};
    project_t *p=&proj_scratch;
    const char *name_source=rename?rename:proj_name;
    if(section>=4u || transport_busy())return 2;
    for(uint32_t k=0;k<NTRK;k++){
        uint32_t u=trk[k].user;
        refs[k]=(uint8_t)(u>=1u && u<=MPR_PRESETS?u-1u:MPR_EMPTY);
        if(refs[k]==MPR_EMPTY && k<trk_live && !trk[k].p[P_MUTE]){
            char msg[] = "T1: ASSIGN PRESET";
            msg[1] = (char)('1' + k);
            ui_message(msg);return 2;
        }
        if(refs[k]!=MPR_EMPTY && mpr_source_modified(&trk[k])){
            char msg[] = "T1: SAVE SOUND!";
            msg[1] = (char)('1' + k);
            ui_message(msg);
            if(refs[k]>=UP_SLOTS)
                str_cpy(ui.msg2,"SAVE TO USER SLOT",sizeof ui.msg2);
            return 2;
        }
        if(refs[k]<UP_SLOTS && !up_used(refs[k])){
            ui_message("MISSING USER PRESET");return 2;
        }
        if(refs[k]>=UP_SLOTS && refs[k]!=MPR_EMPTY &&
           library_slot_ready(refs[k]-UP_SLOTS)){
            ui_message("LIBRARY PRESET ERROR");return 2;
        }
    }
    for(uint32_t k=0;k<PROJ_NAME_LEN && name_source[k];k++)
        name[k]=(uint8_t)name_source[k];
    mpr_capture_settings(p);
    if(!mpr_pack_live(p,section,refs,name)){
        ui_message("SECTION FULL");return 2;
    }
    if(mpr_commit(section)){
        ui_message("SAVE ERROR");return 2;
    }
    memcpy(proj_name,name,PROJ_NAME_LEN);
    proj_name[PROJ_NAME_LEN]=0;
    proj_cur=(uint8_t)section;
    live.cur=(int8_t)section;
    live.dirty&=(uint8_t)~(1u<<section);
    random_saved_live(section);
#if FELUCCA_FLASH && FELUCCA_PROJECT_REFS_WRITE
    ui_message(flash_ok?"SAVED":"SAVED (RAM ONLY)");
#else
    ui_message("SAVED (RAM ONLY)");
#endif
    return 0;
}
static int mpr_live_clear_impl(uint32_t section)
{
    if(section>=4u || transport_busy())return 1;
    proj_wire_gen++;
    memset(proj_wire_u.raw,0,MPR_MAX_RECORD);
    if(mpr_commit(section)){ui_message("CLEAR ERROR");return 1;}
    live.dirty&=(uint8_t)~(1u<<section);
    if(proj_cur==section)proj_cur=PROJ_NO_SLOT;
    ui_message("PROJECT SLOT CLEARED");
    ui.force=1;
    return 0;
}
static int mpr_live_name(uint32_t section,char *out)
{
    out[0]=0;
    if(!mpr_slot_used(section))return 0;
    memcpy(out,mpr_meta[section].header+14,PROJ_NAME_LEN);
    out[PROJ_NAME_LEN]=0;
    return 1;
}
static int mpr_live_rename_impl(uint32_t section,const char *new_name)
{
    project_t *p=&proj_scratch;
    uint8_t refs[NTRK],name[PROJ_NAME_LEN]={0};
    if(transport_busy()){ui_message("STOP TO RENAME");return 1;}
    if(!mpr_cached(section,refs,name,p)){ui_message("EMPTY SLOT");return 1;}
    memset(name,0,sizeof name);
    for(uint32_t k=0;k<PROJ_NAME_LEN && new_name[k];k++)name[k]=(uint8_t)new_name[k];
    if(!mpr_pack_live(p,section,refs,name)){ui_message("SECTION FULL");return 2;}
    if(mpr_commit(section)){ui_message("SAVE ERROR");return 2;}
    if(proj_cur==section){
        memcpy(proj_name,name,PROJ_NAME_LEN);
        proj_name[PROJ_NAME_LEN]=0;
    }
    ui_message("RENAMED");
    return 0;
}
/* Apply only project-level settings AFTER the shared preset sounds load.
 * No sound engine selection, tone parameters, FM6 or full drum-kit patches
 * are overwritten by this function. */
static void mpr_apply_project_settings_mode(const project_t *p,const uint8_t refs[NTRK],
                                            const fpc_meta_t *flat)
{
    uint32_t k,i;
    transport_req=2;
    panic_req=(1u<<NTRK)-1u;
    seq_stop();
    transport_req=0;
    for(k=0;k<NTRK;k++)
        lyr_set(k,p->lyr[k]);
    uint32_t old=mpr_stage(DBG_MPR_APPLY),f=mpr_audio_guard();
    for(i=0;i<3u;i++)global_eq_gain[i]=p->eq_gain[i];
    global_eq_on=p->eq_on;
#if MASHINA_RENDER_EXPERIMENT
    fx_quality_unpack(p->rsv);
    /* Section recall is a hard note boundary. No old voice may render with
     * the newly loaded rate, even when its engine remains the same. */
    mo_flush_of((1u<<NTRK)-1u);
    for(k=0;k<NTRK;k++){
        track_t *t=&trk[k];
        midi_silence_track(k);
        for(i=0;i<NVOICE;i++){
            t->v[i].active=t->v[i].gate=t->v[i].stage=0;
            t->v[i].env=t->v[i].env_out=0;
            t->v[i].vjit=0;
        }
        t->xf_on=t->xf=t->xf_len=t->xf_dip=0;
        t->xin=t->xin_len=t->xp_n=0;
    }
    memset(fmt_half_flags,0,sizeof fmt_half_flags);
    memset(fmt_half_last,0,sizeof fmt_half_last);
    memset(kb_note,KB_SILENT,sizeof kb_note);
    perf_solo=0;
    /* Flat recall owns its sounds. Publish all six engines, parameters and
     * FM6 patches only AFTER the old voices have been hard-stopped, under
     * the same parked-worker/IRQ guard as routing and render settings. */
    if(flat)for(k=0;k<NTRK;k++){
        track_t *t=&trk[k];
        uint32_t e=p->t[k].engine;
        t->eng_req=(uint8_t)e;
        t->preset=p->t[k].preset;
        t->user=flat->source[k]==MPR_EMPTY?0u:(uint8_t)(flat->source[k]+1u);
        for(i=0;i<P_COUNT;i++)
            t->p[i]=(int16_t)param_fit(param_desc_of(e,i),p->t[k].p[i]);
        if(e==ENGI_FM6){
            uint8_t v[FP_SIZE+1u];
            fm6_unpack(p->fm6[k],v);
            fm6_set_patch(k,v);
            fm6_adopt(k);
        }
        /* A project snapshot is NOT a new preset baseline. The flat
         * UI will compare against the actual stored preset separately. */
        mpr_origin_valid[k]=0u;
        motion_rebase(t);
    }
    for(k=0;k<NPART;k++)
        render_half_request[k]=render_half_supported(trk[k].eng_req)?
            (uint8_t)((p->performance>>(16u+k))&1u?RATE_11K:(p->performance>>k)&1u):RATE_FULL;
    render_rate_fallback=MASHINA_FLAT_PROJECTS?(uint8_t)((p->performance>>22)&3u):RATE_FB_FULL;
    if(p->performance&0x8000u)trks_put(!!(p->performance&0x4000u));
    for(k=0;k<NTRK;k++)
        midi_live_rx[k]=(uint8_t)(k<3u?((p->performance>>(6u+2u*k))&3u):0u);
#else
    memset((void *)midi_live_rx,0,sizeof midi_live_rx);
#endif
    memcpy(midi_rx,p->rx,sizeof p->rx);
    memcpy(midi_transpose,p->transpose,sizeof midi_transpose);
    memcpy(midi_fine,p->fine,sizeof midi_fine);
    memcpy(drum_track_delay,p->drum_timing,sizeof drum_track_delay);
    memcpy(midi_zone,p->zone,sizeof midi_zone);
    memcpy(midi_fixed_vel,p->fixed_vel,sizeof midi_fixed_vel);
    cm_count=p->cm_count;
    memcpy(cm_rows,p->cm_rows,sizeof cm_rows);
    memcpy(macro_v,p->macro,sizeof macro_v);
    memcpy(pfx_lane,p->pfx_lane,sizeof pfx_lane);
    pfx_ltgt=p->pfx_ltgt;
#if !MASHINA_SYNTH_ONLY
    dx_mute_set(p->dx_mute);
#endif
    for(i=0;i<G_COUNT;i++)
        if(i!=G_SLOT && i!=G_LOAD && i!=G_SAVE)
            song.g[i]=(int16_t)clamp(p->g[i],GP[i].min,GP[i].max);
    for(k=0;k<NTRK;k++){
        track_t *t=&trk[k];
        uint32_t e=t->eng_req;
        for(i=0;i<P_COUNT;i++)
            if(mpr_is_project_param(i))
                t->p[i]=(int16_t)param_fit(param_desc_of(e,i),p->t[k].p[i]);
#if !MASHINA_SYNTH_ONLY
        memcpy(drum_pad_pan[k],p->pad_pan[k],12u);
        memcpy(drum_pad_pitch[k],p->pad_pitch[k],12u);
        memcpy(drum_pad_delay[k],p->pad_timing[k],12u);
        memcpy(drum_perf_curve[k],p->perf_curve[k],12u);
        memcpy(drum_perf_sound[k],p->perf_sound[k],12u);
        memcpy(drum_perf_choke[k],p->perf_choke[k],12u);
        memcpy(drum_retrigger[k],p->perf_retrigger[k],12u);
        drum_midi_custom[k]=(uint8_t)(e==ENGI_DRUM && p->dx_note_on[k]);
        if(drum_midi_custom[k])memcpy(drum_midi_note[k],p->dx_note[k],12u);
        drumlab_midi_custom[k]=(uint8_t)((e==ENGI_DRUMLAB || e==ENGI_DRUMAC ||
                                          e==ENGI_DRUMIND) && p->lab_note_on[k]);
        if(drumlab_midi_custom[k])memcpy(drumlab_midi_note[k],p->lab_note[k],12u);
#endif
        if(!flat && refs[k]==MPR_EMPTY)t->p[P_MUTE]=1; /* reference-only section */
    }
    song.sel=p->sel;
    motion_unguard(f);
    mpr_stage(old);
    lfo_fade_restart((1u<<NTRK)-1u);
    sync_reload=1;
    ui.force=1;
}
static void mpr_apply_project_settings(const project_t *p,const uint8_t refs[NTRK])
{
    mpr_apply_project_settings_mode(p,refs,0);
}
static int mpr_live_load_impl(uint32_t section)
{
    project_t *p=&proj_scratch;
    uint8_t refs[NTRK],name[PROJ_NAME_LEN];
    if(!mpr_cached(section,refs,name,p)){
        ui_message("EMPTY OR BAD SECTION");return 1;
    }
    uint32_t old=mpr_stage(DBG_MPR_PRESETS);
    int rc=project_references_load_all(refs);
    mpr_stage(old);
    if(rc){
        ui_message("MISSING OR BAD PRESET");return 1;
    }
    mpr_apply_project_settings(p,refs);
    memcpy(proj_name,name,PROJ_NAME_LEN);
    proj_name[PROJ_NAME_LEN]=0;
    proj_cur=(uint8_t)section;
    live.cur=(int8_t)section;
    ui_message("LOADED");
    return 0;
}
/* Restore backup ID 0 into the current live performance, without changing
 * any of the eight projects' 32 stored sections. Must be done AFTER presets. */
static int mpr_restore_unsaved_impl(const uint8_t raw[MPR_MAX_RECORD])
{
    uint8_t refs[NTRK],name[PROJ_NAME_LEN];
    uint32_t section=raw?raw[5]:4u;
    if(section>=4u || !mpr_open_blob(raw,section,refs,name,&proj_scratch))
        return 1;
    uint32_t old=mpr_stage(DBG_MPR_PRESETS);
    int rc=project_references_load_all(refs);
    mpr_stage(old);
    if(rc)return 1;
    mpr_apply_project_settings(&proj_scratch,refs);
    memcpy(proj_name,name,PROJ_NAME_LEN);
    proj_name[PROJ_NAME_LEN]=0;
    proj_cur=PROJ_NO_SLOT; /* restored live sound, not a stored section */
    ui.force=1;
    return 0;
}
static int mpr_live_recall_sound_impl(uint32_t section,uint32_t track)
{
    uint8_t refs[NTRK],name[PROJ_NAME_LEN];
    if(track>=NTRK || !mpr_cached(section,refs,name,0) ||
       refs[track]==MPR_EMPTY)return 1;
    return project_reference_load(track,refs[track]);
}

static int mpr_capture_unsaved(uint32_t section)
{
    uint32_t old;
    if(!mpr_enter(DBG_MPR_CAPTURE,&old))return 0;
    int rc=mpr_capture_unsaved_impl(section);
    mpr_leave(old);
    return rc;
}

static int mpr_live_save(uint32_t section,const char *rename)
{
    uint32_t old;
    if(!mpr_enter(DBG_MPR_SAVE,&old))return 2;
    int rc=mpr_live_save_impl(section,rename);
    mpr_leave(old);
    return rc;
}

static int mpr_live_clear(uint32_t section)
{
    uint32_t old;
    if(!mpr_enter(DBG_MPR_OTHER,&old))return 1;
    int rc=mpr_live_clear_impl(section);
    mpr_leave(old);
    return rc;
}

static int mpr_live_rename(uint32_t section,const char *new_name)
{
    uint32_t old;
    if(!mpr_enter(DBG_MPR_OTHER,&old))return 1;
    int rc=mpr_live_rename_impl(section,new_name);
    mpr_leave(old);
    return rc;
}

static int mpr_live_load(uint32_t section)
{
    uint32_t old;
    if(!mpr_enter(DBG_MPR_LOAD,&old))return 1;
    int rc=mpr_live_load_impl(section);
    mpr_leave(old);
    return rc;
}

static int mpr_restore_unsaved(const uint8_t raw[MPR_MAX_RECORD])
{
    uint32_t old;
    if(!mpr_enter(DBG_MPR_LOAD,&old))return 1;
    int rc=mpr_restore_unsaved_impl(raw);
    mpr_leave(old);
    return rc;
}

static int mpr_live_recall_sound(uint32_t section,uint32_t track)
{
    uint32_t old;
    if(!mpr_enter(DBG_MPR_LOAD,&old))return 1;
    int rc=mpr_live_recall_sound_impl(section,track);
    mpr_leave(old);
    return rc;
}
