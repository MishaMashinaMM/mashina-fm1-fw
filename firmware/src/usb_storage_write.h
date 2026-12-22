/* SPDX-License-Identifier: GPL-3.0-only
 * Restricted FAT32 append-only short-name writer. No directory expansion,
 * file replacement or fragmented allocation. Publish only after verified data.
 */
#ifndef MASHINA_USB_STORAGE_WRITE_H
#define MASHINA_USB_STORAGE_WRITE_H
typedef struct {
    sqfat_t *f;
    uint32_t dir,off,marker,first,count,size,pos,num;
} sf_save_t;
static void sf_put(uint8_t *p,uint32_t n,uint32_t x){while(n--){*p++=(uint8_t)x;x>>=8;}}
static int sf_wr(sqfat_t *f,uint32_t lba){
    return !f->write||lba<=f->part||lba>=f->end||f->write(f->ctx,lba);
}
static int sf_sync(sqfat_t *f){return !f->flush||f->flush(f->ctx);}
static uint32_t sf_name_num(const uint8_t *p){
    if(memcmp(p,"BACK",4)||memcmp(p+8,"MFB",3))return 0;
    uint32_t n=0;for(uint32_t i=4;i<8;i++){if(p[i]<'0'||p[i]>'9')return 0;n=n*10+p[i]-'0';}return n;
}
/* Include short aliases and single-entry LFN spelling (BACKdddd.MFB). */
static uint32_t sf_entry_num(const uint8_t *e){
    if(e[0]==0xe5)return 0;
    uint8_t name[11];
    if(e[11]!=15)memcpy(name,e,11);
    else{
        static const uint8_t at[13]={1,3,5,7,9,14,16,18,20,22,24,28,30};
        if(e[0]!=0x41||sf_le(e+at[8],2)!='.'||sf_le(e+at[12],2))return 0;
        for(uint32_t i=0;i<11;i++){uint32_t c=sf_le(e+at[i+(i>=8)],2);if(c>127)return 0;name[i]=(uint8_t)c;}
    }
    for(uint32_t i=0;i<11;i++)if(name[i]>='a'&&name[i]<='z')name[i]-=32;
    return sf_name_num(name);
}
static void sf_save_name(sf_save_t *v,uint8_t *p){
    memcpy(p,"BACK0000MFB",11);uint32_t n=v->num;
    for(uint32_t i=8;i>4;){p[--i]='0'+n%10;n/=10;}
}
/* Find the existing end marker, preserving all previous entries. */
static int sf_save_dir(sf_save_t *v,uint32_t c){
    sqfat_t *f=v->f;uint32_t steps=0;
    while(sf_cluster(f,c)&&steps++<65536u){
        uint32_t next=sf_next(f,c);
        if(!sf_cluster(f,next)&&next<0x0ffffff8u)return -1;
        for(uint32_t s=0;s<f->spc;s++){
            uint32_t lba=sf_lba(f,c)+s;
            if(sf_read(f,lba))return -1;
            for(uint32_t off=0;off<512;off+=32){
                const uint8_t *e=f->sec+off;
                if(!e[0]){
                    v->dir=lba;v->off=off;
                    v->marker=off<480?lba:s+1<f->spc?lba+1:sf_cluster(f,next)?sf_lba(f,next):0;
                    if(v->num==9999)return -1;
                    v->num++;return 0;
                }
                uint32_t n=sf_entry_num(e);if(n>v->num)v->num=n;
            }
        }
        c=next;
    }
    return -1;
}
/* Check or set consecutive FAT entries, sector at a time. */
static int sf_save_fat(sf_save_t *v,int allocate){
    sqfat_t *f=v->f;
    for(uint32_t copy=0;copy<f->nf;copy++){
        for(uint32_t k=0;k<v->count;){
            uint32_t c=v->first+k,lba=f->fatbase+copy*f->fatsz+c/128;
            if(sf_read(f,lba))return -1;
            uint32_t end=k+128-c%128;if(end>v->count)end=v->count;
            for(uint32_t j=k;j<end;j++){
                uint8_t *e=f->sec+((v->first+j)%128)*4;uint32_t old=sf_le(e,4);
                if(old&0x0fffffff)return -1;
                if(allocate)sf_put(e,4,(old&0xf0000000)|(j+1==v->count?0x0fffffff:v->first+j+1));
            }
            if(allocate){
                if(sf_wr(f,lba)||sf_read(f,lba))return -1;
                for(uint32_t j=k;j<end;j++)
                    if((sf_le(f->sec+((v->first+j)%128)*4,4)&0x0fffffff)!=(j+1==v->count?0x0fffffff:v->first+j+1))return -1;
            }
            k=end;
        }
    }return 0;
}
static int sf_save_begin(sf_save_t *v,sqfat_t *f,uint32_t folder,uint32_t size){
    memset(v,0,sizeof *v);v->f=f;v->size=size;
    if(!size||!f->write||sf_sync(f)||sf_save_dir(v,folder))return -1;
    v->count=(size-1)/(512u*f->spc)+1;
    uint32_t run=0;
    for(uint32_t c=2;c<=f->max;c++){
        if((c==2||!(c%128))&&sf_read(f,f->fat+c/128))return -1;
        if(sf_le(f->sec+(c%128)*4,4)&0x0fffffff)run=0;
        else if(++run==v->count){v->first=c+1-run;return sf_save_fat(v,0);}
    }
    return -1;
}
static int sf_save_stream(void *ctx,const uint8_t *p,uint32_t n){
    sf_save_t *v=ctx;sqfat_t *f=v->f;
    if(n>v->size-v->pos)return -1;
    while(n){
        uint32_t at=v->pos%512,z=512-at;if(z>n)z=n;
        memcpy(f->sec+at,p,z);p+=z;n-=z;v->pos+=z;
        if(!(v->pos%512)||v->pos==v->size){
            if(at+z<512)memset(f->sec+at+z,0,512-at-z);
            if(sf_wr(f,sf_lba(f,v->first)+(v->pos-1)/512))return -1;
        }
    }return 0;
}
static int sf_save_read(void *ctx,uint32_t off,uint8_t *out,uint32_t n){
    sf_save_t *v=ctx;sqfat_t *f=v->f;
    if(off>v->size||n>v->size-off)return -1;
    while(n){
        if(sf_read(f,sf_lba(f,v->first)+off/512))return -1;
        uint32_t at=off%512,z=512-at;if(z>n)z=n;
        memcpy(out,f->sec+at,z);out+=z;off+=z;n-=z;
    }return 0;
}
/* FAT32 FSInfo is advisory: invalidate free count and next-free hint. */
static int sf_save_info(sqfat_t *f,uint32_t rel){
    if(!rel||rel>=f->reserved)return 0;
    uint32_t lba=f->part+rel;
    if(sf_read(f,lba))return -1;
    if(sf_le(f->sec,4)!=0x41615252||sf_le(f->sec+484,4)!=0x61417272||sf_le(f->sec+508,4)!=0xaa550000)return 0;
    memset(f->sec+488,255,8);return sf_wr(f,lba);
}
static int sf_save_publish(sf_save_t *v){
    sqfat_t *f=v->f;
    if(v->pos!=v->size||sf_save_fat(v,0))return -1;
    /* After this point a failure can leave orphan clusters. Never retry in place. */
    if(sf_save_fat(v,1)||sf_save_info(f,f->fsinfo)||
        (f->fsinfo&&f->fsinfo<f->reserved&&f->backupboot&&f->backupboot!=0xffff&&sf_save_info(f,f->backupboot+f->fsinfo))||sf_sync(f))return -1;
    if(v->marker&&v->marker!=v->dir){
        if(sf_read(f,v->marker))return -1;
        f->sec[0]=0;if(sf_wr(f,v->marker))return -1;
    }
    if(sf_read(f,v->dir)||f->sec[v->off])return -1;
    uint8_t entry[32]={0};sf_save_name(v,entry);entry[11]=32;
    sf_put(entry+16,2,33);sf_put(entry+18,2,33);sf_put(entry+24,2,33);
    sf_put(entry+20,2,v->first>>16);sf_put(entry+26,2,v->first);sf_put(entry+28,4,v->size);
    memcpy(f->sec+v->off,entry,32);
    if(v->marker==v->dir)f->sec[v->off+32]=0;
    if(sf_wr(f,v->dir)||sf_sync(f)||sf_read(f,v->dir))return -1;
    return memcmp(f->sec+v->off,entry,32)?-1:0;
}
#endif
