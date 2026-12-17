/* SPDX-License-Identifier: GPL-3.0-only
 * Flat project payload, independent of shared preset data.
 * Included after project_t, project_refs.c and project_ref_settings.c.
 * Stage 2 codec only: no device flash/UI integration yet.
 * Preset IDs and names are provenance, never a load dependency.
 * Fixed 192-byte sound area + 112-byte FM6 voice per track; the existing
 * complete project settings codec supplies routing, macros, lyrics, etc.
 */
enum { FPC_TRACK_BYTES=304, FPC_SOUND_BYTES=192, FPC_FM_BYTES=112,
       FPC_HEAD=32, FPC_SETTINGS_OFF=FPC_HEAD+NTRK*FPC_TRACK_BYTES,
       FPC_MAX=FPC_SETTINGS_OFF+MPR_MAX_SETTINGS };
#define FPC_MAGIC 0x31435046u /* FPC1 */
#define FPC_VERSION 1u
_Static_assert(NTRK==6 && MPR_NAME==12 && FM6_PACKED==128,"project codec geometry");
_Static_assert(P_COUNT+14<=FPC_SOUND_BYTES,"one byte per track parameter");
_Static_assert(FPC_MAX<=3840,"complete six-track snapshot fits a sector");
typedef struct {
    uint8_t slot,source[NTRK],name[MPR_NAME],track_name[NTRK][MPR_NAME];
} fpc_meta_t;
/* Names and slot identities are optional provenance. An unassigned source
 * (255) still owns a complete sound and need not be muted. */
static int fpc_meta_ok(const fpc_meta_t *m)
{
    if(m->slot>=27u || !mpr_name_valid(m->name))return 0;
    for(uint32_t k=0;k<NTRK;k++)
        if((m->source[k]>=128u && m->source[k]!=255u) ||
           !mpr_name_valid(m->track_name[k]))return 0;
    return 1;
}
static uint32_t fpc_crc(const uint8_t *r,uint32_t n)
{
    return ~mpr_crc_add(mpr_crc_add(0xFFFFFFFFu,r,28u),r+FPC_HEAD,n-FPC_HEAD);
}
/* Canonical 7-bit packing, identical to the existing preset voice codec.
 * Keep independent here so the pure host codec needs no flash driver. */
static void fpc_pack_fm(const uint8_t *src,uint8_t *dst)
{
    uint32_t a=0,bits=0,j=0;
    for(uint32_t i=0;i<FM6_PACKED;i++){
        a|=(uint32_t)src[i]<<bits;bits+=7;
        if(bits>=8){dst[j++]=(uint8_t)a;a>>=8;bits-=8;}
    }
}
static void fpc_unpack_fm(const uint8_t *src,uint8_t *dst)
{
    uint32_t a=0,bits=0,j=0;
    for(uint32_t i=0;i<FM6_PACKED;i++){
        if(bits<7){a|=(uint32_t)src[j++]<<bits;bits+=8;}
        dst[i]=(uint8_t)(a&127u);a>>=7;bits-=7;
    }
}
static int fpc_fm_valid(const uint8_t *pk)
{
    uint8_t v[FP_SIZE+1u],canonical[FM6_PACKED];
    fm6_unpack(pk,v);fm6_pack(v,canonical);
    return !memcmp(pk,canonical,sizeof canonical);
}
/* The synth-only project format never stores drum-engine snapshots.
 * No implicit engine conversion, clamping or parameter truncation. */
static int fpc_engine_ok(uint32_t e)
{
    return e<NENGINES && !eng_gone(e) &&
        e!=ENGI_DRUM && e!=ENGI_DRUMLAB && e!=ENGI_DRUMAC && e!=ENGI_DRUMIND;
}
static uint32_t fpc_encode(const project_t *p,const fpc_meta_t *m,uint8_t *out,uint32_t cap)
{
    if(!p||!m||!out||cap<FPC_MAX||!fpc_meta_ok(m))return 0;
    memset(out,0,FPC_MAX);
    for(uint32_t k=0;k<NTRK;k++){
        uint8_t *d=out+FPC_HEAD+k*FPC_TRACK_BYTES;
        uint32_t e=p->t[k].engine;
        if(!fpc_engine_ok(e))return 0;
        d[0]=(uint8_t)e;d[1]=p->t[k].preset;
        memcpy(d+2,m->track_name[k],MPR_NAME);
        for(uint32_t i=0;i<P_COUNT;i++){
            int32_t v=p->t[k].p[i];
            if(v<-64 || v>127)return 0;
            d[14+i]=(uint8_t)(v+64);
        }
        if(e==ENGI_FM6){
            if(!fpc_fm_valid(p->fm6[k]))return 0;
            fpc_pack_fm(p->fm6[k],d+FPC_SOUND_BYTES);
        }
    }
    uint32_t n=mpr_project_settings_encode(p,out+FPC_SETTINGS_OFF,MPR_MAX_SETTINGS);
    if(!n)return 0;
    mpr_u32(out,FPC_MAGIC);out[4]=FPC_VERSION;out[5]=m->slot;
    out[6]=(uint8_t)n;out[7]=(uint8_t)(n>>8);
    memcpy(out+8,m->source,NTRK);memcpy(out+14,m->name,MPR_NAME);
    out[26]=P_COUNT;out[27]=NTRK;
    n+=FPC_SETTINGS_OFF;
    mpr_u32(out+28,fpc_crc(out,n));
    return n;
}
/* Decode into caller-owned scratch, never directly into sounding tracks.
 * On failure discard BOTH output objects. No live state is changed here. */
static int fpc_decode(const uint8_t *r,uint32_t n,project_t *p,fpc_meta_t *m)
{
    if(!r||!p||!m||n<FPC_SETTINGS_OFF+4u||n>FPC_MAX||
       mpr_get32(r)!=FPC_MAGIC||r[4]!=FPC_VERSION||
       r[26]!=P_COUNT||r[27]!=NTRK||mpr_get32(r+28)!=fpc_crc(r,n))return 0;
    uint32_t settings=(uint32_t)r[6]|((uint32_t)r[7]<<8);
    if(settings!=n-FPC_SETTINGS_OFF)return 0;
    memset(p,0,sizeof *p);memset(m,0,sizeof *m);
    m->slot=r[5];memcpy(m->source,r+8,NTRK);memcpy(m->name,r+14,MPR_NAME);
    if(!mpr_project_settings_decode(p,r+FPC_SETTINGS_OFF,settings))return 0;
    for(uint32_t k=0;k<NTRK;k++){
        const uint8_t *d=r+FPC_HEAD+k*FPC_TRACK_BYTES;
        uint32_t e=d[0];
        if(!fpc_engine_ok(e))return 0;
        p->t[k].engine=(uint8_t)e;p->t[k].preset=d[1];
        memcpy(m->track_name[k],d+2,MPR_NAME);
        for(uint32_t i=0;i<P_COUNT;i++){
            int32_t v=(int32_t)d[14+i]-64;
            if(v>127 || (mpr_is_project_param(i)&&v!=p->t[k].p[i]))return 0;
            p->t[k].p[i]=(int16_t)v;
        }
        for(uint32_t i=14+P_COUNT;i<FPC_SOUND_BYTES;i++)if(d[i])return 0;
        if(e==ENGI_FM6){
            fpc_unpack_fm(d+FPC_SOUND_BYTES,p->fm6[k]);
            if(!fpc_fm_valid(p->fm6[k]))return 0;
        }else for(uint32_t i=FPC_SOUND_BYTES;i<FPC_TRACK_BYTES;i++)if(d[i])return 0;
    }
    return fpc_meta_ok(m);
}
