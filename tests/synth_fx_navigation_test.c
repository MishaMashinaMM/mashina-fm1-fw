/* Production FX navigation and retired control regression. */
#define main project_refs_live_main
#include "project_refs_live_test.c"
#undef main
int main(void)
{
    int bad=0;
    host_tracks_init();sys_load=LOAD_FULL;
    const char *expected[]={"FX","DIST","AUTO PAN","BUSES","DLY","DLY 2","REVERB","REVERB 2","CHORUS","SLICER","SL BUS","SL BUS 2","SL PITCH","MASTER"};
    const uint8_t d2[]={G_DTYPE,G_DPIT,G_DSPRY,G_DMOD};
    const uint8_t r2[]={G_RMOD,G_RRATE,G_RFILT,0xFF};
    const uint8_t cho[]={G_CRATE,G_CDEPTH,0xFF,0xFF};
    const uint8_t master[]={G_CLIP,0xFF,0xFF,0xFF};
    uint8_t list[32];uint32_t n=nav_list(SEC_FX,list);
    bad+=check("14 production FX pages",n==NELEM(expected));
    for(uint32_t k=0;k<n && k<NELEM(expected);k++)
        bad+=check(expected[k],str_eq(PAGES[nv_page(SEC_FX,list[k])].title,expected[k]));
    bad+=check("DLY 3 hidden",!page_visible(fx_page("DLY 3")));
    bad+=check("two delay pages",fx_mod_n(0)==2);
    bad+=check("DLY 2 knob order",!memcmp(PAGES[fx_page("DLY 2")].id,d2,4));
    bad+=check("REVERB 2 knob order",!memcmp(PAGES[fx_page("REVERB 2")].id,r2,4));
    bad+=check("CHORUS knob order",!memcmp(PAGES[fx_page("CHORUS")].id,cho,4));
    bad+=check("MASTER clip only",!memcmp(PAGES[fx_page("MASTER")].id,master,4));
    const uint8_t retired[]={G_CSTER,G_WIDTH,G_DPING,G_RWIDE,G_PUNCH,G_DUCK,G_DREL};
    for(uint32_t k=0;k<NELEM(retired);k++)
        bad+=check("retired global hidden from editor",str_eq(GP[retired[k]].label,"-"));
    bad+=check("GLO sends and quality kept",nv_page(SEC_GLO,3)<NPAGES && str_eq(PAGES[nv_page(SEC_GLO,3)].title,"SENDS") &&
        nv_page(SEC_GLO,5)<NPAGES && str_eq(PAGES[nv_page(SEC_GLO,5)].title,"FX QUALITY"));
    return !!bad;
}
