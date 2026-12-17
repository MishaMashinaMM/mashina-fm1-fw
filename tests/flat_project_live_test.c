/* SPDX-License-Identifier: GPL-3.0-only
 * Actual firmware capture/apply path, simulated NOR. The old boot/UI
 * remains selected; explicitly initialize and exercise flat calls here.
 */
#define MPR_LIVE_NO_MAIN 1
#include "project_refs_live_test.c"
int main(void)
{
    int bad=0;
    memset(nor,255,sizeof nor);
    memset(&song,0,sizeof song);
    memset(trk,0,sizeof trk);
    memset(up_bank,0,sizeof up_bank);
    settings_init();
    host_tracks_init();
    midi_zone_reset();
    for(uint32_t k=0;k<NTRK;k++){
        midi_rx[k]=(uint8_t)(k+1u);
        set_engine_of(&trk[k],ENGI_ANALOG);
        trk[k].user=0;
        trk[k].p[P_ATK]=(int16_t)(20u+k);
        trk[k].p[P_MUTE]=0;
    }
    song.sel=0;
    bad+=check("flat pool initialized explicitly",!fpt_initialize_blank());
    /* Two snapshots share USER provenance but not the saved sound. */
    TSEL->p[P_ATK]=42;
    (void)up_store(0,"SHARED");
    bad+=check("shared preset assigned",!project_reference_load(0,0));
    TSEL->p[P_ATK]=51;
    midi_transpose[0]=12;
    global_eq_on=1;global_eq_gain[0]=7;
    midi_fixed_vel[0]=91;
    bad+=check("modified shared sound and audible unassigned tracks save",!flat_live_save(0,"FIRST"));
    TSEL->p[P_ATK]=67;
    midi_transpose[0]=-12;
    global_eq_gain[0]=-7;
    midi_fixed_vel[0]=73;
    bad+=check("slot 27 can save different snapshot of same preset",!flat_live_save(26,"LAST"));
    /* Overwrite the original preset. Neither snapshot may depend on it. */
    TSEL->p[P_ATK]=90;
    (void)up_store(0,"OVERWRITE");
    TSEL->p[P_ATK]=100;
    bad+=check("project 01 independent of overwritten preset",!flat_live_load(0)&&
        trk[0].p[P_ATK]==51&&trk[0].user==1u&&midi_transpose[0]==12&&
        global_eq_gain[0]==7&&midi_fixed_vel[0]==91&&proj_cur==0&&
        !trk[5].p[P_MUTE]&&trk[5].p[P_ATK]==25&&
        !strcmp(fpl_track_name[0],"SHARED"));
    bad+=check("project 27 restores its distinct sound and settings",!flat_live_load(26)&&
        trk[0].p[P_ATK]==67&&midi_transpose[0]==-12&&global_eq_gain[0]==-7&&
        midi_fixed_vel[0]==73&&proj_cur==26);
    bad+=check("empty recall cannot mutate live state",flat_live_load(2)==FPT_EMPTY&&
        trk[0].p[P_ATK]==67&&proj_cur==26);
    return !!bad;
}
