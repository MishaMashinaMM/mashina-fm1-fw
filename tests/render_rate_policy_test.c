/* SPDX-License-Identifier: GPL-3.0-only
 * Native DSP regression: rate policy limits, actual-rate weighting and
 * genuine 8-sample engine blocks at 11K. Not a device cycle benchmark. */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <assert.h>

static void clean(void){
    memset(trk,0,sizeof trk);memset(&song,0,sizeof song);
    memset(render_half_request,0,sizeof render_half_request);
    memset(fmt_half_flags,0,sizeof fmt_half_flags);
    memset(fmt_half_last,0,sizeof fmt_half_last);
    host_tracks_init();sys_load=LOAD_FULL;gov_cap=24;gov_lite=load_tight=0;
    mc_off=0;mc_host_v12=1;
}
static void policy(void){
    clean();track_t *t=&trk[0];host_preset(t,ENGI_ANALOG,0);
    t->p[P_E0]=0;t->p[P_E1]=0;t->p[P_E2]=64;t->p[P_E7]=0;
    t->p[P_MORPH]=t->p[P_FTYPE]=0;t->mo_cur=t->mo_prev=0;
    assert(render_half_set(0,RATE_11K));
    for(uint32_t mode=RATE_FB_OFF;mode<=RATE_FB_FULL;mode++){
        render_rate_fallback=(uint8_t)mode;
        for(uint32_t pitch=0;pitch<3;pitch++){
            voice_t *v=&t->v[0];memset(v,0,sizeof *v);
            v->pitch16=v->pitch_cur=60*16;v->note=60;
            ENGINES[t->engine]->note_on(t,v);v->active=1;
            vmod_t m={0};m.pitch16=60*16;
            m.inc=pitch==0?HALF_INC_MAX/4u:pitch==1?HALF_INC_MAX*3ull/4u:HALF_INC_MAX+100u;
            m.amp0=m.amp1=18000;m.shape=64<<8;
            int32_t out[CTL]={0};
            uint32_t expected=mode==RATE_FB_OFF || !pitch?RATE_11K:
                mode==RATE_FB_FULL && pitch==2?RATE_FULL:RATE_22K;
            ENGINES[t->engine]->render(t,v,out,CTL,&m);
            assert(render_actual_rate(t,v)==expected);
            assert(v->ph[0]==m.inc*CTL);
            uint32_t base=voice_weight(t),weight=voice_actual_weight(t,v);
            assert(weight==(expected==RATE_FULL?base:expected==RATE_22K?base-1:base-2));
            assert(voice_work(0).live==weight && mc_cost(t)==1u+weight);
            assert(render_half_request[0]==RATE_11K);
        }
    }
    t->v[0].active=0;assert(render_half_set(0,RATE_22K));
    render_rate_fallback=RATE_FB_OFF;assert(render_guarded_stride(t,HALF_INC_MAX+1u)==2);
    render_rate_fallback=RATE_FB_22K;assert(render_guarded_stride(t,HALF_INC_MAX+1u)==2);
    render_rate_fallback=RATE_FB_FULL;assert(render_guarded_stride(t,HALF_INC_MAX+1u)==1);
    t->v[0].active=1;assert(!render_half_set(0,RATE_11K));t->v[0].active=0;
}
/* A falling signed gain must never become an unsigned logical shift.
 * With a stationary quarter-cycle oscillator and a step divisible by CTL,
 * the reduced-rate gain ramp must match the corresponding FULL samples. */
static void fm6_gain_ramps(void){
    for(uint32_t stride=2;stride<=4;stride*=2){
        for(uint32_t falling=0;falling<2;falling++){
            int32_t g1=falling?16384:4096,g2=falling?4096:16384;
            for(uint32_t add=0;add<2;add++){
                int32_t full[CTL],reduced[CTL],in[CTL]={0};
                for(uint32_t i=0;i<CTL;i++)full[i]=reduced[i]=123;
                fm6_op_run(full,in,1<<22,0,g1,g2,add);
                fm6_op_run_half(reduced,in,1<<22,0,g1,g2,add,stride);
                for(uint32_t i=0;i<CTL/stride;i++)
                    assert(reduced[i]==full[(i+1)*stride-1]);
                int32_t fb1[2]={0},fb2[2]={0};
                for(uint32_t i=0;i<CTL;i++)full[i]=reduced[i]=123;
                fm6_op_fb(full,1<<22,0,g1,g2,fb1,15,add);
                fm6_op_fb_half(reduced,1<<22,0,g1,g2,fb2,15,add,stride);
                for(uint32_t i=0;i<CTL/stride;i++)
                    assert(reduced[i]==full[(i+1)*stride-1]);
            }
        }
    }
}
static void fixtures(void){
    const uint32_t engines[]={ENGI_ANALOG,ENGI_ATMOS,ENGI_INDUSTRIAL,ENGI_BRASS,
        ENGI_PHASE,ENGI_VOICE,ENGI_FM6,ENGI_LOFI,ENGI_NOISE,ENGI_WHEEL};
    render_rate_fallback=RATE_FB_OFF;
    for(uint32_t k=0;k<sizeof engines/sizeof engines[0];k++){
        uint32_t eng=engines[k];
        for(uint32_t patch=0;patch<ENGINES[eng]->npresets;patch++){
            clean();track_t *t=&trk[0];
            if(eng==ENGI_FM6){
                memset(fm6_note,0,sizeof fm6_note);memset(fm6_pool_owner,0,sizeof fm6_pool_owner);
                memset(fm6_pool_map,0,sizeof fm6_pool_map);memset(fm6_eff,0,sizeof fm6_eff);
                memset(fm6_lfo,0,sizeof fm6_lfo);fm6_init();
            }
            host_preset(t,eng,patch);
            if(eng==ENGI_FM6){
                uint8_t v[FP_SIZE+1u];fm6_unpack(FM6_IMPORT_PATCH[patch],v);
                fm6_set_patch(0,v);fm6_adopt(0);
            }
            t->p[P_VOICE]=V_POLY;t->p[P_ATK]=0;t->p[P_SUS]=127;
            t->p[P_AMODE]=t->p[P_HVEL]=t->p[P_MUTE]=0;
            assert(render_half_set(0,RATE_11K));trk_note_on(t,48,100);
            int64_t energy=0;uint32_t blocks=0;
            for(uint32_t b=0;b<160;b++){
                int32_t out[CTL];track_render(t,out,CTL);
                for(uint32_t i=0;i<CTL;i++){
                    assert(out[i]>=-1000000 && out[i]<=1000000);energy+=(int64_t)out[i]*out[i];
                }
                if(render_half_actual(t,&t->v[0])){
                    assert(render_actual_rate(t,&t->v[0])==RATE_11K);blocks++;
                }
            }
            if(!energy||!blocks)fprintf(stderr,"silent/unused rate: %s preset %u\n",ENGINES[eng]->name,patch);
            assert(energy && blocks);
            /* Drive the actual dispatcher at an extreme pitch: even with
             * harmonics/detuning there must be no rate promotion in OFF. */
            voice_t *v=&t->v[0];vmod_t m={0};
            m.pitch16=127*16;m.inc=pitch_inc(m.pitch16);
            m.amp0=m.amp1=16000;m.shape=64<<8;
            for(uint32_t i=0;i<8;i++){
                int32_t out[CTL]={0};ENGINES[eng]->render(t,v,out,CTL,&m);
                assert(render_actual_rate(t,v)==RATE_11K);
                for(uint32_t j=0;j<CTL;j++)assert(out[j]>=-1000000 && out[j]<=1000000);
            }
        }
    }
}
int main(void){
    fm6_gain_ramps();policy();fixtures();
    clean();track_t *t=&trk[0];host_preset(t,ENGI_FM6,0);
    assert(render_half_set(0,RATE_22K));fm6_trim[0]=248;
    assert(render_half_set(0,RATE_22K));assert(fm6_trim[0]==248);
    t->v[0].active=1;assert(!render_half_set(0,RATE_FULL));assert(fm6_trim[0]==248);
    t->v[0].active=0;assert(render_half_set(0,RATE_FULL));assert(fm6_trim[0]==0);
    puts("11K rate policy: all engine fixtures and policy/weight checks passed");
    return 0;
}
