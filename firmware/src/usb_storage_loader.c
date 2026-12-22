/* SPDX-License-Identifier: GPL-3.0-only
 * Mass storage backup modal, adapted from MASHINA DRUM SAMPLER.
 * USB device and host modes share a single SIE. Device polling remains
 * disabled until explicit exit. Existing audio guard/flash writers are
 * used with local/external musical input muted throughout the modal.
 */
static void usb_backup_ble_tick(void){
#if defined(MASHINA_BLE_EXPERIMENT) && MASHINA_BLE_EXPERIMENT
    static uint32_t last;
    if(!usb_backup_active||!mb.started||!mb.on)return;
    if(fm1_ms-last<20u)return;
    last=fm1_ms;
    mb_lock();mb_peer_poll(0);mb_peer_poll(1);mashina_proto_select(0);mb_unlock();
#endif
}
#include "usb_storage_host.h"
#include "usb_storage_fat.h"
#include "usb_storage_write.h"
enum { DBG_USB_MENU=0x60, DBG_USB_NAME=0x61, DBG_USB_CAPTURE=0x62,
       DBG_USB_WRITE=0x63, DBG_USB_VERIFY=0x64, DBG_USB_PUBLISH=0x65,
       DBG_USB_DRY=0x66, DBG_USB_RESTORE=0x67, DBG_USB_EXIT=0x68,
       DBG_USB_MOUNT=0x69, DBG_USB_QUIET=0x6A };
static uint8_t usb_backup_mounted;
static char usb_backup_notice[29];
static int usb_backup_read(void *ctx,uint32_t lba){
    (void)ctx;
    int rc=us_read(lba);
    if(rc)usb_backup_mounted=0;
    usb_backup_ble_tick();
    return rc;
}
static int usb_backup_write(void *ctx,uint32_t lba){
    (void)ctx;int rc=us_write(lba);if(rc)usb_backup_mounted=0;
    usb_backup_ble_tick();return rc;
}
static int usb_backup_flush(void *ctx){
    (void)ctx;int rc=us_flush();if(rc)usb_backup_mounted=0;
    usb_backup_ble_tick();return rc;
}
static int usb_backup_file(void *ctx,uint32_t off,uint8_t *dst,uint32_t n){
    return sf_file((sqfat_file_t *)ctx,off,dst,n);
}
static uint32_t usb_backup_keys(void){
    usb_backup_ble_tick();fm1_wdt_feed();fm1_delay_ms(10);return fm1_in.buttons;
}
static void usb_backup_release(void){while(usb_backup_keys()){}}
static void usb_backup_show(const char *title,const char *line){
    scr_wake_now();lcd_fill(0,0,240,240,T_BG);
    us_line(0,title,T_VALUE);if(line)us_line(3,line,T_TEXT);
}
static void usb_backup_set_notice(const char *msg){
    str_cpy(usb_backup_notice,msg,sizeof usb_backup_notice);ui.force=1;
}
static void usb_backup_page_draw(void){
    if(!ui.force)return;
    usb_backup_show("USB STORAGE",usb_backup_host?"USB HOST MODE":"USB DEVICE MODE");
    us_line(1,"GLO / SYSTEM",T_TEXT);
    us_line(5,"POWERED USB OTG",T_TEXT);
    us_line(7,"OCT+ LOAD / SAVE",T_VALUE);
    if(usb_backup_host)us_line(8,"OCT- EXIT HOST",T_TEXT);
    if(usb_backup_notice[0])us_line(10,usb_backup_notice,T_VALUE);
    ui.force=0;
}
static void usb_backup_finish(const char *msg){
    if(!usb_backup_mounted)fm1_usb_host_off();
    usb_backup_set_notice(msg);
    usb_backup_release();
}
static void usb_backup_progress(void *ctx,uint32_t i,int write){
    (void)ctx;mpr_stage(write?DBG_USB_RESTORE:DBG_USB_DRY);fm1_wdt_feed();usb_backup_ble_tick();
    if(i==0||i==MFB_USERS||i==MFB_SETTINGS||i==MFB_LIVE){
        usb_backup_show(write?"RESTORING BACKUP":"CHECKING BACKUP",
            i<MFB_USERS?"USER PRESETS":i<MFB_SETTINGS?"27 PROJECTS":i==MFB_SETTINGS?"GLOBAL SETTINGS":"LIVE PERFORMANCE");
        us_line(6,"DO NOT UNPLUG",T_TEXT);
    }
}
/* Reuse the normal NAME keyboard and drawing, with an eight-character
 * limit. No generic NAME confirmation can write a project in this modal. */
static int usb_backup_name(char *name,uint32_t up,uint32_t down){
    uint32_t grid=song.grid,k;
    usb_backup_release();enc_drop();fm1_input_note_edges();
    mpr_stage(DBG_USB_NAME);name_open(NK_USB_SAVE,0);
    for(;;){
        k=usb_backup_keys();name_input(fm1_input_note_edges(),0);name_draw();ui_leds();
        if(k==down)break;
        if(k!=up)continue;
        nm_commit();
        uint8_t shortname[11];
        const char *s=nm.len?nm.s:"BACK";
        if(!sf_short_name(s,shortname)){str_cpy(name,s,9);break;}
        ui_message("A-Z 0-9 _ - ONLY");usb_backup_release();
    }
    mpr_stage(DBG_USB_NAME);name_close();song.grid=grid;usb_backup_release();
    return k==up?0:-1;
}
static void usb_backup_save(sqfat_t *fat,uint32_t folder,uint32_t up,uint32_t down){
    uint8_t header[MFB_HEADER];sf_save_t save;char name[9];
    if(usb_backup_name(name,up,down)){usb_backup_finish("CANCELLED");return;}
    mpr_stage(DBG_USB_CAPTURE);usb_backup_show("PREPARING BACKUP","DO NOT UNPLUG");
    if(mfb_prepare(header)){usb_backup_finish("INVALID SOURCE DATA");return;}
    fat->write=usb_backup_write;fat->flush=usb_backup_flush;
    if(sf_save_begin(&save,fat,folder,mfb_u32(header+8),name)){usb_backup_finish("NO SPACE / STICK ERROR");return;}
    mpr_stage(DBG_USB_WRITE);usb_backup_show("WRITING BACKUP","DO NOT UNPLUG");
    if(mfb_emit(header,sf_save_stream,&save)||sf_sync(fat)){usb_backup_finish("SAVE FAILED / NOT SAVED");return;}
    mpr_stage(DBG_USB_VERIFY);usb_backup_show("VERIFYING BACKUP","DO NOT UNPLUG");
    if(mfb_verify(header,sf_save_read,&save)){usb_backup_finish("VERIFY FAILED / NOT SAVED");return;}
    mpr_stage(DBG_USB_PUBLISH);fm1_wdt_feed();
    if(sf_save_publish(&save)){usb_backup_finish("SAVE FAILED / CHECK USB");return;}
    char msg[23];str_cpy(msg,name,sizeof msg);str_cpy(msg+str_len(msg),".MFB SAVED",11);usb_backup_finish(msg);
}
static void usb_backup_browse(void){
    uint32_t up=1u<<panel.btn[B_OCTUP],down=1u<<panel.btn[B_OCTDN];
    mpr_stage(DBG_USB_MENU);int save=0,old_action=-1;
    usb_backup_release();
    for(;;){
        if(save!=old_action){
            usb_backup_show("USB STORAGE",0);
            us_line(3,"LOAD BACKUP",save?T_TEXT:T_VALUE);
            us_line(4,"SAVE BACKUP",save?T_VALUE:T_TEXT);
            us_line(7,"PRESET / OCT+ SELECT",T_TEXT);us_line(9,"OCT- CANCEL",T_TEXT);old_action=save;
        }
        uint32_t k=usb_backup_keys();int32_t d=panel_enc(EN_PRESET);
        if(d)save=clamp(save+d,0,1);
        if(k==down){usb_backup_finish("CANCELLED");return;}if(k==up)break;
    }
    mpr_stage(DBG_USB_MOUNT);usb_backup_show("USB STORAGE","CONNECT POWERED STICK");
    usb_backup_release();
    int mounted=-1;
    if(usb_backup_mounted){
        static const uint8_t tur[6]={0};
        us_lba=~0u;
        if((sie_rd(US_DEVCTL)&0x40u)&&!us_scsi(tur,6,0,0))mounted=0;
        else usb_backup_mounted=0;
    }
    for(uint32_t attempt=0;mounted&&attempt<3;attempt++){
        mounted=us_mount();
        if(!mounted)break;
        fm1_usb_host_off();us_wait_ms(250);
    }
    if(mounted){usb_backup_finish(us_err);return;}
    usb_backup_mounted=1;
    sqfat_t fat={us_blocks,0,0,0,0,0,0,us_sec,usb_backup_read,0};
    if(sf_mount(&fat)){usb_backup_finish("FAT32 REQUIRED");return;}
    uint32_t folder=0,count=0,sel=0,old=~0u,prior=0;
    sqfat_named_t *named=(sqfat_named_t *)ED_BK_RAW;
    int rc=sf_named_folder(&fat,&folder);
    if(rc||!folder){usb_backup_finish(rc?"DIRECTORY ERROR":"NO MASHINA FOLDER");return;}
    if(save){usb_backup_save(&fat,folder,up,down);return;}
    rc=sf_named_dir(&fat,folder,named,sizeof ED_BK_RAW/sizeof *named,&count);
    if(rc||!count){usb_backup_finish(rc==-3?"TOO MANY BACKUPS":rc?"DIRECTORY ERROR":"NO MFB BACKUPS");return;}
    for(;;){
        if(old!=sel){
            usb_backup_show("USB STORAGE",0);
            uint32_t first=(sel/7u)*7u;
            for(uint32_t i=first;i<count&&i<first+7u;i++)us_line(2+i-first,named[i].name,i==sel?T_VALUE:T_TEXT);
            us_line(9,"PRESET / OCT+ LOAD",T_TEXT);us_line(10,"OCT- CANCEL",T_TEXT);old=sel;
        }
        uint32_t k=usb_backup_keys(),press=k&~prior;prior=k;
        int32_t delta=panel_enc(EN_PRESET);if(delta)sel=clamp((int32_t)sel+delta,0,(int32_t)count-1);
        if(press&down){usb_backup_finish("CANCELLED");return;}
        if(press&up)break;
    }
    uint32_t file=named[sel].cluster,size=named[sel].size;
    sqfat_file_t v={&fat,file,file,0,size};
    usb_backup_release();
    usb_backup_show("RESTORE FULL BACKUP",0);
    us_line(2,"REPLACE ALL 27 PROJECTS",T_TEXT);
    us_line(3,"32 USER SLOTS + SETTINGS",T_TEXT);
    us_line(4,"AND LIVE PERFORMANCE",T_TEXT);
    us_line(6,"OCT+ CONFIRM",T_VALUE);us_line(8,"OCT- CANCEL",T_TEXT);
    uint32_t k;do{k=usb_backup_keys();}while(k!=up&&k!=down);
    usb_backup_release();
    if(k==down){usb_backup_finish("CANCELLED");return;}
    usb_backup_show("CHECKING BACKUP","DO NOT UNPLUG");
    rc=mashina_full_restore(usb_backup_file,&v,size,usb_backup_progress,0);
    usb_backup_finish(rc==MFB_OK?"BACKUP VERIFIED":rc==MFB_INVALID?"INVALID BACKUP":
        rc==MFB_READ_ERROR?"READ ERROR / NO WRITE":rc==MFB_LOCKED?"STORAGE LOCKED":"RESTORE FAILED / RETRY");
}
/* Executed outside UI/draw and all interrupts. Use the existing BLE
 * startup modal's audio silence/held-key discard behavior (no reboot). */
static void usb_backup_service(void){
    uint32_t request=usb_backup_request;
    if(!request)return;
    usb_backup_request=0;
    if(request==2u){
        if(!usb_backup_host)return;
        usb_backup_active=1;mb_start_phase=1;panic_all_req=1;
        usb_backup_mounted=0;fm1_usb_host_off();
        usb_backup_show("USB STORAGE","UNPLUG USB ADAPTER");
        us_line(7,"OCT- CONTINUE",T_VALUE);
        usb_backup_release();
        while(usb_backup_keys()!=(1u<<panel.btn[B_OCTDN])){}
        usb_backup_release();
        uint32_t f=irq_save();
        usb_backup_host=0;usb.detached=0;usb.replug=1;
        mi_r=mi_w;kb_prev=fm1_in.notes;usb_backup_active=0;mb_start_phase=0;
        irq_restore(f);
        fm1_input_edges(0);fm1_input_note_edges();enc_drop();
        usb_backup_set_notice("USB DEVICE MODE");return;
    }
    if(!flash_ok||!fps_dir.ready||!clean_layout_normal_writes||mpr_busy||transport_busy()){
        usb_backup_set_notice("STORAGE LOCKED");return;
    }
    if(usb.config&&!usb.suspended){usb_backup_set_notice("DISCONNECT COMPUTER");return;}
    if(usb.ota_req||usb.uboot_req||bootguard.failed){usb_backup_set_notice("STORAGE LOCKED");return;}
    if(fm1_in.notes){usb_backup_set_notice("RELEASE ALL KEYS");return;}
    mpr_stage(DBG_USB_QUIET);uint32_t f=irq_save();
    usb_backup_active=1;mb_start_phase=1;panic_all_req=1;
    irq_restore(f);
    uint32_t at=fm1_ticks();
    while(panic_all_req||mi_r!=mi_w){
        if(fm1_ticks()-at>1000u*1000u*FM1_TICKS_PER_US){
            f=irq_save();usb_backup_active=0;mb_start_phase=0;irq_restore(f);
            usb_backup_set_notice("AUDIO NOT QUIET");return;
        }
        usb_backup_ble_tick();fm1_wdt_feed();fm1_delay_ms(2);
    }
    if(!usb_backup_host){
        f=irq_save();usb_backup_host=1;usb_detach();usb.config=0;usb.replug=0;
        mo_r=mo_w;usb.sx_on=usb.rx_pend=0;
        so_r=so_w;sx_collect=sx_ready=0;
#if FELUCCA_UAC
        uac_stream(0);
#if defined(UAC_UIN)
        uin_stream(0);
#endif
#endif
        irq_restore(f);
    }
    /* Retire browser transactions before the directory borrows the wire buffer. */
    ed_bk_put=ed_bk_valid=ed_flat_list_valid=ed_flat_state_valid=0;proj_wire_gen++;
    usb_backup_browse();
    mpr_stage(DBG_USB_EXIT);
    /* No key or MIDI held through the restore may retrigger on exit. */
    usb_backup_release();
    fm1_input_edges(0);fm1_input_note_edges();enc_drop();
    f=irq_save();mi_r=mi_w;kb_prev=fm1_in.notes;
    usb_backup_active=0;mb_start_phase=0;irq_restore(f);
    autosave_hold();ui.force=1;
}
