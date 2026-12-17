/* SPDX-License-Identifier: GPL-3.0-only
 * Flat FPC1 projects: independent 27-slot backups. No preset dependencies.
 * A restore is atomic per slot, not across the whole bank.
 */
import {bkU32,bkR32,bkPack,bkUnpack,bkCrc} from "./fm1backup.js";
export const FLAT_PROJECT_COUNT=27,FLAT_CMD={list:103,get:104,put:105};
const check=(ok,msg)=>{if(!ok)throw new Error(msg);};
const u32=(b,i)=>(b[i]|b[i+1]<<8|b[i+2]<<16|b[i+3]<<24)>>>0;
export function decodeFlatProject(input,slot){
    check(Array.isArray(input)||input instanceof Uint8Array,"Expected FPC1 bytes");
    check(input.length>=1860&&input.length<=3648&&Array.from(input).every(x=>Number.isInteger(x)&&x>=0&&x<=255),"Invalid FPC1 length/bytes");
    const b=Uint8Array.from(input);
    check(u32(b,0)===0x31435046&&b[4]===1&&b[5]<27&&b[26]===127&&b[27]===6,"Unsupported FPC1 header");
    check(slot===undefined||b[5]===slot,"Project slot mismatch");
    check(1856+(b[6]|b[7]<<8)===b.length,"Invalid settings length");
    const covered=new Uint8Array(b.length-4);covered.set(b.slice(0,28));covered.set(b.slice(32),28);
    check(bkCrc(covered)===u32(b,28),"FPC1 checksum mismatch");
    const readName=(off)=>{const name=b.slice(off,off+12);check(name.every(x=>!x||(x>=32&&x<=126)),"Invalid project name");return String.fromCharCode(...name).split("\0")[0];};
    const sources=Array.from(b.slice(8,14));
    check(sources.every(x=>x<128||x===255),"Invalid preset provenance");
    const tracks=Array.from({length:6},(_,k)=>({name:readName(34+k*304),source:sources[k]}));
    return {slot:b[5],name:readName(14),tracks,recordBytes:Array.from(b)};
}
/* Only slot identity/name and checksum change. Embedded sounds stay byte exact. */
export function placeFlatProject(raw,slot,name){
    const p=decodeFlatProject(raw);
    check(Number.isInteger(slot)&&slot>=0&&slot<27,"Invalid project destination");
    const b=Uint8Array.from(p.recordBytes);b[5]=slot;
    if(name!==undefined){
        check(typeof name==="string"&&/^[\x20-\x7e]{1,12}$/.test(name),"Use 1–12 printable ASCII characters");
        b.fill(0,14,26);b.set(Array.from(name,c=>c.charCodeAt(0)),14);
    }
    const covered=new Uint8Array(b.length-4);covered.set(b.slice(0,28));covered.set(b.slice(32),28);
    new DataView(b.buffer).setUint32(28,bkCrc(covered),true);
    return decodeFlatProject(b,slot).recordBytes;
}
export function flatProjectsBackup(projects){
    check(Array.isArray(projects)&&projects.length===27,"Expected 27 project positions");
    return {format:"mashina-flat-projects",version:1,projects:projects.map((p,i)=>p===null?null:decodeFlatProject(p,i).recordBytes)};
}
export function readFlatProjects(file){
    check(file?.format==="mashina-flat-projects"&&file.version===1,"Not a flat MASHINA projects backup");
    return flatProjectsBackup(file.projects);
}
export async function flatProjectManifest(request){
    const a=Uint8Array.from(await request(FLAT_CMD.list,[],{timeout:12000,retries:1}));
    check(a[0]===1&&a[1]===0&&a[2]===27&&a.length===4+27*11,"FM1 did not return a valid flat project manifest");
    const objects=Array.from({length:27},(_,i)=>{
        const off=4+i*11,size=bkR32(a,off+1),crc=bkR32(a,off+6);
        check(a[off]===i&&size<=3648&&(!size?!crc:size>=1860),"Invalid flat project manifest object");
        return {slot:i,size,crc};
    });
    return {writable:a[3]===1,objects};
}
export async function captureFlatProjects(request,progress=()=>{}){
    const {objects}=await flatProjectManifest(request),projects=[];
    for(const {slot,size,crc} of objects){
        if(!size){projects.push(null);progress(slot+1,27);continue;}
        const data=new Uint8Array(size);
        for(let off=0;off<size;off+=256){
            const n=Math.min(256,size-off);
            const r=Uint8Array.from(await request(FLAT_CMD.get,[slot,...bkU32(off),n&127,n>>7],{timeout:4000,retries:1,match:a=>a[0]===slot&&a.length>=9&&bkR32(a,2)===off}));
            check(r[0]===slot&&r[1]===0&&bkR32(r,2)===off&&(r[7]|r[8]<<7)===n,"Invalid project GET reply");
            data.set(bkUnpack(r.slice(9),n),off);
        }
        check(bkCrc(data)===crc,"Project changed or was damaged during backup");
        projects.push(decodeFlatProject(data,slot).recordBytes);progress(slot+1,27);
    }
    const after=await flatProjectManifest(request);
    check(JSON.stringify(after.objects)===JSON.stringify(objects),"Project bank changed during backup; refresh");
    return flatProjectsBackup(projects);
}
export async function writeFlatProject(request,slot,raw){
    check(Number.isInteger(slot)&&slot>=0&&slot<27,"Invalid destination slot");
    const bytes=raw===null?new Uint8Array():Uint8Array.from(decodeFlatProject(raw,slot).recordBytes);
    const call=async args=>{
        const r=Uint8Array.from(await request(FLAT_CMD.put,args,{timeout:8000,retries:0}));
        check(r.length===3&&r[0]===args[0]&&r[1]===slot&&r[2]===0,"Project "+(slot+1)+" write rejected (code "+r[2]+")");
    };
    await call([0,slot,...bkU32(bytes.length),...bkU32(bkCrc(bytes))]);
    try{
        for(let off=0;off<bytes.length;off+=256)await call([1,slot,...bkU32(off),...bkPack(bytes.slice(off,off+256))]);
        await call([2,slot]);
    }catch(e){await call([3,slot]).catch(()=>{});throw e;}
}
export async function restoreFlatProjects(request,file,progress=()=>{}){
    const {projects}=readFlatProjects(file);
    const manifest=await flatProjectManifest(request);
    check(manifest.writable,"Project storage is read-only");
    for(let i=0;i<27;i++){
        const raw=projects[i];
        // Avoid rewriting already identical flash records.
        if(manifest.objects[i].size!==(raw?.length??0)||manifest.objects[i].crc!==bkCrc(raw??[]))
            await writeFlatProject(request,i,raw);
        progress(i+1,27);
    }
    const actual=await captureFlatProjects(request);
    check(JSON.stringify(actual.projects)===JSON.stringify(projects),"Restore verification failed; retain the offline backup");
    return actual;
}

export function flatProjectCollection(entries){
    check(Array.isArray(entries),"Invalid project collection");
    const unique=new Map();
    for(const entry of entries){
        const record=placeFlatProject(entry?.recordBytes??entry,0);
        unique.set(JSON.stringify(record),record);
    }
    return {format:"mashina-flat-project-collection",version:1,entries:[...unique.values()]};
}
export function importFlatProjectCollection(file){
    if(file?.format==="mashina-flat-projects")return flatProjectCollection(readFlatProjects(file).projects.filter(Boolean));
    check(file?.format==="mashina-flat-project-collection"&&file.version===1,"Unsupported project collection (legacy A–D archives are incompatible)");
    return flatProjectCollection(file.entries);
}
export function stageFlatProjectChanges(base,changes){
    const projects=readFlatProjects(base).projects.slice(),seen=new Set();
    for(const {slot,record} of changes){
        check(Number.isInteger(slot)&&slot>=0&&slot<27&&!seen.has(slot),"Duplicate or invalid project destination");
        seen.add(slot);projects[slot]=record===null?null:placeFlatProject(record,slot);
    }
    return flatProjectsBackup(projects);
}
export async function applyFlatProjectChanges(request,base,changes,progress=()=>{}){
    const expected=stageFlatProjectChanges(base,changes);
    const fresh=await captureFlatProjects(request);
    check(JSON.stringify(fresh)===JSON.stringify(readFlatProjects(base)),"Device changed since last inspection; refresh before writing");
    return restoreFlatProjects(request,expected,progress);
}
