/* Production FX mode smoke and state-transition test. */
#define main hostsim_main
#include "hostsim.c"
#undef main
static int bad;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);bad++;}}while(0)
int main(void)
{
    int32_t in[CTL],zero[CTL]={0},out[CTL];
    host_tracks_init();sys_load=LOAD_FULL;gov_lite=load_tight=0;
    song.g[G_WIDTH]=127;song.g[G_CSTER]=63;song.g[G_RWIDE]=127;
    song.g[G_DPING]=1;song.g[G_DTIME]=DT_FREE;
    song.g[G_DCOLOR]=32;song.g[G_DFDBK]=65;song.g[G_DMIX]=100;
    song.g[G_CDEPTH]=100;song.g[G_CRATE]=40;
    song.g[G_RSIZE]=80;song.g[G_RDAMP]=25;song.g[G_RMOD]=50;song.g[G_RRATE]=55;
    for(uint32_t k=0;k<4;k++)CHECK(FQ_DESC[k].max==2);
    for(uint32_t bus=0;bus<3;bus++){
        uint32_t models=bus==FQ_REV?5u:1u;
        for(uint32_t ty=0;ty<models;ty++){
            song.g[G_RTYPE]=ty;song.g[G_RPRE]=0;
            if(ty==3)song.g[G_RDAMP]=0;else song.g[G_RDAMP]=25;
            for(uint32_t mode=1;mode<=2;mode++){
                fx_quality_unpack(7u);
                for(uint32_t j=0;j<10;j++)fx_buses(zero,zero,zero,out,CTL);
                CHECK(fx_clear_stage[bus]==9);
                fx_quality[bus]=(int16_t)mode;
                int64_t energy=0;
                for(uint32_t b=0;b<2200;b++){
                    for(uint32_t i=0;i<CTL;i++)in[i]=osc_sine((b*CTL+i)*0x03123456u)>>1;
                    memset(fx_sl,0,sizeof fx_sl);memset(fx_sr,0,sizeof fx_sr);
                    fx_buses(bus==FQ_CHO?in:zero,bus==FQ_DLY?in:zero,bus==FQ_REV?in:zero,out,CTL);
                    for(uint32_t i=0;i<CTL;i++){
                        CHECK(!fx_sl[i] && !fx_sr[i]);
                        CHECK(out[i]>-1048576 && out[i]<1048576);
                        if(b>20)energy+=(int64_t)out[i]*out[i];
                    }
                }
                CHECK(energy>0);CHECK(fx_bus_quality[bus]==mode && !fx_clear_stage[bus]);
                if(bus==FQ_DLY)CHECK(fx.dr_xf==0 && fx.dr_now==fx.dl_now);
                if(bus==FQ_REV && ty==1 && mode==1)CHECK(fx.sp_ns==SP_N_ECO);
                if(bus==FQ_REV && ty==4 && mode==1)
                    for(uint32_t k=4;k<CL_N;k++)CHECK(!cl_g[k].len);
                printf("bus %u model %u mode %u energy %lld\n",bus,ty,mode,(long long)energy);
                fx_quality[bus]=(int16_t)(3u-mode);
                fx_buses(zero,zero,zero,out,CTL);
                CHECK(fx_clear_stage[bus]!=0);
                for(uint32_t j=0;j<9;j++)fx_buses(zero,zero,zero,out,CTL);
                CHECK(!fx_clear_stage[bus] && fx_bus_quality[bus]==3u-mode);
            }
        }
    }
    fx_quality_unpack(0);printf("FX mono quality modes: %d failures\n",bad);return !!bad;
}
