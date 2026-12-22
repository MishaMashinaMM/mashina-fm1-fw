/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define MASHINA_HOST_TEST 1
#include "../firmware/src/usb_storage_fat.h"
#include "../firmware/src/usb_storage_write.h"
#define BLOCKS 70000u
#define FAT 32u
#define FATSZ 600u
#define DATA (FAT+2*FATSZ)
static uint8_t *disk,sector[512],src[1801],got[1801];
static unsigned writes,fail_write,fail_flush;
static uint8_t *at(unsigned lba){assert(lba<BLOCKS);return disk+lba*512u;}
static uint8_t *clu(unsigned c){return at(DATA+c-2);}
static int rd(void *ctx,uint32_t lba){(void)ctx;memcpy(sector,at(lba),512);return 0;}
static int wr(void *ctx,uint32_t lba){(void)ctx;if(++writes==fail_write)return -1;memcpy(at(lba),sector,512);return 0;}
static int flush(void *ctx){(void)ctx;return fail_flush?-1:0;}
static void link(unsigned c,uint32_t v){for(unsigned t=0;t<2;t++)sf_put(at(FAT+t*FATSZ+c/128)+4*(c%128),4,v);}
static void entry(uint8_t *e,const char *name,unsigned attr,unsigned c,unsigned size){
    memset(e,0,32);memcpy(e,name,11);e[11]=attr;sf_put(e+20,2,c>>16);sf_put(e+26,2,c);sf_put(e+28,4,size);
}
static void format(void){
    memset(disk,0,BLOCKS*512u);uint8_t *b=at(0);
    sf_put(b+11,2,512);b[13]=1;sf_put(b+14,2,FAT);b[16]=2;sf_put(b+32,4,BLOCKS);sf_put(b+36,4,FATSZ);sf_put(b+44,4,2);
    sf_put(b+48,2,1);sf_put(b+50,2,6);b[510]=0x55;b[511]=0xaa;
    for(unsigned i=1;i<=7;i+=6){uint8_t *p=at(i);sf_put(p,4,0x41615252);sf_put(p+484,4,0x61417272);sf_put(p+488,4,42);sf_put(p+492,4,5);sf_put(p+508,4,0xaa550000);}
    link(0,0xffffff8);link(1,0xfffffff);link(2,0xfffffff);link(3,0xfffffff);link(4,0xfffffff);
    entry(clu(2),"MASHINA    ",16,3,0);entry(clu(3),"BACK0001MFB",32,4,3);memcpy(clu(4),"old",3);
    writes=fail_write=fail_flush=0;
}
static sqfat_t mount(void){
    sqfat_t f={BLOCKS,0,0,0,0,0,0,sector,rd,0,wr,flush};assert(!sf_mount(&f));return f;
}
static void stream(sf_save_t *v){
    assert(!sf_save_stream(v,src,508));assert(!sf_save_stream(v,src+508,17));
    assert(!sf_save_stream(v,src+525,sizeof src-525));assert(!sf_sync(v->f));
    assert(!sf_save_read(v,0,got,sizeof got)&&!memcmp(src,got,sizeof src));
}
int main(void){
    disk=malloc(BLOCKS*512u);assert(disk);
    for(unsigned i=0;i<sizeof src;i++)src[i]=(uint8_t)(i*13+i/512);
    format();sqfat_t f=mount();sf_save_t v;
    assert(!sf_save_begin(&v,&f,3,sizeof src)&&v.num==2&&v.first==5&&v.count==4&&!writes);
    stream(&v);assert(!memcmp(clu(3),"BACK0001MFB",11)&&!clu(3)[32]);
    assert(!sf_save_publish(&v));assert(!memcmp(clu(3)+32,"BACK0002MFB",11));
    assert(!memcmp(clu(4),"old",3)&&!memcmp(at(FAT),at(FAT+FATSZ),512));
    assert(sf_le(at(1)+488,4)==0xffffffff&&sf_le(at(7)+492,4)==0xffffffff);
    uint32_t count;sqfat_named_t names[3];assert(!sf_named_dir(&f,3,names,3,&count)&&count==2);
    sqfat_file_t file={&f,names[1].cluster,names[1].cluster,0,names[1].size};
    assert(!sf_file(&file,0,got,sizeof got)&&!memcmp(src,got,sizeof src));
    assert(!sf_save_begin(&v,&f,3,sizeof src)&&v.num==3&&v.first==9);
    stream(&v);assert(!sf_save_publish(&v));
    puts("PASS: sequential names, prior file preserved, streamed data, two FAT copies, FSInfo, reader interoperability");
    format();f=mount();fail_flush=1;assert(sf_save_begin(&v,&f,3,sizeof src)&&!writes);
    format();f=mount();assert(!sf_save_begin(&v,&f,3,sizeof src));fail_write=1;
    assert(sf_save_stream(&v,src,sizeof src)&&!clu(3)[32]&&!sf_next(&f,5));
    format();f=mount();assert(!sf_save_begin(&v,&f,3,sizeof src));stream(&v);
    fail_write=writes+2;assert(sf_save_publish(&v)&&!clu(3)[32]);
    format();f=mount();sf_put(at(FAT+FATSZ)+5*4,4,0xfffffff);
    assert(sf_save_begin(&v,&f,3,sizeof src)&&!writes);
    format();f=mount();for(unsigned i=1;i<16;i++)entry(clu(3)+32*i,"OTHER   TXT",32,4,3);
    assert(sf_save_begin(&v,&f,3,sizeof src)&&!writes);
    /* The end marker is the last entry of a cluster; preserve the following
       directory cluster's terminator even when stale bytes follow it. */
    format();f=mount();link(3,20);link(20,0xfffffff);
    for(unsigned i=1;i<15;i++)entry(clu(3)+32*i,"OTHER   TXT",32,4,3);
    memset(clu(20),0xab,512);
    assert(!sf_save_begin(&v,&f,3,sizeof src)&&v.marker==DATA+18);
    stream(&v);assert(!sf_save_publish(&v)&&!clu(20)[0]);
    puts("PASS: no writes on unsupported flush, no publication on data/FAT error, mirror disagreement or full directory; cross-cluster end marker");
    free(disk);
}
