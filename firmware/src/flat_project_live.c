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
#if MASHINA_FLAT_PROJECTS
/* Compare the actual current sound with the currently stored preset.
 * Preset names and routing/mixer/ARP settings are NOT sound parameters.
 * FM6 E7 is a patch selector, not a sound value: compare its actual
 * sanitized operators/common fields instead, ignoring the voice label.
 * Library is immutable in this layout, so cache only its normalized
 * fingerprint (no full per-track copy and no repeated NOR scans).
 * USER records are always read from their current RAM bank, including
 * an overwrite made on another track or an erased source. */
/* Cache the live name BEFORE a shared USER template is replaced/erased.
 * A later explicit sound load/save invalidates this snapshot name. */
static void fpl_preserve_user_names(uint32_t slot)
{
    if(!up_used(slot))return;
    for(uint32_t k=0;k<NTRK;k++)if(trk[k].user==slot+1u &&
       (fpl_name_source[k]!=trk[k].user || !fpl_track_name[k][0])){
        fpl_name_source[k]=trk[k].user;
        up_name(slot,fpl_track_name[k]);
    }
}
static uint32_t fpl_lib_hash[LIB_SLOTS];
static uint8_t fpl_lib_state[LIB_SLOTS]; /* 0 unknown, 1 valid, 2 unreadable */
static void fpl_baseline_reset(void)
{
    memset(fpl_lib_state,0,sizeof fpl_lib_state);
}
static uint32_t fpl_sound_hash(uint32_t engine,const int16_t *values,
                               const track_t *live_track,const uint8_t *fm)
{
    uint8_t e=(uint8_t)engine;
    uint32_t h=mpr_hash_bytes(2166136261u,&e,1);
    for(uint32_t i=0;i<P_COUNT;i++){
        if(param_kept(i) || (engine==ENGI_FM6 && i==P_E7))continue;
        int16_t v=live_track?motion_base_value(live_track,i):values[i];
        h=mpr_hash_bytes(h,&v,sizeof v);
    }
    if(engine==ENGI_FM6)h=mpr_hash_bytes(h,fm,FP_NAME);
    return h;
}
static int fpl_record_hash(const up_rec_t *r,const uint8_t *packed_fm,
                           uint32_t user_slot,uint32_t *hash)
{
    if(!up_valid(r) || !fpc_engine_ok(r->engine))return 0;
    int16_t v[P_COUNT];
    uint8_t fm[FP_SIZE+1u];
    up_values(r,v);
    if(r->engine==ENGI_FM6){
        uint8_t pk[FM6_PACKED];
        if(packed_fm)upf_pk_get(packed_fm,pk);
        else if(upf_get(user_slot,pk)){
            int32_t k=v[P_E7];
            memcpy(pk,k>=0 && k<(int32_t)FM6_NFACTORY?FM6_FACTORY[k]:FM6_INIT,FM6_PACKED);
        }
        fm6_unpack(pk,fm);
    }
    *hash=fpl_sound_hash(r->engine,v,0,fm);
    return 1;
}
static int fpl_preset_modified(const track_t *t)
{
    uint32_t k=(uint32_t)(t-trk),u=t->user,baseline=0;
    if(k>=NTRK || !u || u>MPR_PRESETS)return 0; /* no named source */
    if(u<=UP_SLOTS){
        if(!up_used(u-1u) || !fpl_record_hash(up_rec(u-1u),0,u-1u,&baseline))return 1;
    }else{
        uint32_t slot=u-UP_SLOTS-1u;
        if(slot>=LIB_SLOTS)return 1;
        if(!fpl_lib_state[slot]){
            if(!library_slot_ready(slot) &&
               fpl_record_hash((const up_rec_t *)library_record,
                    library_record+sizeof(up_rec_t),0,&fpl_lib_hash[slot]))
                fpl_lib_state[slot]=1;
            else fpl_lib_state[slot]=2;
        }
        if(fpl_lib_state[slot]!=1)return 1;
        baseline=fpl_lib_hash[slot];
    }
    return fpl_sound_hash(t->eng_req,0,t,fm6_patch[k])!=baseline;
}
static int fpl_snapshot_name(const track_t *t,char *out)
{
    uint32_t k=(uint32_t)(t-trk);
    if(k>=NTRK || fpl_name_source[k]!=t->user || !fpl_track_name[k][0])return 0;
    str_cpy(out,fpl_track_name[k],MPR_NAME+1u);
    return 1;
}
_Static_assert(FLAT_PROJECT_COUNT==MASHINA_PROJECT_COUNT,"UI and storage project counts");
static uint32_t fpl_catalog_known,fpl_catalog_used;
static char fpl_catalog_name[FLAT_PROJECT_COUNT][MPR_NAME+1u];
static void fpl_catalog_invalidate(void)
{
    fpl_catalog_known=fpl_catalog_used=0;
}
static int flat_live_name(uint32_t slot,char *out)
{
    out[0]=0;
    if(slot>=FLAT_PROJECT_COUNT || !fps_dir.ready)return 0;
    uint32_t bit=1u<<slot;
    if(!(fpl_catalog_known&bit)){
        uint8_t sector=fps_dir.sector[slot];
        fpl_catalog_used&=~bit;
        if(sector!=FPS_NONE){
            fps_header_t h;
            uint8_t raw[FPC_HEAD];
            uint32_t off=fps_address(sector);
            if(fps_read(off,&h,sizeof h))return 0;
            if(h.length>=FPC_SETTINGS_OFF+4u && h.length<=FPC_MAX){
                if(fps_read(off+FPS_PAYLOAD_OFF,raw,sizeof raw))return 0;
                if(mpr_get32(raw)==FPC_MAGIC && raw[4]==FPC_VERSION &&
                   raw[5]==slot && mpr_name_valid(raw+14)){
                    memcpy(fpl_catalog_name[slot],raw+14,MPR_NAME);
                    fpl_catalog_name[slot][MPR_NAME]=0;
                    fpl_catalog_used|=bit;
                }
            }
        }
        fpl_catalog_known|=bit;
    }
    if(!(fpl_catalog_used&bit))return 0;
    str_cpy(out,fpl_catalog_name[slot],MPR_NAME+1u);
    return 1;
}
#endif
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
#if MASHINA_FLAT_PROJECTS
    song.g[G_SLOT]=(int16_t)(m->slot+1u);
#endif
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
#if MASHINA_FLAT_PROJECTS
    fpl_catalog_invalidate();
#endif
    if(!rc){
        memcpy(proj_name,m.name,MPR_NAME);proj_name[MPR_NAME]=0;
        proj_cur=m.slot;live.cur=(int8_t)m.slot;
#if MASHINA_FLAT_PROJECTS
        song.g[G_SLOT]=(int16_t)(m.slot+1u);
#endif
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

#if MASHINA_FLAT_PROJECTS
static int flat_live_clear(uint32_t slot)
{
    uint32_t old;
    if(slot>=FLAT_PROJECT_COUNT || transport_busy())return FPT_INVALID;
    if(!mpr_enter(DBG_MPR_OTHER,&old))return FPT_IO;
    int rc=fpt_clear(slot);
    fpl_catalog_invalidate();
    proj_wire_gen++;
    if(!rc){
        /* Deleting a saved slot never changes the sounding performance. */
        if(proj_cur==slot){proj_cur=PROJ_NO_SLOT;live.cur=-1;}
        ui.force=1;
    }
    ui_message(rc?"CLEAR ERROR":"PROJECT CLEARED");
    mpr_leave(old);
    return rc;
}
static int flat_live_rename(uint32_t slot,const char *name)
{
    uint32_t old,n=0;
    if(slot>=FLAT_PROJECT_COUNT || !name || transport_busy())return FPT_INVALID;
    if(!mpr_enter(DBG_MPR_OTHER,&old))return FPT_IO;
    fpc_meta_t m;
    proj_wire_gen++;
    int rc=fpt_read(slot,proj_wire_u.raw,sizeof proj_wire_u.raw,&n);
    if(!rc){
        uint32_t guard=mpr_audio_guard();
        rc=fpt_decode(slot,proj_wire_u.raw,n,&proj_scratch,&m);
        motion_unguard(guard);
    }
    if(!rc){
        fpl_name_copy(m.name,name);
        rc=fpt_save(&proj_scratch,&m,proj_wire_u.raw,sizeof proj_wire_u.raw);
        fpl_catalog_invalidate();
        if(!rc && proj_cur==slot){
            memcpy(proj_name,m.name,MPR_NAME);proj_name[MPR_NAME]=0;
        }
    }
    ui_message(rc?"RENAME ERROR":"RENAMED");ui.force=1;
    mpr_leave(old);
    return rc;
}
/* Autosave is a separate A/B object, not a numbered project. It carries
 * the active project ID and the complete unsaved sound/routing state. */
static uint32_t flat_live_capture_unsaved(void)
{
    uint32_t old,n;
    if(!mpr_enter(DBG_MPR_CAPTURE,&old))return 0;
    fpc_meta_t m;
    fpl_capture_meta(&m,proj_cur<FLAT_PROJECT_COUNT?proj_cur:0u,0);
    mpr_capture_settings_mode(&proj_scratch,1);
    proj_wire_gen++;
    n=fpc_encode(&proj_scratch,&m,proj_wire_u.raw,sizeof proj_wire_u.raw);
    /* A detached performance is not project 01. Only the autosave/backup
     * object may have this one-byte suffix, protected by its outer CRC. */
    if(n && proj_cur==PROJ_NO_SLOT)proj_wire_u.raw[n++]=255u;
    mpr_leave(old);
    return n;
}
static int flat_live_wire_size(const uint8_t *raw,uint32_t n,uint32_t *body)
{
    if(!raw || n<FPC_HEAD || n>FPC_MAX+1u)return 0;
    uint32_t len=FPC_SETTINGS_OFF+(uint32_t)raw[6]+((uint32_t)raw[7]<<8);
    if(len>FPC_MAX || (n!=len && (n!=len+1u || raw[len]!=255u)))return 0;
    *body=len;return 1;
}
static int flat_live_restore_unsaved(const uint8_t *raw,uint32_t n)
{
    uint32_t old;
    uint32_t body;
    if(!flat_live_wire_size(raw,n,&body) || !mpr_enter(DBG_MPR_LOAD,&old))return FPT_INVALID;
    fpc_meta_t m;
    uint32_t guard=mpr_audio_guard();
    int rc=fpt_decode(raw[5],raw,body,&proj_scratch,&m);
    motion_unguard(guard);
    if(!rc){
        fpl_publish(&proj_scratch,&m);
        if(n!=body){proj_cur=PROJ_NO_SLOT;live.cur=-1;}
    }
    mpr_leave(old);
    return rc;
}
/* EDIT-layer sound recall: leave project-level controls and other tracks
 * intact; do not resolve the saved preset identity against today's bank. */
static int flat_live_recall_sound(uint32_t slot,uint32_t k)
{
    uint32_t old,n=0;
    if(k>=NTRK || slot>=FLAT_PROJECT_COUNT || !mpr_enter(DBG_MPR_LOAD,&old))return FPT_INVALID;
    fpc_meta_t m;
    proj_wire_gen++;
    int rc=fpt_read(slot,proj_wire_u.raw,sizeof proj_wire_u.raw,&n);
    if(!rc){
        uint32_t guard=mpr_audio_guard();
        rc=fpt_decode(slot,proj_wire_u.raw,n,&proj_scratch,&m);
        if(!rc){
            track_t *t=&trk[k];
            const proj_trk_t *s=&proj_scratch.t[k];
            motion_restore(t);
            mo_flush_of(1u<<k);midi_silence_track(k);
            for(uint32_t i=0;i<NVOICE;i++){
                t->v[i].active=t->v[i].gate=t->v[i].stage=0;
                t->v[i].env=t->v[i].env_out=0;t->v[i].vjit=0;
            }
            t->xf_on=t->xf=t->xf_len=t->xf_dip=0;
            t->xin=t->xin_len=t->xp_n=0;
            t->eng_req=s->engine;t->preset=s->preset;
            t->user=m.source[k]==MPR_EMPTY?0u:(uint8_t)(m.source[k]+1u);
            for(uint32_t i=0;i<P_COUNT;i++)
                if(!param_kept(i))t->p[i]=(int16_t)param_fit(param_desc_of(s->engine,i),s->p[i]);
            if(s->engine==ENGI_FM6){
                uint8_t v[FP_SIZE+1u];
                fm6_unpack(proj_scratch.fm6[k],v);fm6_set_patch(k,v);fm6_adopt(k);
            }
            mpr_origin_valid[k]=0;motion_rebase(t);
            fpl_name_source[k]=t->user;
            memcpy(fpl_track_name[k],m.track_name[k],MPR_NAME);fpl_track_name[k][MPR_NAME]=0;
        }
        motion_unguard(guard);
    }
    if(!rc){
        library_track_name_set(&trk[k],fpl_track_name[k]);
        lfo_fade_restart(1u<<k);
        random_sound_changed(k);sync_reload=1;ui.force=1;
    }
    mpr_leave(old);return rc;
}
#endif
