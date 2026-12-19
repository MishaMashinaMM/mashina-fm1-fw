/* SPDX-License-Identifier: GPL-3.0-only
 * Verify the actual public SAVE/LOAD entry points and RESTORE LAST A/B
 * object with flat storage selected. The test harness owns simulated NOR.
 */
#define MPR_LIVE_NO_MAIN 1
#include "project_refs_live_test.c"
int main(void)
{
    int bad=0;
    memset(nor,255,sizeof nor);memset(&song,0,sizeof song);
    memset(trk,0,sizeof trk);memset(up_bank,0,sizeof up_bank);
    settings_init();host_tracks_init();midi_zone_reset();
    for(uint32_t k=0;k<NTRK;k++){
        midi_rx[k]=(uint8_t)(k+1u);set_engine_of(&trk[k],ENGI_ANALOG);
        trk[k].user=0;trk[k].p[P_ATK]=(int16_t)(20u+k);
    }
    song.sel=0;clean_layout_normal_writes=1;
    bad+=check("format commits FPS ownership, not MPR1",!clean_layout_initialize()&&!fpl_layout_owned());
    bad+=check("redundant witness is in retired index sectors",fpl_owner_probe()==FPT_OK &&
        fpl_owner_address(0)==0xD8000u && fpl_owner_address(1)==0xD9000u);
    char name[13];
    bad+=check("blank layout exposes no stored projects",!project_used(0)&&!project_used(26));
    bad+=check("new flat firmware defaults to strict rate",render_rate_fallback==RATE_FB_OFF);
    render_half_request[0]=RATE_11K;render_half_request[1]=RATE_22K;
    TSEL->p[P_ATK]=31;bad+=check("ordinary project save 01",!project_save_as(0,"FIRST"));
    render_rate_fallback=RATE_FB_22K;render_half_request[0]=RATE_FULL;render_half_request[3]=RATE_11K;
    TSEL->p[P_ATK]=99;bad+=check("ordinary project save 27",!project_save_as(26,"LAST"));
    bad+=check("slot 27 named",project_name(26,name)&&!strcmp(name,"LAST"));
    project_load(0);bad+=check("ordinary project load 01",TSEL->p[P_ATK]==31&&proj_cur==0);
    bad+=check("project 01 restores strict 11K and 22K",render_rate_fallback==RATE_FB_OFF &&
        render_half_request[0]==RATE_11K && render_half_request[1]==RATE_22K);
    project_load(26);bad+=check("ordinary project load 27",TSEL->p[P_ATK]==99&&proj_cur==26);
    bad+=check("project 27 restores independent rate policy",render_rate_fallback==RATE_FB_22K &&
        render_half_request[0]==RATE_FULL && render_half_request[3]==RATE_11K);
    bad+=check("rename 27 leaves sounds intact",!project_rename(26,"RENAMED")&&
        project_name(26,name)&&!strcmp(name,"RENAMED")&&TSEL->p[P_ATK]==99);
    TSEL->p[P_ATK]=77;
    render_rate_fallback=RATE_FB_FULL;render_half_request[2]=RATE_11K;
    uint32_t n=flat_live_capture_unsaved();
    bad+=check("separate full autosave object",n>0&&!st_save(OBJ_AUTOSAVE,proj_wire_u.raw,n));
    TSEL->p[P_ATK]=11;render_rate_fallback=RATE_FB_OFF;render_half_request[2]=RATE_FULL;
    ui_prefs|=PREF_RESTORE_ON;
    bad+=check("RESTORE LAST ON restores active 27 and unsaved edits",autosave_boot(1)&&
        proj_cur==26&&TSEL->p[P_ATK]==77);
    bad+=check("RESTORE LAST retains unsaved rate changes",render_rate_fallback==RATE_FB_FULL&&render_half_request[2]==RATE_11K);
    project_load(26);bad+=check("autosave did not overwrite stored 27",TSEL->p[P_ATK]==99);
    ui_prefs&=~PREF_RESTORE_ON;
    bad+=check("RESTORE LAST OFF loads 01",autosave_boot(1)&&proj_cur==0&&TSEL->p[P_ATK]==31);
    uint8_t old[MPR_MAX_RECORD]={0};
    uint32_t before=erases;
    bad+=check("legacy MPR1 and song writes blocked",mprs_save(0,old)&&
        st_save(OBJ_SONG1,old,sizeof old)&&st_save(OBJ_SONGIDX,old,sizeof old)&&erases==before);
    bad+=check("clear 27 does not affect project 01",!project_clear_slot(26)&&!project_used(26)&&project_used(0));
    bad+=check("no destructive reformat once FPS owned",clean_layout_initialize()!=0&&project_used(0));
    song.sel=0;trk[0].p[P_ATK]=42;
    bad+=check("USER save establishes clean sound",!up_store(0,"SHARED")&&!fpl_preset_modified(&trk[0]));
    trk[0].p[P_LEVEL]=11;trk[0].p[P_PAN]=-13;
    bad+=check("project-only mix settings do not mark sound",!fpl_preset_modified(&trk[0]));
    trk[0].p[P_ATK]=51;
    bad+=check("sound edit marked",fpl_preset_modified(&trk[0]));
    trk[0].p[P_ATK]=42;
    bad+=check("reverting actual value clears mark",!fpl_preset_modified(&trk[0]));
    trk[0].p[P_ATK]=51;
    bad+=check("save edited USER-derived project",!project_save_as(1,"EDITED"));
    /* This harness deliberately includes ui.c but not ui_draw.c.
     * The real display formatter is checked in the WASM regression. */
    project_load(1);
    char title[16];
    bad+=check("saved project retains preset provenance",fpl_snapshot_name(&trk[0],title)&&!strcmp(title,"SHARED"));
    bad+=check("saved project still differs from stored preset",fpl_preset_modified(&trk[0])&&trk[0].p[P_ATK]==51);
    song.sel=1;(void)up_load(0);trk[1].p[P_ATK]=51;
    bad+=check("overwriting USER from another track refreshes equality",!up_store(0,"NEW")&&!fpl_preset_modified(&trk[0]));
    uint8_t raw[LIB_ENTRY]={0};
    before=erases;
    bad+=check("factory LIBRARY cannot be overwritten",lib_slot_write(0,raw)&&erases==before);
    /* Real editor protocol, including independently validated FPC payload. */
    uint8_t backup[FPC_MAX],args[320];uint32_t bytes=0;
    ed_rep_n=0;ed_backup_handle(ED_FLAT_LIST,0,0);
    bad+=check("flat project list reports 27 logical slots",ed_rep_n==4u+27u*11u&&ed_rep[1]==0&&ed_rep[2]==27&&ed_rep[3]==1);
    uint32_t size=ed_bk_r32(ed_rep+4+11+1),crc=ed_bk_r32(ed_rep+4+11+6);
    for(uint32_t off=0;off<size;){
        uint32_t count=size-off;if(count>256u)count=256u;
        args[0]=1;for(uint32_t j=0;j<5;j++)args[1+j]=(off>>(7*j))&127u;
        args[6]=count&127u;args[7]=count>>7;
        ed_rep_n=0;ed_backup_handle(ED_FLAT_GET,args,8);
        if(ed_rep[1]||ed_unpack7(ed_rep+9,ed_rep_n-9,backup+off,count)!=count)break;
        off+=count;bytes=off;
    }
    bad+=check("chunked GET exports exact project CRC",bytes==size&&size>0&&st_crc32(backup,size)==crc);
    /* Erase stored slot, then restore it via BEGIN / CHUNK / COMMIT. */
    bad+=check("clear before restore",!project_clear_slot(1));
    args[0]=0;args[1]=1;
    for(uint32_t j=0;j<5;j++){args[2+j]=(size>>(7*j))&127u;args[7+j]=(crc>>(7*j))&127u;}
    ed_rep_n=0;ed_backup_handle(ED_FLAT_PUT,args,12);
    int ok=ed_rep_n==3&&ed_rep[2]==0;
    for(uint32_t off=0;ok&&off<size;){
        uint32_t count=size-off;if(count>256u)count=256u;
        args[0]=1;args[1]=1;
        for(uint32_t j=0;j<5;j++)args[2+j]=(off>>(7*j))&127u;
        ed_rep_n=0;ed_bk_pack(backup+off,count);uint32_t packed=ed_rep_n;
        memcpy(args+7,ed_rep,packed);
        ed_rep_n=0;ed_backup_handle(ED_FLAT_PUT,args,7+packed);
        ok=ed_rep_n==3&&ed_rep[2]==0;off+=count;
    }
    args[0]=2;args[1]=1;ed_rep_n=0;ed_backup_handle(ED_FLAT_PUT,args,2);
    bad+=check("chunked PUT restores independent snapshot",ok&&ed_rep[2]==0&&project_used(1));
    project_load(1);bad+=check("restored project still has its own sound",trk[0].p[P_ATK]==51);
    /* Old protocol is not an alias for the new project store. */
    ed_rep_n=0;bad+=check("legacy archive command refused",!ed_backup_handle(ED_BACKUP_LIST,0,0));
    /* Complete USER editor operations must not touch the live sound or
     * the embedded project copy, even when the source slot is deleted. */
    uint8_t rec[LIB_ENTRY]={0},packet[1+LIB_WIRE_PAYLOAD];
    memcpy(rec,up_rec(0),sizeof(up_rec_t));
    up_rec_t changed;memcpy(&changed,rec,sizeof changed);
    up_set_value(&changed,P_ATK,64);memcpy(rec,&changed,sizeof changed);
    packet[0]=0;lib_pack7(rec,LIB_ENTRY,packet+1);
    ed_rep_n=0;ed_backup_handle(ED_FLAT_USER_PUT,packet,sizeof packet);
    bad+=check("complete USER PUT preserves independent live sound",ed_rep_n==2&&ed_rep[1]==0&&
        up_value(up_rec(0),P_ATK)==64&&trk[0].p[P_ATK]==51&&fpl_preset_modified(&trk[0]));
    before=erases;packet[0]=UP_SLOTS;ed_rep_n=0;ed_backup_handle(ED_FLAT_USER_PUT,packet,sizeof packet);
    bad+=check("invalid USER destination cannot erase flash",ed_rep[1]!=0&&erases==before);
    packet[0]=0;ed_rep_n=0;ed_backup_handle(ED_FLAT_USER_PUT,packet,1);
    bad+=check("USER erase retains original live name and provenance",ed_rep[1]==0&&!up_used(0)&&
        trk[0].user==1&&fpl_snapshot_name(&trk[0],title)&&!strcmp(title,"SHARED")&&fpl_preset_modified(&trk[0]));
    project_load(1);bad+=check("saved project unaffected by USER erase",trk[0].p[P_ATK]==51&&trk[0].user==1);
    /* Exercise a complete canonical FM6 companion, not just analog. */
    song.sel=2;set_engine_of(TSEL,ENGI_FM6);
    uint8_t init_voice[FP_SIZE+1u];fm6_unpack(FM6_INIT,init_voice);fm6_set_patch(2,init_voice);
    bad+=check("save FM6 source",!up_store(2,"FM6 SOURCE"));
    memset(rec,0,sizeof rec);memcpy(rec,up_rec(2),sizeof(up_rec_t));memcpy(rec+sizeof(up_rec_t),upf.e[2].pk,UPF_PK);
    packet[0]=3;lib_pack7(rec,LIB_ENTRY,packet+1);
    ed_rep_n=0;ed_backup_handle(ED_FLAT_USER_PUT,packet,sizeof packet);
    bad+=check("USER PUT retains FM6 companion bytes",ed_rep[1]==0&&up_used(3)&&
        upf.e[3].tag==upf_tag(up_rec(3))&&!memcmp(upf.e[3].pk,rec+sizeof(up_rec_t),UPF_PK));
    /* A failed second-object write must not silently report success or
     * leave a newly inserted FM6 sound without its companion. */
    packet[0]=4;fail_erase_at=erases+1u;
    ed_rep_n=0;ed_backup_handle(ED_FLAT_USER_PUT,packet,sizeof packet);
    bad+=check("FM6 companion failure reports error and rolls back empty slot",
        ed_rep[1]!=0&&!up_used(4)&&up_used(3)&&
        !memcmp(upf.e[3].pk,rec+sizeof(up_rec_t),UPF_PK));
    project_load(1);bad+=check("USER writes and failure leave project sound untouched",trk[0].p[P_ATK]==51);
    /* State backup must capture a detached unsaved live performance without
     * writing a project or silently turning it into slot 01. */
    proj_cur=PROJ_NO_SLOT;live.cur=-1;trk[0].p[P_ATK]=83;
    ed_rep_n=0;ed_backup_handle(ED_FLAT_STATE_LIST,0,0);
    bad+=check("state LIST captures live and settings",ed_rep_n==25u&&ed_rep[1]==0&&ed_rep[2]==2);
    uint32_t live_len=ed_bk_r32(ed_rep+4),live_crc=ed_bk_r32(ed_rep+9);
    bad+=check("detached backup keeps active-slot sentinel",live_len>0&&
        ED_BK_RAW[live_len-1]==255&&st_crc32(ED_BK_RAW,live_len)==live_crc);
    uint8_t live_backup[FPC_MAX+1u];memcpy(live_backup,ED_BK_RAW,live_len);
    before=erases;trk[0].p[P_ATK]=17;
    args[0]=0;args[1]=0;
    for(uint32_t j=0;j<5;j++){args[2+j]=(live_len>>(7*j))&127u;args[7+j]=(live_crc>>(7*j))&127u;}
    ed_rep_n=0;ed_backup_handle(ED_FLAT_STATE_PUT,args,12);ok=ed_rep[2]==0;
    for(uint32_t off=0;ok&&off<live_len;){
        uint32_t count=live_len-off;if(count>256u)count=256u;
        args[0]=1;args[1]=0;for(uint32_t j=0;j<5;j++)args[2+j]=(off>>(7*j))&127u;
        ed_rep_n=0;ed_bk_pack(live_backup+off,count);uint32_t packed=ed_rep_n;
        memcpy(args+7,ed_rep,packed);ed_rep_n=0;ed_backup_handle(ED_FLAT_STATE_PUT,args,7+packed);
        ok=ed_rep[2]==0;off+=count;
    }
    args[0]=2;args[1]=0;ed_rep_n=0;ed_backup_handle(ED_FLAT_STATE_PUT,args,2);
    bad+=check("state restore commits unsaved live separately",ok&&ed_rep[2]==0&&
        proj_cur==PROJ_NO_SLOT&&trk[0].p[P_ATK]==83&&erases>before);
    ui_prefs|=PREF_RESTORE_ON;trk[0].p[P_ATK]=12;
    bad+=check("detached live state restored after boot",autosave_boot(1)&&proj_cur==PROJ_NO_SLOT&&trk[0].p[P_ATK]==83);
    project_load(1);bad+=check("live backup restore did not touch stored project",trk[0].p[P_ATK]==51);
    /* Corrupt one independent witness: the other still proves ownership.
     * Destroy every project header: a previously initialized device must
     * not automatically erase anything, including USER/auxiliary data. */
    uint32_t owner_a=fpl_owner_address(0),owner_b=fpl_owner_address(1);
    nor[owner_a]^=1u;
    bad+=check("one damaged ownership witness leaves layout readable",fpl_layout_owned()==FPT_OK);
    for(uint32_t i=0;i<FPS_SECTORS;i++)memset(nor+fps_address(i),0,32u);
    before=erases;uint32_t writes_before=writes;
    bad+=check("corrupt pool never authorizes a clean format",
        fpl_layout_owned()==FPT_IO && clean_layout_initialize()!=0 &&
        erases==before && writes==writes_before && !fps_dir.ready);
    nor[owner_b]^=1u;
    bad+=check("two damaged witnesses still fail closed",
        fpl_layout_owned()==FPT_IO && clean_layout_initialize()!=0 &&
        erases==before && writes==writes_before);
    /* Interrupted initial commit: even with neither witness written, FPS
     * magic from an incomplete header blocks a new destructive format. */
    memset(nor+owner_a,255,4096);memset(nor+owner_b,255,4096);
    uint32_t torn_magic=FPS_MAGIC|0xFF000000u;
    memcpy(nor+FPS_BASE,&torn_magic,sizeof torn_magic);
    bad+=check("torn FPS header blocks format without witness",
        fpl_layout_owned()==FPT_IO && clean_layout_initialize()!=0 && erases==before);
    return !!bad;
}
