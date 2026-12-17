/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/src/flat_project_store.c"
static uint8_t nor[FPS_END-FPS_BASE],snapshot[sizeof nor];
static uint8_t expected[FLAT_PROJECT_COUNT][FPS_RECORD_MAX],got[FPS_RECORD_MAX],replacement[FPS_RECORD_MAX];
static uint32_t lengths[FLAT_PROJECT_COUNT],erase_counts[FPS_SECTORS];
static int fail=-1,mode,read_fail,outside,ops;
static int fps_read(uint32_t off,void *dst,uint32_t n)
{
    if(off<FPS_BASE || off>=FPS_END || n>FPS_END-off){outside++;return -1;}
    if(read_fail)return -1;
    memcpy(dst,nor+off-FPS_BASE,n);return 0;
}
static int fps_erase(uint32_t off)
{
    if(off<FPS_BASE || off>=FPS_END || off%FPS_SECTOR){outside++;return -1;}
    erase_counts[(off-FPS_BASE)/FPS_SECTOR]++;
    if(ops++==fail){
        if(mode)memset(nor+off-FPS_BASE,0xFF,FPS_SECTOR/2);
        return -1;
    }
    memset(nor+off-FPS_BASE,0xFF,FPS_SECTOR);return 0;
}
static int fps_prog(uint32_t off,const void *src,uint32_t n)
{
    if(off<FPS_BASE || off>=FPS_END || n>FPS_END-off || (off%256u)+n>256u){outside++;return -1;}
    const uint8_t *p=src;
    int hit=ops++==fail;
    uint32_t count=hit?(mode==2?n:mode==1?n/2u:0u):n;
    for(uint32_t i=0;i<count;i++){
        uint8_t *b=nor+off-FPS_BASE+i;
        if((*b&p[i])!=p[i]){outside++;return -1;}
        *b&=p[i];
    }
    return hit?-1:0;
}
static int ck(const char *s,int ok){printf("FPS %-65s %s\n",s,ok?"PASS":"FAIL");return !ok;}
static void pattern(uint8_t *p,uint32_t seed)
{
    for(uint32_t i=0;i<FPS_RECORD_MAX;i++){
        seed=1664525u*seed+1013904223u;p[i]=(uint8_t)(seed>>24);
    }
}
static int verify_all(void)
{
    for(uint32_t k=0;k<FLAT_PROJECT_COUNT;k++){
        uint32_t n=99;
        if(fps_load(k,got,sizeof got,&n)||n!=lengths[k]||memcmp(got,expected[k],n))return 0;
    }
    return 1;
}
int main(void)
{
    int bad=0,ok=1;
    memset(nor,0xFF,sizeof nor);
    bad+=ck("mount blank owned pool",!fps_mount()&&verify_all());
    for(uint32_t k=0;k<FLAT_PROJECT_COUNT;k++){
        pattern(expected[k],k+1u);lengths[k]=sizeof got;
        if(fps_save(k,expected[k],lengths[k]))ok=0;
    }
    bad+=ck("all projects at maximum uncompressed size persist",ok&&!fps_mount()&&verify_all());
    memcpy(snapshot,nor,sizeof nor);
    pattern(replacement,999u);
    ok=1;
    /* 1 erase + ceil(3648/256) payload writes + commit. Also test
     * a driver error after all bytes physically programmed. */
    for(mode=0;mode<=2;mode++)for(int cut=0;cut<=16;cut++){
        memcpy(nor,snapshot,sizeof nor);
        if(fps_mount()){ok=0;break;}
        fail=cut;ops=0;(void)fps_save(0,replacement,sizeof replacement);
        fail=-1;
        if(fps_mount()){ok=0;break;}
        uint32_t n;
        if(fps_load(0,got,sizeof got,&n)||n!=sizeof got||
           (memcmp(got,expected[0],n)&&memcmp(got,replacement,n))){ok=0;break;}
        for(uint32_t k=1;k<FLAT_PROJECT_COUNT;k++)
            if(fps_load(k,got,sizeof got,&n)||n!=lengths[k]||memcmp(got,expected[k],n))ok=0;
        if(fps_save(0,expected[0],lengths[0])||!verify_all())ok=0;
    }
    bad+=ck("every torn erase/page/header preserves old or complete new record and all neighbors",ok);
    memcpy(nor,snapshot,sizeof nor);fps_mount();
    ok=1;
    for(mode=0;mode<=2;mode++)for(int cut=0;cut<2;cut++){
        memcpy(nor,snapshot,sizeof nor);fps_mount();
        fail=cut;ops=0;(void)fps_save(0,0,0);fail=-1;
        uint32_t n;
        if(fps_mount()||fps_load(0,got,sizeof got,&n)||
           (n!=0 && (n!=lengths[0]||memcmp(got,expected[0],n))))ok=0;
        for(uint32_t k=1;k<FLAT_PROJECT_COUNT;k++)
            if(fps_load(k,got,sizeof got,&n)||n!=lengths[k]||memcmp(got,expected[k],n))ok=0;
    }
    bad+=ck("interrupted deletion is atomic",ok);
    memcpy(nor,snapshot,sizeof nor);fps_mount();
    bad+=ck("delete and reboot",!fps_save(0,0,0)&&!fps_mount());
    lengths[0]=0;
    ok=verify_all();
    memset(erase_counts,0,sizeof erase_counts);
    for(uint32_t i=0;i<400;i++){
        uint32_t k=1+i%(FLAT_PROJECT_COUNT-1u);
        pattern(expected[k],i+1000u);
        if(fps_save(k,expected[k],lengths[k])||fps_mount()||!verify_all()){ok=0;break;}
    }
    bad+=ck("400 overwrites at capacity, reboot each time, no deleted slot resurrection",ok);
    uint32_t used=0;for(uint32_t i=0;i<FPS_SECTORS;i++)used+=erase_counts[i]!=0;
    bad+=ck("allocator rotates across available sectors",used>=FPS_SECTORS-1u);
    bad+=ck("deleted slot reusable",!fps_save(0,replacement,sizeof replacement));
    memcpy(expected[0],replacement,sizeof replacement);lengths[0]=sizeof replacement;
    bad+=ck("all records after reuse",!fps_mount()&&verify_all());
    int before=ops;
    bad+=ck("reject out-of-range slot and oversized record without writes",
        fps_save(FLAT_PROJECT_COUNT,replacement,sizeof replacement)==1 &&
        fps_save(0,replacement,FPS_RECORD_MAX+1u)==1 && ops==before);
    read_fail=1;
    bad+=ck("read failure blocks mounting and writes",fps_mount()==2&&fps_save(0,replacement,sizeof replacement)==2);
    read_fail=0;
    bad+=ck("read recovery, no changes",!fps_mount()&&verify_all());
    /* Explicit sequence wrap with current headers well within half-range. */
    memset(nor,0xFF,sizeof nor);fps_mount();fps_dir.latest=0xFFFFFFFDu;
    ok=!fps_save(0,expected[0],lengths[0])&&!fps_save(1,expected[1],lengths[1])&&
       !fps_save(0,replacement,sizeof replacement)&&!fps_mount()&&fps_dir.latest==0u;
    uint32_t n=0;
    bad+=ck("sequence wrap selects newest record",ok&&!fps_load(0,got,sizeof got,&n)&&n==sizeof replacement&&!memcmp(got,replacement,n));
    bad+=ck("no access outside authorized project partition",!outside);
    printf("FPS %s: %u projects, %u bytes each, %u spare sectors\n",bad?"FAIL":"PASS",FLAT_PROJECT_COUNT,FPS_RECORD_MAX,FPS_SECTORS-FLAT_PROJECT_COUNT);
    return !!bad;
}
