/* SPDX-License-Identifier: GPL-3.0-only
 * Restore complete MFB1 through the real firmware validators and A/B
 * writers using simulated NOR. No USB hardware is involved.
 */
#define MPR_LIVE_NO_MAIN 1
#define MASHINA_USB_BACKUP 1
#include "project_refs_live_test.c"
#include "../firmware/src/usb_full_restore.c"
static uint8_t file[MFB_MAX],backup[MFB_MAX];
static uint32_t size,used,fault,reading;
static void put32(uint8_t *p,uint32_t v){for(uint32_t i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static void append(uint32_t i,const void *p,uint32_t n){
    put32(file+16+i*8,n);put32(file+20+i*8,st_crc32(p,n));
    if(n)memcpy(file+used,p,n);used+=n;
}
static void header(void){
    memcpy(file,"MFB1",4);put32(file+4,1);put32(file+8,used);put32(file+12,MFB_RECORDS);
    put32(file+MFB_HEADER-4,st_crc32(file,MFB_HEADER-4));size=used;
}
static int read_file(void *ctx,uint32_t off,uint8_t *dst,uint32_t n){
    (void)ctx;
    if(!off)reading++;
    if(off>size||n>size-off||(fault&&reading==fault&&off>=MFB_HEADER))return -1;
    memcpy(dst,file+off,n);return 0;
}
static int write_file(void *ctx,const uint8_t *p,uint32_t n){
    uint32_t *off=ctx;if(n>MFB_MAX-*off)return -1;
    memcpy(file+*off,p,n);*off+=n;return 0;
}
static int restore(void){
    reading=0;usb_backup_active=1;
    int rc=mashina_full_restore(read_file,0,size,0,0);usb_backup_active=0;return rc;
}
int main(void){
    int bad=0;memset(nor,255,sizeof nor);memset(&song,0,sizeof song);
    memset(trk,0,sizeof trk);memset(up_bank,0,sizeof up_bank);
    panel_init();settings_init();host_tracks_init();midi_zone_reset();
    for(uint32_t k=0;k<NTRK;k++){
        midi_rx[k]=(uint8_t)(k+1);set_engine_of(&trk[k],ENGI_ANALOG);
        trk[k].user=0;trk[k].p[P_ATK]=(int16_t)(20+k);
    }
    song.sel=0;clean_layout_normal_writes=1;
    bad+=check("MFB test initializes owned flat storage",!clean_layout_initialize());
    TSEL->p[P_ATK]=31;render_half_request[0]=RATE_11K;render_rate_fallback=RATE_FB_22K;
    bad+=check("source project 27",!project_save_as(26,"USB SET"));
    bad+=check("source USER 1",!up_store(0,"USB SOUND"));
    TSEL->p[P_ATK]=73;render_rate_fallback=RATE_FB_OFF; // unsaved live edit
    used=MFB_HEADER;memset(file,0,sizeof file);
    uint8_t sound[LIB_ENTRY]={0};memcpy(sound,up_rec(0),sizeof(up_rec_t));append(0,sound,sizeof sound);
    for(uint32_t k=0;k<FLAT_PROJECT_COUNT;k++){
        uint32_t n=0;int rc=fpt_read(k,ED_BK_RAW,sizeof ED_BK_RAW,&n);
        bad+=check("source project read",rc==FPT_OK||rc==FPT_EMPTY);
        append(MFB_USERS+k,ED_BK_RAW,n);
    }
    master_leveler=LEVELER_LITE;
    persist_t p=persist_saved;settings_export(&p);append(MFB_SETTINGS,&p,sizeof p);
    uint32_t n=flat_live_capture_unsaved();append(MFB_LIVE,ED_BK_RAW,n);
    header();memcpy(backup,file,size);
    uint8_t generated[MFB_HEADER];uint32_t start_erases=erases,off_save=0;
    usb_backup_active=1;
    bad+=check("export captures valid header",!mfb_prepare(generated));
    bad+=check("export header matches independent reference",!memcmp(generated,backup,MFB_HEADER));
    bad+=check("export streams all records",!mfb_emit(generated,write_file,&off_save)&&off_save==size);
    bad+=check("export exactly matches Web Library record framing",!memcmp(file,backup,size));
    bad+=check("export readback verifies",!mfb_verify(generated,read_file,0));
    file[size-1]^=1;bad+=check("export readback rejects damage",mfb_verify(generated,read_file,0)!=0);
    memcpy(file,backup,size);
    TSEL->p[P_ATK]=74;off_save=0;
    bad+=check("export rejects live changes between passes",mfb_emit(generated,write_file,&off_save)!=0);
    TSEL->p[P_ATK]=73;memcpy(file,backup,size);
    bad+=check("export never erases device flash",erases==start_erases);
    usb_backup_active=0;
    master_leveler=LEVELER_OFF;TSEL->p[P_ATK]=11;bad+=check("destination has unrelated project",!project_save_as(0,"OLD"));
    bad+=check("destination has unrelated USER",!up_store(1,"OLD"));
    bad+=check("delete source project on destination",!project_clear_slot(26));
    bad+=check("delete source USER on destination",!up_put(0,0));
    uint32_t before=erases;
    file[size-1]^=1;
    bad+=check("corrupt last record causes zero writes",restore()==MFB_INVALID&&erases==before);
    memcpy(file,backup,size);fault=1;
    bad+=check("read failure in first pass causes zero writes",restore()==MFB_READ_ERROR&&erases==before);
    fault=2;
    bad+=check("second-pass first read failure is reported",restore()==MFB_WRITE_ERROR&&erases==before);
    fault=0;
    // CRC-valid bad project identity: semantic validation must catch it.
    uint32_t off=MFB_HEADER+LIB_ENTRY,idx=MFB_USERS+26;
    file[off+5]=0;put32(file+off+28,fpc_crc(file+off,mfb_u32(file+16+8*idx)));
    put32(file+20+8*idx,st_crc32(file+off,mfb_u32(file+16+8*idx)));header();
    bad+=check("CRC-valid malformed project causes zero writes",restore()==MFB_INVALID&&erases==before);
    memcpy(file,backup,size);
    bad+=check("valid MFB restores without reboot",restore()==MFB_OK);
    bad+=check("unsaved live performance and strict 11K restored",TSEL->p[P_ATK]==73&&render_half_request[0]==RATE_11K&&render_rate_fallback==RATE_FB_OFF);
    bad+=check("global leveler restored",master_leveler==LEVELER_LITE);
    bad+=check("USER bank replaces occupied and empty slots",up_used(0)&&!up_used(1));
    bad+=check("project bank clears empty and restores slot 27",!project_used(0)&&project_used(26));
    project_load(26);
    bad+=check("saved project retains its separate edit and fallback",TSEL->p[P_ATK]==31&&render_rate_fallback==RATE_FB_22K);
    /* Stress a fully occupied 27-slot device, exercising repeated scans,
     * dry validation and full replacement in the USB modal. */
    for(uint32_t k=0;k<FLAT_PROJECT_COUNT;k++){
        TSEL->p[P_ATK]=(int16_t)(k+10);
        if(project_save_as(k,"FULL SET")){bad+=check("populate every project slot",0);return !!bad;}
    }
    TSEL->p[P_ATK]=87;
    usb_backup_active=1;off_save=0;
    bad+=check("all 27 projects export",!mfb_prepare(generated)&&!mfb_emit(generated,write_file,&off_save));
    size=off_save;usb_backup_active=0;memcpy(backup,file,size);
    for(uint32_t cycle=0;cycle<3;cycle++){
        TSEL->p[P_ATK]=1;bad+=check("mutate occupied project before restore",!project_save_as(cycle,"DESTINATION"));
        bad+=check("fully occupied device restores repeatedly",restore()==MFB_OK&&TSEL->p[P_ATK]==87);
        usb_backup_active=1;off_save=0;
        bad+=check("repeat export is byte-identical after restore",!mfb_prepare(generated)&&
            !mfb_emit(generated,write_file,&off_save)&&off_save==size&&!memcmp(file,backup,size));
        usb_backup_active=0;memcpy(file,backup,size);
    }
    bad+=check("never writes beyond authorized flash",outside==0);
    return !!bad;
}
