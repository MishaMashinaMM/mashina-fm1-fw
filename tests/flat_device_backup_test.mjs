import assert from "node:assert/strict";
import {bkU32,bkR32,bkPack,bkUnpack,bkCrc} from "../web/fm1backup.js";
import {captureFlatDevice,restoreFlatDevice,validateFlatDevice} from "../web/flat-device-backup.mjs";
const raw=new Uint8Array(1860);raw.set([70,80,67,49,1,0,4,0]);raw.fill(255,8,14);raw.set([84,69,83,84],14);raw[26]=127;raw[27]=6;
const covered=new Uint8Array(raw.length-4);covered.set(raw.slice(0,28));covered.set(raw.slice(32),28);
new DataView(raw.buffer).setUint32(28,bkCrc(covered),true);
let live=Uint8Array.from([...raw,255]),settings=new Uint8Array(640);settings.set([54,82,69,80]);
let staging=null,writes=0;
const request=async(cmd,a)=>{
 if(cmd===89)return [1,96,0];
 if(cmd===103)return [1,0,27,1,...Array.from({length:27},(_,i)=>[i,...bkU32(0),...bkU32(0)]).flat()];
 if(cmd===94)return [a[0],1];
 if(cmd===107)return [1,0,2,0,...bkU32(live.length),...bkU32(bkCrc(live)),1,...bkU32(settings.length),...bkU32(bkCrc(settings))];
 if(cmd===108){const [id]=a,off=bkR32(a,1),n=a[6]|a[7]<<7,b=id?settings:live;return [id,0,...bkU32(off),a[6],a[7],...bkPack(b.slice(off,off+n))];}
 assert.equal(cmd,109);const [op,id]=a;
 if(op===0)staging=new Uint8Array(bkR32(a,2));
 if(op===1){const off=bkR32(a,2),n=Math.min(256,staging.length-off);staging.set(bkUnpack(a.slice(7),n),off);}
 if(op===2){if(id)settings=staging;else live=staging;writes++;}
 return [op,id,0];
};
const backup=await captureFlatDevice(request);
assert.deepEqual(validateFlatDevice(backup),backup);
settings[100]=3;live=raw.slice();
assert.deepEqual(await restoreFlatDevice(request,backup),backup);
assert.equal(writes,2);
await restoreFlatDevice(request,backup);assert.equal(writes,2);
const corrupt=structuredClone(backup);corrupt.settings.bytes[100]^=1;
await assert.rejects(restoreFlatDevice(request,corrupt),/checksum/);
assert.equal(writes,2);
console.log("PASS: complete device backup, detached live state, state validation and verified restore");
