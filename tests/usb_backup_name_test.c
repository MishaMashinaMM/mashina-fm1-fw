/* SPDX-License-Identifier: GPL-3.0-only
 * Exercise the real NAME editor used by the USB modal on host display stubs. */
#define UI_TEST_NO_MAIN 1
#define MASHINA_USB_BACKUP 1
#include "ui_test.c"
#include "usb_storage_fat.h"
#include "usb_storage_ui.c"
/* The host does not run the hardware loader; model its force-driven status draw. */
static void usb_backup_page_draw(void){
    if(ui.force){usb_ui_header("USB STORAGE","GLO / SYSTEM");ui.force=0;}
}
int main(void){
    int bad=0;ui_power_on();
    name_open(NK_USB_SAVE,0);
    bad+=check("USB NAME opens with default BACK",name_on()&&nm.len==4&&nm.cur==4&&!strcmp(nm.s,"BACK"));
    bad+=check("USB NAME limits basename to 8 characters",nm_len_max()==8);
    name_draw();
    bad+=check("USB NAME draws the standard editor",felucca_dbg.stage==0x33u);
    unsigned name_fills=host_big_fills;
    nm_knob(0,-1);name_draw();nm_knob(0,1);name_draw();
    bad+=check("USB NAME cursor edits never clear the whole screen",host_big_fills==name_fills);
    for(unsigned i=0;i<4;i++){bad+=check("USB NAME accepts additional character",nm_insert('1'));nm.cur++;}
    bad+=check("USB NAME rejects ninth character",!nm_insert('2')&&nm.len==8);
    nm_do(NB_DEL);bad+=check("USB NAME supports deletion",nm.len==7);
    nm_knob(0,-2);nm_knob(1,1);bad+=check("USB NAME supports cursor and character knobs",nm.cur==5&&nm.len==7);
    name_ok();bad+=check("generic NAME confirm cannot save or rename a project",name_on()&&nm.kind==NK_USB_SAVE);
    name_close();bad+=check("USB NAME closes without ordinary storage writes",!name_on());
    name_open(NK_PROJ_SAVE,0);bad+=check("normal project name still permits 12 characters",nm_len_max()==12);
    name_close();
    usb_ui_actions(-1,0);
    bad+=check("USB selection hint fits header",text_w(&AF_S,"PRESETS: CHANGE SELECTION")<=224);
    bad+=check("USB active choice has accent outline",host_screen[68*240+4]==swap16(T_VALUE)&&host_screen[91*240+235]==swap16(T_VALUE));
    bad+=check("USB inactive choice has subtle outline",host_screen[100*240+4]==swap16(T_RULE)&&host_screen[123*240+235]==swap16(T_RULE));
    bad+=check("USB footer labels fit",text_w(&AF_S,"OCT+ LOAD / SAVE")<=114&&text_w(&AF_S,"OCT- EXIT HOST")<=114);
    uint32_t fills=host_big_fills,rows=host_blit_rows;
    static uint16_t header[34*240],footer[18*240];
    memcpy(header,host_screen,sizeof header);memcpy(footer,host_screen+222*240,sizeof footer);
    usb_ui_actions(0,1);
    bad+=check("USB choice changes only two rows without clearing LCD",host_big_fills==fills&&host_blit_rows-rows==48&&host_screen[100*240+4]==swap16(T_VALUE)&&host_screen[68*240+4]==swap16(T_RULE));
    bad+=check("USB choice preserves header and footer",!memcmp(header,host_screen,sizeof header)&&!memcmp(footer,host_screen+222*240,sizeof footer));
    rows=host_blit_rows;usb_ui_actions(1,1);
    bad+=check("USB unchanged choice draws nothing",host_big_fills==fills&&host_blit_rows==rows);
    sqfat_named_t named[9]={0};
    for(unsigned i=0;i<9;i++){str_cpy(named[i].name,"BACK0.MFB",sizeof named[i].name);named[i].name[4]='0'+i;}
    usb_ui_files(named,9,~0u,6);
    bad+=check("USB seven file rows fit above footer",host_screen[212*240+235]==swap16(T_VALUE)&&host_screen[222*240+123]==swap16(T_VALUE));
    fills=host_big_fills;rows=host_blit_rows;
    memcpy(header,host_screen,sizeof header);memcpy(footer,host_screen+222*240,sizeof footer);
    usb_ui_files(named,9,6,2);
    bad+=check("USB same-page file selection redraws two rows only",host_big_fills==fills&&host_blit_rows-rows==48&&host_screen[89*240+4]==swap16(T_VALUE)&&host_screen[189*240+4]==swap16(T_RULE));
    rows=host_blit_rows;usb_ui_files(named,9,2,2);
    bad+=check("USB unchanged file selection draws nothing",host_big_fills==fills&&host_blit_rows==rows);
    usb_ui_files(named,9,2,8);
    bad+=check("USB short last page replaces two rows and clears empty rows",host_big_fills==fills&&host_blit_rows-rows==48&&host_screen[64*240+4]==swap16(T_VALUE)&&host_screen[89*240+4]==swap16(T_BG)&&host_screen[212*240+235]==swap16(T_BG));
    rows=host_blit_rows;usb_ui_files(named,9,8,0);
    bad+=check("USB returning to a full page redraws seven rows only",host_big_fills==fills&&host_blit_rows-rows==7*24&&host_screen[39*240+4]==swap16(T_VALUE)&&host_screen[189*240+4]==swap16(T_RULE));
    bad+=check("USB list keeps header and footer through scrolling",!memcmp(header,host_screen,sizeof header)&&!memcmp(footer,host_screen+222*240,sizeof footer));
    usb_ui_header("USB STORAGE","POWERED USB OTG");
    usb_ui_card(92,"CONNECT POWERED STICK",1);
    usb_ui_card(126,"LOOKING FOR A STICK",0);
    bad+=check("USB mount status fits below connection card",host_screen[92*240+4]==swap16(T_VALUE)&&host_screen[126*240+4]==swap16(T_RULE));
    usb_ui_card(126,"READING THE STICK",0);
    bad+=check("USB mount progress keeps connection card",host_screen[115*240+235]==swap16(T_VALUE)&&host_screen[149*240+235]==swap16(T_RULE));
    usb_ui_busy("RESTORING BACKUP","LIVE PERFORMANCE");
    bad+=check("USB busy screen has framed warning",host_screen[168*240+4]==swap16(T_VALUE)&&host_screen[191*240+235]==swap16(T_VALUE));
    bad+=check("USB busy screen hides previous footer",host_screen[222*240+123]==swap16(T_BG));
    for(unsigned i=0;i<NELEM(PAGES);i++)if(str_eq(PAGES[i].title,"USB STORAGE")){ui.page=i;break;}
    ui.home=ui.menu=ui.layer=ui.confirm=0;ui.force=0;
    unsigned next=(song.sel+1u)%NTRK;track_select(next);
    bad+=check("USB status page track selection does not force redraw",usb_backup_page()&&song.sel==next&&!ui.force);
    frame(); /* settle the normal UI's initial dirty-state bookkeeping */
    fills=host_big_fills;rows=host_blit_rows;
    int stable=1;
    for(unsigned k=0;k<4;k++){turn(EN_K1+k,1);stable &= usb_backup_page();}
    turn(EN_PRESET,1);stable &= usb_backup_page();
    bad+=check("USB status page does not redraw for inactive knobs",stable&&host_big_fills==fills&&host_blit_rows==rows);
    return !!bad;
}
