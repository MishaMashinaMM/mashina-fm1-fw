/* SPDX-License-Identifier: GPL-3.0-only
 * MFB1 framing shared by the USB restore path and host tests.
 * Read-only source; two complete passes; no whole-file allocation.
 * Caller owns the staging buffer and must exclusively own storage and
 * musical input for the duration. Callback must do semantic validation
 * in dry mode, and validated commit/readback in write mode.
 * An error in the write pass may leave individually committed objects.
 */
#ifndef MASHINA_USB_FULL_BACKUP_H
#define MASHINA_USB_FULL_BACKUP_H
#define MFB_USERS 32u
#define MFB_PROJECTS 27u
#define MFB_SETTINGS (MFB_USERS+MFB_PROJECTS)
#define MFB_LIVE (MFB_SETTINGS+1u)
#define MFB_RECORDS (MFB_LIVE+1u)
#define MFB_HEADER (16u+MFB_RECORDS*8u+4u)
#define MFB_SCRATCH 3840u
#define MFB_MAX (MFB_HEADER+MFB_USERS*304u+MFB_PROJECTS*3648u+3840u+3649u)
enum { MFB_OK, MFB_INVALID, MFB_READ_ERROR, MFB_LOCKED, MFB_WRITE_ERROR };
typedef int (*mfb_read_t)(void *,uint32_t,uint8_t *,uint32_t);
typedef uint32_t (*mfb_crc_t)(const void *,uint32_t);
typedef int (*mfb_record_t)(void *,uint32_t,uint8_t *,uint32_t,int);
typedef void (*mfb_progress_t)(void *,uint32_t,int);
static uint32_t mfb_u32(const uint8_t *p){
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static int mfb_header_valid(const uint8_t *h,uint32_t size,mfb_crc_t crc){
    if(size<MFB_HEADER||size>MFB_MAX||memcmp(h,"MFB1",4)||mfb_u32(h+4)!=1u||
       mfb_u32(h+8)!=size||mfb_u32(h+12)!=MFB_RECORDS||
       crc(h,MFB_HEADER-4u)!=mfb_u32(h+MFB_HEADER-4u))return 0;
    uint32_t pos=MFB_HEADER;
    for(uint32_t i=0;i<MFB_RECORDS;i++){
        uint32_t n=mfb_u32(h+16u+i*8u),want=mfb_u32(h+20u+i*8u);
        if(i<MFB_USERS){if(n&&n!=304u)return 0;}
        else if(i<MFB_SETTINGS){if(n&&(n<1860u||n>3648u))return 0;}
        else if(i==MFB_SETTINGS){if(n<600u||n>3840u)return 0;}
        else if(n<1860u||n>3649u)return 0;
        if((!n&&want)||n>size-pos)return 0;
        pos+=n;
    }
    return pos==size;
}
static int mfb_restore(mfb_read_t read,void *source,uint32_t size,
                       uint8_t *scratch,uint32_t cap,mfb_crc_t crc,
                       mfb_record_t record,void *ctx,mfb_progress_t progress){
    uint8_t h[MFB_HEADER];
    if(cap<MFB_SCRATCH||size<MFB_HEADER||size>MFB_MAX)return MFB_INVALID;
    if(read(source,0,h,sizeof h))return MFB_READ_ERROR;
    if(!mfb_header_valid(h,size,crc))return MFB_INVALID;
    for(int write=0;write<2;write++){
        if(write){
            if(read(source,0,scratch,MFB_HEADER))return MFB_READ_ERROR;
            if(memcmp(h,scratch,MFB_HEADER))return MFB_INVALID;
        }
        uint32_t pos=MFB_HEADER;
        for(uint32_t i=0;i<MFB_RECORDS;i++){
            uint32_t n=mfb_u32(h+16u+i*8u),want=mfb_u32(h+20u+i*8u);
            if(n&&read(source,pos,scratch,n))return write?MFB_WRITE_ERROR:MFB_READ_ERROR;
            if(crc(scratch,n)!=want)return write?MFB_WRITE_ERROR:MFB_INVALID;
            if(progress)progress(ctx,i,write);
            if(record(ctx,i,scratch,n,!write))return write?MFB_WRITE_ERROR:MFB_INVALID;
            pos+=n;
        }
    }
    return MFB_OK;
}
#endif
