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
