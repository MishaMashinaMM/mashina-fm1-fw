/* SPDX-License-Identifier: GPL-3.0-only
 * MFB1: portable MASHINA full-device backup, not the sampler's MSB1.
 * All integers little-endian, 61 length/CRC entries in a fixed 508-byte
 * header followed by USER 1..32, projects 1..27, settings, live state.
 * An empty slot has zero length/CRC and no payload.
 */
import {validateFlatDevice} from "./flat-device-backup.mjs";
import {bkCrc} from "./fm1backup.js";
export const MFB_RECORDS=61,MFB_HEADER=16+MFB_RECORDS*8+4;
export function encodeUsbFullBackup(file){
    const b=validateFlatDevice(file);
    const records=[...b.userPresets,...b.projects,b.settings.bytes,b.live.bytes];
    const size=MFB_HEADER+records.reduce((n,r)=>n+(r?.length??0),0);
    const out=new Uint8Array(size),v=new DataView(out.buffer);
    out.set([77,70,66,49]); // MFB1
    v.setUint32(4,1,true);
    v.setUint32(8,size,true);
    v.setUint32(12,MFB_RECORDS,true);
    let pos=MFB_HEADER;
    records.forEach((record,i)=>{
        const raw=record??[];
        v.setUint32(16+8*i,raw.length,true);
        v.setUint32(20+8*i,bkCrc(raw),true);
        out.set(raw,pos);pos+=raw.length;
    });
    v.setUint32(MFB_HEADER-4,bkCrc(out.subarray(0,MFB_HEADER-4)),true);
    return out;
}

export function decodeUsbFullBackup(bytes){
    const fail=()=>{throw Error("Invalid MASHINA MFB1 backup");};
    if(!(bytes instanceof Uint8Array)||bytes.length<MFB_HEADER||bytes.length>MFB_HEADER+32*304+27*3648+3840+3649)fail();
    const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength),u=o=>v.getUint32(o,true);
    if(u(0)!==0x3142464d||u(4)!==1||u(8)!==bytes.length||u(12)!==MFB_RECORDS||
        u(MFB_HEADER-4)!==bkCrc(bytes.subarray(0,MFB_HEADER-4)))fail();
    const records=[];let pos=MFB_HEADER;
    for(let i=0;i<MFB_RECORDS;i++){
        const n=u(16+8*i),crc=u(20+8*i);
        if(n>bytes.length-pos || (i<32?n!==0&&n!==304:i<59?n!==0&&(n<1860||n>3648):i===59?n<600||n>3840:n<1860||n>3649))fail();
        const r=Array.from(bytes.subarray(pos,pos+n));pos+=n;
        if(bkCrc(r)!==crc)fail();
        records.push(n?r:null);
    }
    if(pos!==bytes.length)fail();
    const state=i=>({bytes:records[i],crc:u(20+8*i)});
    return validateFlatDevice({format:"mashina-flat-device",version:1,userPresets:records.slice(0,32),
        projects:records.slice(32,59),settings:state(59),live:state(60)});
}
