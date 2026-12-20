/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define MASHINA_HOST_TEST 1
#include "../firmware/src/usb_storage_fat.h"
#define BLOCKS 70000u
#define FAT 32u
#define DATA 632u
static uint8_t *disk,sector[512],file[1536];
static uint32_t fail_read=UINT32_MAX;
static uint8_t *at(uint32_t lba){assert(lba<BLOCKS);return disk+lba*512u;}
static int read_disk(void *ctx,uint32_t lba){(void)ctx;if(lba>=BLOCKS||lba==fail_read)return -1;memcpy(sector,at(lba),512);return 0;}
static uint8_t *clu(uint32_t c){return at(DATA+c-2);}
static void le16(uint8_t *p,unsigned x){p[0]=x;p[1]=x>>8;}
static void le32(uint8_t *p,uint32_t x){for(int i=0;i<4;i++)p[i]=(uint8_t)(x>>(8*i));}
static void fatlink(uint32_t c,uint32_t v){le32(at(FAT+c/128)+(c%128)*4,v);}
static void shortentry(uint8_t *p,const char *name,unsigned attr,unsigned c,unsigned size){
    memset(p,0,32);memcpy(p,name,11);p[11]=attr;le16(p+20,c>>16);le16(p+26,c);le32(p+28,size);
}
static unsigned longentry(uint8_t *p,const char *name,const char *shortname,unsigned c){
    static const unsigned a[13]={1,3,5,7,9,14,16,18,20,22,24,28,30};
    unsigned len=strlen(name),n=(len+12)/13;assert(n<=3);
    shortentry(p+n*32,shortname,32,c,sizeof file);unsigned sum=sf_checksum(p+n*32);
    for(unsigned i=0;i<n;i++){unsigned k=n-i;uint8_t *e=p+i*32;memset(e,0,32);e[0]=k|(i?0:64);e[11]=15;e[13]=sum;
        for(unsigned j=0;j<13;j++){unsigned x=(k-1)*13+j;le16(e+a[j],x<len?(unsigned char)name[x]:x==len?0:0xffff);}}
    return (n+1)*32;
}
int main(void){
    disk=calloc(BLOCKS,512u);assert(disk);
    uint8_t *b=at(0);le16(b+11,512);b[13]=1;le16(b+14,FAT);b[16]=1;le32(b+32,BLOCKS);le32(b+36,600);le32(b+44,2);b[510]=0x55;b[511]=0xaa;
    fatlink(2,0xfffffff);fatlink(3,0xfffffff);fatlink(6,9);fatlink(9,7);fatlink(7,0xfffffff);
    shortentry(clu(2),"MASHINA    ",16,3,0);
    shortentry(clu(3),"STUDIO  MFB",32,6,sizeof file);
    unsigned o=32+longentry(clu(3)+32,"Live set A.mfb","LIVESE~1MFB",6);
    shortentry(clu(3)+o,"SAMPLER MSB",32,6,sizeof file);
    shortentry(clu(3)+o+32,"IGNORE  JSON" /* only first 11 bytes */,32,6,sizeof file);
    for(unsigned i=0;i<sizeof file;i++)file[i]=(uint8_t)(i*19+i/512);
    memcpy(clu(6),file,512);memcpy(clu(9),file+512,512);memcpy(clu(7),file+1024,512);
    sqfat_t f={BLOCKS,0,0,0,0,0,0,sector,read_disk,0};
    assert(!sf_mount(&f));
    uint32_t folder,count;sqfat_named_t names[2];
    assert(!sf_named_folder(&f,&folder)&&folder==3);
    assert(!sf_named_dir(&f,folder,names,2,&count)&&count==2);
    assert(!strcmp(names[0].name,"LIVE SET A")&&!strcmp(names[1].name,"STUDIO"));
    assert(sf_named_dir(&f,folder,names,1,&count)==-3);
    sqfat_file_t v={&f,6,6,0,sizeof file};uint8_t got[1536];
    assert(!sf_file(&v,0,got,508));assert(!sf_file(&v,508,got+508,sizeof got-508));assert(!memcmp(got,file,sizeof got));
    assert(!sf_file(&v,0,got,sizeof got));assert(!memcmp(got,file,sizeof got));
    fail_read=DATA+9-2;assert(sf_file(&v,0,got,sizeof got));
    free(disk);puts("PASS: MASHINA short folder, named MFB files, filter MSB, fragmented stream, rewind and read error");
}
