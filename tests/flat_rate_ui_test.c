/* SPDX-License-Identifier: GPL-3.0-only
 * Native emulator smoke for the real flat HOME and performance-monitor UI. */
#define MASHINA_EMU_REFS 1
#define MASHINA_EMU_LIB96 1
#define MASHINA_FLAT_PROJECTS 1
#define MASHINA_SYNTH_ONLY 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
/* Native GCC retains dormant legacy GEN code; the separate target/wasm
 * build still has the production link-time tripwire. Host UI never uses this. */
project_store_t proj_slot[4];
int main(void){
    web_nor_erase();web_boot();
    assert(render_rate_fallback==RATE_FB_OFF);
    ui.menu=1;menu_page_go(menu_page_of(MI_RATE_FALLBACK));
    assert(menu_tab()==MTAB_SYSTEM && MPAGE[menu_page()].row[0]==MI_RATE_FALLBACK);
    assert(menu_n(MI_RATE_FALLBACK)==3 && str_eq(menu_vname(MI_RATE_FALLBACK,0),"OFF"));
    draw_menu();
    web_enc(EN_K1,1);menu_input(0);
    assert(render_rate_fallback==RATE_FB_22K);draw_menu();
    web_enc(EN_K1,1);menu_input(0);
    assert(render_rate_fallback==RATE_FB_FULL);draw_menu();
    web_enc(EN_K1,-1);menu_input(0);web_enc(EN_K1,-1);menu_input(0);
    assert(render_rate_fallback==RATE_FB_OFF);
    ui.menu=0;ui.perf_monitor=1;song.sel=0;
    set_engine_of(&trk[0],ENGI_ANALOG);trk[0].engine=trk[0].eng_req;
    monitor_profile_enter();
    assert(render_rate(&trk[0])==RATE_FULL);
    web_enc(EN_K1,1);ui_input();
    assert(render_rate(&trk[0])==RATE_22K);
    web_enc(EN_K1,1);ui_input();
    assert(render_rate(&trk[0])==RATE_11K && monitor_mode_notice==MON_MODE_QUARTER);
    draw_perf_monitor(1);
    web_enc(EN_K1,-1);ui_input();
    assert(render_rate(&trk[0])==RATE_22K);
    web_enc(EN_K1,-1);ui_input();
    assert(render_rate(&trk[0])==RATE_FULL);
    monitor_profile_leave();
    puts("Flat rate UI: HOME policy and performance monitor passed");
    return 0;
}
