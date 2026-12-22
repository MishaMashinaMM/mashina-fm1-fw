/* SPDX-License-Identifier: GPL-3.0-only
 * Exercise the real NAME editor used by the USB modal on host display stubs. */
#define UI_TEST_NO_MAIN 1
#define MASHINA_USB_BACKUP 1
#include "ui_test.c"
#include "usb_storage_ui.c"
static void usb_backup_page_draw(void){}
int main(void){
    int bad=0;ui_power_on();
    name_open(NK_USB_SAVE,0);
    bad+=check("USB NAME opens with default BACK",name_on()&&nm.len==4&&nm.cur==4&&!strcmp(nm.s,"BACK"));
    bad+=check("USB NAME limits basename to 8 characters",nm_len_max()==8);
    name_draw();
    bad+=check("USB NAME draws the standard editor",felucca_dbg.stage==0x33u);
    for(unsigned i=0;i<4;i++){bad+=check("USB NAME accepts additional character",nm_insert('1'));nm.cur++;}
    bad+=check("USB NAME rejects ninth character",!nm_insert('2')&&nm.len==8);
    nm_do(NB_DEL);bad+=check("USB NAME supports deletion",nm.len==7);
    nm_knob(0,-2);nm_knob(1,1);bad+=check("USB NAME supports cursor and character knobs",nm.cur==5&&nm.len==7);
    name_ok();bad+=check("generic NAME confirm cannot save or rename a project",name_on()&&nm.kind==NK_USB_SAVE);
    name_close();bad+=check("USB NAME closes without ordinary storage writes",!name_on());
    name_open(NK_PROJ_SAVE,0);bad+=check("normal project name still permits 12 characters",nm_len_max()==12);
    name_close();
    usb_ui_select_header("USB STORAGE");
    bad+=check("USB selection hint fits header",text_w(&AF_S,"PRESETS: CHANGE SELECTION")<=224);
    usb_ui_card(68,"LOAD BACKUP",1);
    usb_ui_card(100,"SAVE BACKUP",0);
    usb_ui_footer("OCT- CANCEL","OCT+ SELECT");
    bad+=check("USB active choice has accent outline",host_screen[68*240+4]==swap16(T_VALUE)&&host_screen[91*240+235]==swap16(T_VALUE));
    bad+=check("USB inactive choice has subtle outline",host_screen[100*240+4]==swap16(T_RULE)&&host_screen[123*240+235]==swap16(T_RULE));
    bad+=check("USB footer labels fit",text_w(&AF_S,"OCT+ LOAD / SAVE")<=114&&text_w(&AF_S,"OCT- EXIT HOST")<=114);
    usb_ui_select_header("LOAD BACKUP");
    for(unsigned i=0;i<7;i++)usb_ui_card(39+25*i,"LONG BACKUP FILENAME TEST.MFB",i==6);
    usb_ui_footer("OCT- CANCEL","OCT+ LOAD");
    bad+=check("USB seven file rows fit above footer",host_screen[212*240+235]==swap16(T_VALUE)&&host_screen[222*240+123]==swap16(T_VALUE));
    usb_ui_header("USB STORAGE","POWERED USB OTG");
    usb_ui_card(92,"CONNECT POWERED STICK",1);
    usb_ui_card(126,"LOOKING FOR A STICK",0);
    bad+=check("USB mount status fits below connection card",host_screen[92*240+4]==swap16(T_VALUE)&&host_screen[126*240+4]==swap16(T_RULE));
    usb_ui_card(126,"READING THE STICK",0);
    bad+=check("USB mount progress keeps connection card",host_screen[115*240+235]==swap16(T_VALUE)&&host_screen[149*240+235]==swap16(T_RULE));
    usb_ui_busy("RESTORING BACKUP","LIVE PERFORMANCE");
    bad+=check("USB busy screen has framed warning",host_screen[168*240+4]==swap16(T_VALUE)&&host_screen[191*240+235]==swap16(T_VALUE));
    bad+=check("USB busy screen hides previous footer",host_screen[222*240+123]==swap16(T_BG));
    return !!bad;
}
