/* Regression for GLO EQ -> HOME and static SAVE modal rendering.
 * Use the real display renderer and simulated panel, not just page metadata. */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

int main(void)
{
    int bad=0;
    static uint16_t body[240u*198u];
    ui_power_on();
    set_engine_of(TSEL,ENGI_INDUSTRIAL);TSEL->engine=TSEL->eng_req;
    for(uint32_t page=0;page<2;page++){
        go_title("FX QUALITY");frame();
        press(B_HOME);
        ui.hset[0]=ui.hset[1]=(uint8_t)page;
        ui.hot_t=0;ui.force=1;ui_draw();
        bad+=check("HOME is selected and uses grid",ui.home && engine_edit_grid() && home_set()==page);
        memcpy(body,host_screen+24u*240u,sizeof body);
        go_title("EQ");frame();
        bad+=check("actual GLO EQ remains grid family",!ui.home && glo_parameter_grid());
        press(B_HOME);
        ui.hset[0]=ui.hset[1]=(uint8_t)page;
        ui.hot_t=0;ui.force=1;ui_draw();
        bad+=check("HOME body is identical after EQ and FX QUALITY",
            ui.home && home_set()==page && !memcmp(body,host_screen+24u*240u,sizeof body));
    }
    /* A standalone question must clear the underlying page, preserve
     * navigation, and not blit again while its state is unchanged. */
    go_title("PROJECT");frame();
    uint8_t origin=ui.page,track=song.sel;
    const uint8_t kinds[]={CF_OVR_PROJ,CF_OVR_USER,CF_ERASE_USER,CF_CLEAR_SLOT,
        CF_INIT_SYS,CF_INIT_SOUND,CF_RECALL_SOUND,CF_CPU_TEST,CF_CLEAR_MOTION};
    for(uint32_t k=0;k<NELEM(kinds);k++){
        host_screen[200u*240u+120u]=swap16(0xffffu);
        confirm_open(kinds[k],0);ui_draw();
        bad+=check("confirmation owns screen; no background page or clipping",
            !dlg_notice() && !scr_nhole && felucca_dbg.stage==0x31u &&
            host_screen[200u*240u+120u]==swap16(T_BG));
        uint64_t sent=ui_sent_px;uint32_t fills=host_big_fills;
        ui_draw();
        bad+=check("unchanged confirmation sends no LCD pixels",sent==ui_sent_px && fills==host_big_fills);
        press(B_OCTDN);
        bad+=check("cancel restores original page and track",!dlg_on() && ui.page==origin && song.sel==track);
    }
    confirm_open(CF_OVR_PROJ,0);ui_draw();
    press(B_OCTUP);
    bad+=check("confirm YES opens project NAME",name_on() && nm.kind==NK_PROJ_SAVE);
    ui.force=1;ui_draw();
    bad+=check("NAME panel rendered, with distinct diagnostic stage",felucca_dbg.stage==0x33u);
    uint64_t sent=ui_sent_px;ui_draw();
    bad+=check("unchanged text editor sends no LCD pixels",sent==ui_sent_px);
    press(B_OCTDN);
    bad+=check("cancel NAME returns to original page",!name_on() && ui.page==origin && song.sel==track);
    const uint8_t names[]={NK_USER_SAVE,NK_USER_RENAME,NK_PROJ_RENAME,NK_LYRIC};
    for(uint32_t k=0;k<NELEM(names);k++){
        name_open(names[k],0);ui_draw();
        bad+=check("all text editor types use independent screen",name_on() && felucca_dbg.stage==0x33u && !scr_nhole);
        press(B_OCTDN);
        bad+=check("text editor cancel retains navigation",!name_on() && ui.page==origin && song.sel==track);
    }
    /* Empty USER rename is refused, editor stays open; successful save
     * returns to original page. Host has no physical flash. */
    name_open(NK_USER_RENAME,0);ui_draw();press(B_OCTUP);
    bad+=check("failed rename remains in text editor",name_on() && nm.kind==NK_USER_RENAME);
    press(B_OCTDN);
    name_open(NK_USER_SAVE,0);ui_draw();press(B_OCTUP);
    bad+=check("successful USER save returns to original page",!name_on() && up_used(0) && ui.page==origin && song.sel==track);
    name_open(NK_PROJ_SAVE,0);ui_draw();press(B_OCTUP);
    bad+=check("successful project save returns to original page",!name_on() && project_used(0) && ui.page==origin && song.sel==track);
    /* REC deletion uses the shared question renderer but keeps the
     * original macro selection/confirmation logic. */
    cm_ui_open=1;cm_count=2;cm_pick=1;cm_wait=cm_delete=cm_settle=0;
    cm_rows[0][0]=20;cm_rows[1][0]=21;ui.force=1;ui_draw();
    press(B_OCTDN);
    bad+=check("macro delete opens standalone confirmation",cm_delete && cm_count==2 && felucca_dbg.stage==0x31u);
    press(B_OCTDN);
    bad+=check("macro delete cancel keeps row and table",cm_ui_open && !cm_delete && cm_count==2 && cm_pick==1);
    press(B_OCTDN);press(B_OCTUP);
    bad+=check("macro delete YES deletes selected row and restores table",
        cm_ui_open && !cm_delete && cm_count==1 && cm_pick==0 && cm_rows[0][0]==20);
    return !!bad;
}
