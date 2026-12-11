/* SPDX-License-Identifier: GPL-3.0-only
 * Experimental exact cache and shared filter smoke/guard tests.
 * Host tests validate behavior, not target cycle savings. */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <stdio.h>
static int failures;
#define CHECK(x) do {if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);failures++;}}while(0)
static void caches(void)
{
    for(uint32_t core=0;core<2;core++){
        mc_host_cpu=(uint8_t)core;
        for(uint32_t pass=0;pass<3;pass++){
            for(uint32_t w=0;w<8;w++)for(uint32_t d=0;d<=56000;d+=7000){
                pd_t a={0},b={0};
                pd_setup(&a,w,d);pd_setup_cached(&b,w,d);
                for(uint32_t ph=0;ph<65536;ph+=127)
                    CHECK(pd_wave(&a,ph)==pd_wave(&b,ph));
                pd_setup_cached(&b,w,d);
                CHECK(pd_wave(&a,12345)==pd_wave(&b,12345));
            }
            for(int32_t cut=-128;cut<=33000;cut+=191)for(int32_t res=0;res<=127;res+=31){
                tsvf_t a,b;
                tsvf_coef(&a,cut,res);tsvf_coef_cached(&b,cut,res);
                CHECK(a.a1==b.a1&&a.a2==b.a2&&a.a3==b.a3);
                tsvf_coef_cached(&b,cut,res);
                CHECK(a.a1==b.a1&&a.a2==b.a2&&a.a3==b.a3);
            }
        }
    }
    mc_host_cpu=0;
}
static void shared(uint32_t eng,uint32_t patch)
{
    memset(trk,0,sizeof trk);memset(&song,0,sizeof song);
    memset(render_shared_request,0,sizeof render_shared_request);
    memset(render_shared_ic,0,sizeof render_shared_ic);
    host_tracks_init();host_preset(&trk[0],eng,patch);
    track_t *t=&trk[0];
    t->p[P_VOICE]=V_POLY;t->p[P_ATK]=0;t->p[P_SUS]=127;
    t->p[P_AMODE]=0;t->p[P_HVEL]=0;t->p[P_MUTE]=0;
    t->p[P_E4]=90;t->p[P_E5]=32;t->p[P_FTYPE]=FT_LP;
    sys_load=LOAD_FULL;gov_cap=24;gov_lite=load_tight=0;mc_off=0;mc_host_v12=1;
    CHECK(render_shared_set(0,1));CHECK(render_shared(t));
    for(uint32_t i=0;i<4;i++)trk_note_on(t,48+5*i,100);
    CHECK(!render_shared_set(0,0));
    int64_t energy=0;
    for(uint32_t block=0;block<100;block++){
        int32_t out[CTL];track_render(t,out,CTL);
        if(block==40){t->p[P_E4]=62;t->p[P_E5]=80;}
        for(uint32_t i=0;i<CTL;i++){CHECK(out[i]>=-576000&&out[i]<=576000);energy+=(int64_t)out[i]*out[i];}
    }
    CHECK(energy>0);CHECK(voices_busy()==4);
    /* Explicitly release/reset fixture slots to avoid assuming preset
     * release times. Mode cannot change while any tail remains active. */
    for(uint32_t i=0;i<4;i++)trk_note_off(t,48+5*i);
    for(uint32_t i=0;i<NVOICE;i++)t->v[i].active=0;
    CHECK(render_shared_set(0,0));CHECK(!render_shared(t));
    CHECK(!render_shared_ic[0][0]&&!render_shared_ic[0][1]);
}
int main(void)
{
    caches();
    shared(ENGI_ANALOG,0);shared(ENGI_ANALOG,1);shared(ENGI_ATMOS,0);
    host_preset(&trk[0],ENGI_FM6,0);CHECK(!render_shared_set(0,1));
    printf("render experiment: %d failures\n",failures);
    return failures?1:0;
}
