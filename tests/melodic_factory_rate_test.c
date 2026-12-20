/* SPDX-License-Identifier: GPL-3.0-only
 * Native all-engine PCM regression using the real factory preset loader
 * (including imported common settings and FM6 patches). Fork from a clean
 * emulator boot for every case so unrelated test voices cannot leak state.
 * This is not a physical FM1 timing or hardware-audio test. */
#define MASHINA_EMU_REFS 1
#define MASHINA_EMU_LIB96 1
#define MASHINA_FLAT_PROJECTS 1
#define MASHINA_SYNTH_ONLY 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
/* Native GCC retains dormant legacy GEN code, as in flat_rate_ui_test. */
project_store_t proj_slot[4];

static void fixture(uint32_t eng,uint32_t patch,uint32_t rate,uint32_t note){
    memset(trk,0,sizeof trk);host_tracks_init();fm6_init();
    sys_load=LOAD_FULL;gov_cap=24;gov_lite=load_tight=0;mc_off=0;mc_host_v12=1;
    track_t *t=&trk[0];t->eng_req=t->engine=eng;apply_preset_to(t,patch);
    panic_req=0;render_rate_fallback=RATE_FB_OFF;
    assert(render_half_set(0,rate));trk_note_on(t,note,100);
    uint32_t energy=0,rendered=0;
    for(uint32_t b=0;b<2048;b++){
        if(b==896)trk_note_off(t,note);
        if(b==1024)trk_note_on(t,note,64);
        if(b==1792)trk_note_off(t,note);
        int32_t out[CTL];track_render(t,out,CTL);
        for(uint32_t i=0;i<CTL;i++){
            assert(out[i]>=-1000000 && out[i]<=1000000);
            energy|=out[i]!=0;
        }
        for(uint32_t i=0;i<NVOICE;i++){
            voice_t *v=&t->v[i];
            /* Held SUS=0 is skipped, not rendered at FULL. */
            if(v->active && (v->env_out || v->stage!=2u)){
                assert(render_actual_rate(t,v)==rate);rendered++;
            }
        }
    }
    assert(rendered);
    if(!energy){
        /* MARSILIO's imported WHEEL registration has all bars, percussion
         * and key click off. Do not retune a user-supplied factory preset. */
        assert(eng==ENGI_WHEEL && !t->p[P_E4] && !t->p[P_E5]);
        for(uint32_t i=0;i<DRW_NP;i++)assert(!drw_level(t->p,i));
    }
    if(eng==ENGI_FM6)assert(fm6_trim[0]<248);
}

int main(void){
    web_nor_erase();web_boot();
    const uint32_t engines[]={ENGI_ANALOG,ENGI_ATMOS,ENGI_INDUSTRIAL,ENGI_BRASS,
        ENGI_WHEEL,ENGI_PHASE,ENGI_VOICE,ENGI_FM6,ENGI_LOFI,ENGI_NOISE};
    uint32_t cases=0;
    for(uint32_t k=0;k<sizeof engines/sizeof engines[0];k++){
        uint32_t e=engines[k];
        for(uint32_t p=0;p<ENGINES[e]->npresets;p++)
            for(uint32_t r=RATE_FULL;r<=RATE_11K;r++)
                for(uint32_t note=36;note<=108;note+=24){
                    pid_t pid=fork();assert(pid>=0);
                    if(!pid){fixture(e,p,r,note);_exit(0);}
                    int status=0;
                    if(waitpid(pid,&status,0)!=pid||status!=0){
                        fprintf(stderr,"FAILED %s %s rate %u note %u status %d\n",
                            ENGINES[e]->name,ENGINES[e]->presets[p].name,r,note,status);
                        return 1;
                    }
                    cases++;
                }
    }
    printf("Melodic factory: %u isolated FULL/22K/11K cases passed\n",cases);
    return 0;
}
