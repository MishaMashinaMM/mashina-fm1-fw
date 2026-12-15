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
    go_title("PROJECT");frame();
    confirm_open(CF_OVR_PROJ,0);ui.force=1;ui_draw();
    bad+=check("overwrite dialog is static, not drawn over live page",dlg_save_overwrite() && !dlg_notice() && felucca_dbg.stage==0x31u);
    bad+=check("overwrite dialog has a black interior and one-pixel white border",
        host_screen[66u*240u+14u]==swap16(RGB(255,255,255)) &&
        host_screen[70u*240u+18u]==swap16(RGB(0,0,0)));
    press(B_OCTUP);
    bad+=check("confirm YES opens project NAME",name_on() && nm.kind==NK_PROJ_SAVE);
    ui.force=1;ui_draw();
    bad+=check("NAME panel rendered, with distinct diagnostic stage",felucca_dbg.stage==0x33u);
    press(B_OCTDN);
    bad+=check("cancel NAME returns without saving",!name_on());
    return !!bad;
}
