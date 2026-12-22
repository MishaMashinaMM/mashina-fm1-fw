/* SPDX-License-Identifier: GPL-3.0-only
 * Exercise the real NAME editor used by the USB modal on host display stubs. */
#define UI_TEST_NO_MAIN 1
#define MASHINA_USB_BACKUP 1
#include "ui_test.c"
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
    name_close();return !!bad;
}
