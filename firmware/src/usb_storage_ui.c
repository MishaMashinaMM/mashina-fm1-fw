/* SPDX-License-Identifier: GPL-3.0-only
 * USB backup modal drawing; shares the normal action screen and palette.
 * Each card is a small, bounded canvas; no extra framebuffer is needed.
 */
static void usb_ui_header(const char *title,const char *detail){
    scr_wake_now();
    action_screen_begin();
    cv_begin(240,34,T_RAISE);
    cv_text_on(8,CAP_IN(M,18),&AF_M,title,T_VALUE,T_RAISE);
    cv_text_on(8,18+CAP_IN(S,15),&AF_S,detail,T_TEXT,T_RAISE);
    cv_rect(0,33,240,1,T_LINE);
    cv_blit(0,0);
    lcd_sync();
}
static void usb_ui_card(uint32_t y,const char *label,int selected){
    uint16_t bg=selected?T_RAISE:T_BG;
    char fitted[32];
    const aafont_t *font=text_w(&AF_M,label)>216?&AF_S:&AF_M;
    text_fit(fitted,sizeof fitted,label,font,216);
    cv_begin(232,24,bg);
    cv_frame(0,0,232,24,selected?T_VALUE:T_RULE);
    cv_text_on(8,font==&AF_M?CAP_IN(M,24):CAP_IN(S,24),font,fitted,selected?T_VALUE:T_TEXT,bg);
    cv_blit(4,y);
    lcd_sync();
}
static void usb_ui_busy(const char *title,const char *group){
    usb_ui_header(title,"USB STORAGE");
    if(group)usb_ui_card(78,group,0);
    usb_ui_card(168,"DO NOT UNPLUG",1);
}
static void usb_ui_select_header(const char *title){
    usb_ui_header(title,"PRESETS: CHANGE SELECTION");
}
static void usb_ui_footer(const char *no,const char *yes){
    action_screen_footer(no,yes);
    lcd_sync();
}
