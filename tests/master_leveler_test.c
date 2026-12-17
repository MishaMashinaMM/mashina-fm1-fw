/* Master leveler: production render, actual menu, settings round trip. */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static void level_feed(int32_t peak, uint32_t blocks)
{
    for(uint32_t i=0;i<CTL;i++){mix_l[i]=peak;mix_r[i]=-peak;wet[i]=0;}
    while(blocks--)lev_block(CTL);
}
static void level_reset(void){lev_env=lev_dg=0;lev_cur=lev_g=32768;lim_env=LIM_T;dc_l=dc_r=dce_l=dce_r=0;fx_lowcut=0;}
int main(void)
{
    int bad=0;
    ui_power_on();
    settings_fresh();
    bad+=check("HOME menu has six pages; LEVELER replaces BPM LOCK on AUDIO K4",MP_COUNT==6u && MPAGE[1].row[3]==MI_LEVELER && MPAGE[2].row[3]==MI_BPMLOCK);
    bad+=check("legacy leveler default and modes",menu_get(MI_LEVELER)==LEVELER_FULL && menu_n(MI_LEVELER)==3u &&
        str_eq(menu_vname(MI_LEVELER,0),"OFF") && str_eq(menu_vname(MI_LEVELER,1),"LITE") && str_eq(menu_vname(MI_LEVELER,2),"FULL"));
    hold(B_HOME);ui.menu_sel=MI_LOWCUT;turn(EN_K4,-1);
    bad+=check("K4 selects LITE on AUDIO",ui.menu_sel==MI_LEVELER && master_leveler==LEVELER_LITE);
    turn(EN_K4,-1);
    bad+=check("K4 selects OFF on AUDIO",master_leveler==LEVELER_OFF);
    turn(EN_SELECT,1);turn(EN_K4,1);
    bad+=check("MIDI K4 operates BPM LOCK",ui.menu_sel==MI_BPMLOCK && master_leveler==LEVELER_OFF);
    press(B_HOME);
    for(uint32_t mode=0;mode<3u;mode++){
        persist_t p={0};
        menu_put(MI_LEVELER,mode);settings_export(&p);master_leveler=LEVELER_FULL;
        bad+=check("mode survives settings export/import",settings_import(&p,sizeof p) && master_leveler==mode);
    }
    level_reset();menu_put(MI_LEVELER,LEVELER_FULL);level_feed(48000,3000);
    int32_t full_loud=lev_g;
    level_reset();level_feed(3000,3000);
    int32_t full_quiet=lev_g;
    level_reset();menu_put(MI_LEVELER,LEVELER_LITE);level_feed(48000,3000);
    int32_t lite_loud=lev_g;
    level_reset();level_feed(3000,3000);
    int32_t lite_quiet=lev_g;
    bad+=check("LITE reduces compensation and limits target range",
        full_loud<lite_loud && lite_loud>=23198 && lite_loud<32768 && full_quiet>lite_quiet && lite_quiet<=41252 && lite_quiet>32768);
    menu_put(MI_LEVELER,LEVELER_OFF);level_feed(48000,1);
    bad+=check("OFF transitions from previous gain without an abrupt step",lev_cur==lite_quiet && lev_g<lite_quiet && lev_g>32768);
    level_feed(48000,1000);
    bad+=check("OFF settles to exact unity, resets detector",lev_g==32768 && lev_cur==32768 && !lev_env && !lev_dg);
    level_feed(1000,100);level_feed(96000,100);
    bad+=check("OFF ignores input peak",lev_g==32768 && !lev_env);
    for(uint32_t i=0;i<CTL*4u;i++){int32_t l=70000,r=-70000;master_out(&l,&r);}
    bad+=check("OFF retains peak limiter",lim_env>LIM_T);
    menu_put(MI_LEVELER,LEVELER_FULL);level_feed(48000,3000);
    bad+=check("re-enabling FULL restores original compensation",lev_g==full_loud);
    return !!bad;
}
