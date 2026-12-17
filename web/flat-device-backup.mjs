/* SPDX-License-Identifier: GPL-3.0-only */
import {bkU32,bkR32,bkPack,bkUnpack,bkCrc} from "./fm1backup.js";
import {captureFlatProjects,readFlatProjects,restoreFlatProjects,decodeFlatProject,flatProjectManifest} from "./flat-projects-backup.mjs";
import {flatUserBank,stageFlatUserChanges,applyFlatUserChanges} from "./flat-user-backup.mjs";
import {captureUser,capability} from "./presets-library-sync.mjs";
const check=(ok,msg)=>{if(!ok)throw Error(msg);};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const CMD={list:107,get:108,put:109};
function stateBytes(raw,id){
    check(Array.isArray(raw)&&raw.every(x=>Number.isInteger(x)&&x>=0&&x<=255),"Invalid state bytes");
    if(id===0){
        const len=1856+(raw[6]|raw[7]<<8);
        check(raw.length===len||(raw.length===len+1&&raw[len]===255),"Invalid live state length");
        decodeFlatProject(raw.slice(0,len));
    }else check(raw.length>=600&&raw.length<=3840&&raw.slice(0,4).join(",")==="54,82,69,80","Invalid settings record");
    return raw.slice();
}
function stateObject(raw,id){const bytes=stateBytes(raw,id);return {bytes,crc:bkCrc(bytes)};}
export function validateFlatDevice(file){
    check(file?.format==="mashina-flat-device"&&file.version===1,"Not a compatible 27-project device backup");
    const bank=readFlatProjects({format:"mashina-flat-projects",version:1,projects:file.projects});
    const users=stageFlatUserChanges(file.userPresets,[]);
    const live=stateObject(file.live?.bytes,0),settings=stateObject(file.settings?.bytes,1);
    check(live.crc===file.live.crc&&settings.crc===file.settings.crc,"Device state checksum mismatch");
    return {format:file.format,version:1,projects:bank.projects,userPresets:users,live,settings};
}
async function captureState(request){
    const a=Uint8Array.from(await request(CMD.list,[],{timeout:10000,retries:1}));
    check(a.length===25&&a[0]===1&&a[1]===0&&a[2]===2,"FM1 state manifest unavailable");
    const result=[];
    for(let id=0;id<2;id++){
        const p=3+11*id,size=bkR32(a,p+1),crc=bkR32(a,p+6);
        check(a[p]===id&&size>0&&size<=3840,"Invalid state manifest");
        const b=new Uint8Array(size);
        for(let off=0;off<size;off+=256){
            const n=Math.min(256,size-off);
            const r=Uint8Array.from(await request(CMD.get,[id,...bkU32(off),n&127,n>>7],{timeout:5000,retries:1,match:x=>x.length>=9&&x[0]===id&&bkR32(x,2)===off}));
            check(r[0]===id&&!r[1]&&bkR32(r,2)===off&&(r[7]|r[8]<<7)===n,"Invalid live/settings GET");
            b.set(bkUnpack(r.slice(9),n),off);
        }
        check(bkCrc(b)===crc,"State changed during read; refresh");
        result.push(stateObject(Array.from(b),id));
    }
    return {live:result[0],settings:result[1]};
}
async function putState(request,id,obj,dry=false){
    const b=Uint8Array.from(obj.bytes);
    const call=async args=>{
        const r=Uint8Array.from(await request(CMD.put,args,{timeout:30000,retries:0}));
        check(r.length===3&&r[0]===args[0]&&r[1]===id&&!r[2],"FM1 rejected "+(id?"settings":"live state")+" (code "+r[2]+")");
    };
    await call([0,id,...bkU32(b.length),...bkU32(obj.crc)]);
    try{
        for(let off=0;off<b.length;off+=256)await call([1,id,...bkU32(off),...bkPack(b.slice(off,off+256))]);
        await call([dry?4:2,id]);
    }catch(e){await call([3,id]).catch(()=>{});throw e;}
}
export async function captureFlatDevice(request,progress=()=>{}){
    const cap=await capability(request);check(cap.slots===96&&!cap.writable,"Connect the flat-project MASHINA firmware");
    const projects=await captureFlatProjects(request,(n,t)=>progress("Projects",n,t));
    const userPresets=flatUserBank(await captureUser(request,(n,t)=>progress("USER",n,t)));
    progress("Live and settings",0,1);
    const state=await captureState(request);
    progress("Live and settings",1,1);
    return validateFlatDevice({format:"mashina-flat-device",version:1,projects:projects.projects,userPresets,...state});
}
export async function restoreFlatDevice(request,file,progress=()=>{}){
    const target=validateFlatDevice(file),cap=await flatProjectManifest(request);
    check(cap.writable,"Device is read-only");
    // Validate the state payload on the actual firmware before any write.
    await putState(request,1,target.settings,true);
    await putState(request,0,target.live,true);
    const before=await captureFlatDevice(request,progress);
    const userChanges=target.userPresets.flatMap((r,slot)=>eq(r,before.userPresets[slot])?[]:[{slot,record:r}]);
    if(userChanges.length)await applyFlatUserChanges(request,before.userPresets,userChanges,(n,t)=>progress("Writing USER",n,t));
    await restoreFlatProjects(request,{format:"mashina-flat-projects",version:1,projects:target.projects},(n,t)=>progress("Writing projects",n,t));
    // USER deletion can change favorites; project overwrite can detach live.
    const state=await captureState(request);
    if(!eq(state.settings,target.settings))await putState(request,1,target.settings);
    if(!eq(state.live,target.live)||!eq(state.settings,target.settings))await putState(request,0,target.live);
    const actual=await captureFlatDevice(request,progress);
    check(eq(actual,target),"Full device verification differs; retain backup and refresh. Do not retry automatically.");
    return actual;
}
