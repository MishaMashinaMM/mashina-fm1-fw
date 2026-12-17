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
    bad+=check("format commits FPS ownership, not MPR1",!clean_layout_initialize()&&!fpt_mount_owned());
    char name[13];
    bad+=check("blank layout exposes no stored projects",!project_used(0)&&!project_used(26));
    TSEL->p[P_ATK]=31;bad+=check("ordinary project save 01",!project_save_as(0,"FIRST"));
    TSEL->p[P_ATK]=99;bad+=check("ordinary project save 27",!project_save_as(26,"LAST"));
    bad+=check("slot 27 named",project_name(26,name)&&!strcmp(name,"LAST"));
    project_load(0);bad+=check("ordinary project load 01",TSEL->p[P_ATK]==31&&proj_cur==0);
    project_load(26);bad+=check("ordinary project load 27",TSEL->p[P_ATK]==99&&proj_cur==26);
    bad+=check("rename 27 leaves sounds intact",!project_rename(26,"RENAMED")&&
        project_name(26,name)&&!strcmp(name,"RENAMED")&&TSEL->p[P_ATK]==99);
    TSEL->p[P_ATK]=77;
    uint32_t n=flat_live_capture_unsaved();
    bad+=check("separate full autosave object",n>0&&!st_save(OBJ_AUTOSAVE,proj_wire_u.raw,n));
    TSEL->p[P_ATK]=11;ui_prefs|=PREF_RESTORE_ON;
    bad+=check("RESTORE LAST ON restores active 27 and unsaved edits",autosave_boot(1)&&
        proj_cur==26&&TSEL->p[P_ATK]==77);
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
    return !!bad;
}
