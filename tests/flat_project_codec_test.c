/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define main hostsim_main
#include "hostsim.c"
#undef main
#define PROJ_HOST 1
#include "../firmware/src/project.c"
#include "../firmware/src/project_refs.c"
#include "../firmware/src/project_ref_settings.c"
#include "../firmware/src/flat_project_codec.c"
static project_t src,dst;
static fpc_meta_t meta,decoded;
static uint8_t r[FPC_MAX],other[FPC_MAX];
static int ck(const char *s,int ok){printf("FPC %-64s %s\n",s,ok?"PASS":"FAIL");return !ok;}
static int equal_sound(void)
{
    for(uint32_t k=0;k<NTRK;k++)
        if(src.t[k].engine!=dst.t[k].engine||src.t[k].preset!=dst.t[k].preset||
           memcmp(src.t[k].p,dst.t[k].p,sizeof src.t[k].p)||
           (src.t[k].engine==ENGI_FM6 && memcmp(src.fm6[k],dst.fm6[k],FM6_PACKED)))return 0;
    return !memcmp(&meta,&decoded,sizeof meta);
}
static void fixture(void)
{
    memset(&src,0,sizeof src);memset(&meta,0,sizeof meta);
    meta.slot=26;memcpy(meta.name,"LIVE SET",8);
    for(uint32_t i=0;i<G_COUNT;i++)src.g[i]=GP[i].def;
    src.sel=5;src.cm_count=32;src.eq_on=1;src.eq_gain[0]=-15;src.eq_gain[2]=15;
    src.rsv=0x85;src.performance=0xc065;
    for(uint32_t j=0;j<32;j++)for(uint32_t i=0;i<CM_ROW_SIZE;i++)src.cm_rows[j][i]=(uint8_t)(j+i);
    for(uint32_t k=0;k<NTRK;k++){
        meta.source[k]=k==5?255:45;
        memcpy(meta.track_name[k],"THALES",6);
        src.t[k].engine=ENGI_FM6;src.t[k].preset=(uint8_t)k;
        for(uint32_t i=0;i<P_COUNT;i++)src.t[k].p[i]=param_desc_of(ENGI_FM6,i)->def;
        src.t[k].p[P_ATK]=(int16_t)(k*20u);
        src.rx[k]=(uint8_t)(k+1);src.transpose[k]=(int8_t)(k*5);
        src.fine[k]=(int8_t)(k-3);src.fixed_vel[k]=(uint8_t)(80+k);
        src.zone[k][Z_NOTE_MAX]=src.zone[k][Z_VEL_MAX]=127;
        memset(src.lyr[k],'A'+k,LYR_LEN-1u);
        uint8_t v[FP_SIZE+1u];
        fm6_unpack(FM6_INIT,v);v[FP_ALG]=(uint8_t)k;v[FP_NAME]='A'+k;fm6_pack(v,src.fm6[k]);
    }
}
static void checksum(uint8_t *b,uint32_t n){mpr_u32(b+28,fpc_crc(b,n));}
#ifndef FLAT_PROJECT_IO_FIXTURE
int main(void)
{
    int bad=0,ok=1;
    fixture();
    uint32_t n=fpc_encode(&src,&meta,r,sizeof r);
    bad+=ck("six FM6 tracks, 32 macros, full lyrics and performance fit",n>0&&n<=FPC_MAX);
    if(!n)return 1;
    bad+=ck("roundtrip preserves every track, independent of shared preset ID",fpc_decode(r,n,&dst,&decoded)&&equal_sound());
    bad+=ck("project settings preserved",!memcmp(src.g,dst.g,sizeof src.g)&&
        !memcmp(src.lyr,dst.lyr,sizeof src.lyr)&&!memcmp(src.cm_rows,dst.cm_rows,sizeof src.cm_rows)&&
        !memcmp(src.fixed_vel,dst.fixed_vel,NTRK)&&src.rsv==dst.rsv&&src.performance==dst.performance);
    uint32_t old_performance=src.performance;
    src.performance|=(1u<<16)|(2u<<22);
    uint32_t ext=fpc_encode(&src,&meta,other,sizeof other);
    bad+=ck("v6 quarter mask and fallback policy survive snapshot",ext==n+1u &&
        fpc_decode(other,ext,&dst,&decoded) && src.performance==dst.performance);
    src.performance|=1u<<22;
    bad+=ck("invalid fallback policy rejected",!fpc_encode(&src,&meta,other,sizeof other));
    src.performance=old_performance|(1u<<17);
    bad+=ck("quarter mask without reduced-rate bit rejected",!fpc_encode(&src,&meta,other,sizeof other));
    src.performance=old_performance;
    /* Same source slot can have different project copies; no preset read. */
    src.t[0].p[P_ATK]=127;meta.slot=2;
    uint32_t m=fpc_encode(&src,&meta,other,sizeof other);
    bad+=ck("second project's modified sound does not alter first record",m&&fpc_decode(other,m,&dst,&decoded)&&
        dst.t[0].p[P_ATK]==127&&fpc_decode(r,n,&dst,&decoded)&&dst.t[0].p[P_ATK]==0&&decoded.slot==26);
    bad+=ck("truncation and bit corruption rejected",!fpc_decode(r,n-1,&dst,&decoded));
    r[80]^=1;bad+=ck("payload CRC protects sound bytes",!fpc_decode(r,n,&dst,&decoded));r[80]^=1;
    memcpy(other,r,n);other[FPC_HEAD]=255;checksum(other,n);
    bad+=ck("bad engine rejected even with valid CRC",!fpc_decode(other,n,&dst,&decoded));
    memcpy(other,r,n);other[FPC_HEAD+14+P_ATK]=255;checksum(other,n);
    bad+=ck("out-of-range encoded value rejected",!fpc_decode(other,n,&dst,&decoded));
    memcpy(other,r,n);other[FPC_HEAD+14+P_LEVEL]^=1;checksum(other,n);
    bad+=ck("inconsistent project/track fields rejected",!fpc_decode(other,n,&dst,&decoded));
    memcpy(other,r,n);other[FPC_HEAD+FPC_SOUND_BYTES]=255;checksum(other,n);
    /* Invalid packed FM field: first seven bits are an EG rate (max 99). */
    bad+=ck("invalid FM patch rejected even with valid CRC",!fpc_decode(other,n,&dst,&decoded));
    fixture();
    /* Prove the single-byte parameter encoding covers every currently
     * supported synth parameter at its real descriptor limits. */
    for(uint32_t e=0;e<NENGINES;e++)if(fpc_engine_ok(e)){
        for(uint32_t edge=0;edge<2;edge++){
            for(uint32_t k=0;k<NTRK;k++){
                src.t[k].engine=(uint8_t)e;
                for(uint32_t i=0;i<P_COUNT;i++){
                    const param_desc_t *d=param_desc_of(e,i);
                    if(d->min<-64||d->max>127){printf("range engine=%u param=%u %d..%d\n",e,i,d->min,d->max);ok=0;}
                    src.t[k].p[i]=edge?d->max:d->min;
                }
            }
            m=fpc_encode(&src,&meta,other,sizeof other);
            if(!m||!fpc_decode(other,m,&dst,&decoded)||!equal_sound())ok=0;
        }
    }
    bad+=ck("all synth engines at both parameter range limits roundtrip",ok);
    printf("FPC %s: full fixture %u bytes; hard maximum %u / 3840 bytes\n",bad?"FAIL":"PASS",n,FPC_MAX);
    return !!bad;
}

#endif
