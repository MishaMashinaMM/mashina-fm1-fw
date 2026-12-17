/* SPDX-License-Identifier: GPL-3.0-only */
import {captureUser} from "./presets-library-sync.mjs";
import {decodeRecord,encodeRecord,pack7,renameSoundRecord} from "./presets-library-codec.mjs";
import {flatProjectManifest} from "./flat-projects-backup.mjs";
const check=(ok,msg)=>{if(!ok)throw Error(msg);};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
export const USER_PUT=106;
export function flatUserRecord(raw){
    const p=decodeRecord(raw);
    const r=p.recordBytes;
    check(r[1]===4&&r[3]===127&&r[159]===71&&[0,2,3,5,7,11,12,16,17,18].includes(r[2]),"Unsupported synth preset format");
    check(r[2]===12||r.slice(192).every(x=>!x),"Unexpected non-FM6 companion");
    return r;
}
export function flatUserBank(entries){
    const bank=Array(32).fill(null);
    for(const {slot,recordBytes} of entries){
        check(Number.isInteger(slot)&&slot>=0&&slot<32&&!bank[slot],"Invalid USER slot");
        bank[slot]=flatUserRecord(recordBytes);
    }
    return bank;
}
export function userCollection(records){
    const unique=new Map();
    for(const raw of records){const r=flatUserRecord(raw);unique.set(JSON.stringify(r),r);}
    return [...unique.values()];
}
export function importUserCollection(file){
    if(file?.format==="mashina-user-collection"&&file.version===1&&Array.isArray(file.records))return userCollection(file.records);
    check(Array.isArray(file?.patches),"Expected a preset collection or exported preset bank");
    return userCollection(file.patches.map(p=>Array.from(encodeRecord(p))));
}
export function stageFlatUserChanges(base,changes){
    check(Array.isArray(base)&&base.length===32,"Expected 32 USER positions");
    const next=base.map(r=>r===null?null:flatUserRecord(r)),seen=new Set();
    for(const {slot,record} of changes){
        check(Number.isInteger(slot)&&slot>=0&&slot<32&&!seen.has(slot),"Invalid or duplicate USER destination");
        seen.add(slot);next[slot]=record===null?null:flatUserRecord(record);
    }
    return next;
}
export async function applyFlatUserChanges(request,base,changes,progress=()=>{}){
    const next=stageFlatUserChanges(base,changes);
    const before=await flatProjectManifest(request);
    check(before.writable,"USER storage is read-only");
    const fresh=flatUserBank(await captureUser(request));
    check(eq(fresh,base),"USER bank changed since last inspection; refresh");
    const changed=next.flatMap((r,i)=>eq(r,base[i])?[]:[i]);
    for(let i=0;i<changed.length;i++){
        const slot=changed[i],r=next[slot];
        const reply=Uint8Array.from(await request(USER_PUT,r===null?[slot]:[slot,...pack7(r)],{timeout:30000,retries:0}));
        check(reply.length===2&&reply[0]===slot&&reply[1]===0,"USER "+(slot+1)+" write failed; refresh before retrying");
        progress(i+1,changed.length);
    }
    const actual=flatUserBank(await captureUser(request));
    check(eq(actual,next),"USER read-back verification failed");
    const after=await flatProjectManifest(request);
    check(eq(before.objects,after.objects),"Projects changed during USER transfer; refresh");
    return actual;
}
export {renameSoundRecord};
