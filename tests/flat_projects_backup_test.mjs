import assert from "node:assert/strict";
import {bkCrc,bkU32,bkR32,bkPack,bkUnpack} from "../web/fm1backup.js";
import {FLAT_CMD,decodeFlatProject,flatProjectsBackup,captureFlatProjects,restoreFlatProjects,placeFlatProject,flatProjectCollection,importFlatProjectCollection,stageFlatProjectChanges,applyFlatProjectChanges} from "../web/flat-projects-backup.mjs";
const raw=new Uint8Array(1860);
raw.set([70,80,67,49,1,26,4,0]);raw.fill(255,8,14);raw.set([84,69,83,84],14);raw[26]=127;raw[27]=6;
const covered=new Uint8Array(raw.length-4);covered.set(raw.slice(0,28));covered.set(raw.slice(32),28);
new DataView(raw.buffer).setUint32(28,bkCrc(covered),true);
assert.equal(decodeFlatProject(raw,26).name,"TEST");
assert.throws(()=>decodeFlatProject(raw,0),/slot/);
const damaged=raw.slice();damaged[100]^=1;assert.throws(()=>decodeFlatProject(damaged,26),/checksum/);
let slots=Array(27).fill(null),writes=0,staged=null;
const request=async(cmd,a)=>{
 if(cmd===FLAT_CMD.list)return [1,0,27,1,...slots.flatMap((r,i)=>[i,...bkU32(r?.length??0),...bkU32(bkCrc(r??[]))])];
 if(cmd===FLAT_CMD.get){const i=a[0],off=bkR32(a,1),n=a[6]|a[7]<<7;return [i,0,...bkU32(off),a[6],a[7],...bkPack(slots[i].slice(off,off+n))];}
 assert.equal(cmd,FLAT_CMD.put);const [op,i]=a;
 if(op===0)staged=new Uint8Array(bkR32(a,2));
 if(op===1){const off=bkR32(a,2),n=Math.min(256,staged.length-off);staged.set(bkUnpack(a.slice(7),n),off);}
 if(op===2){slots[i]=staged.length?staged:null;writes++;}
 return [op,i,0];
};
const target=Array(27).fill(null);target[26]=Array.from(raw);
const file=flatProjectsBackup(target);
assert.deepEqual(await restoreFlatProjects(request,file),file);
assert.equal(writes,1);
assert.deepEqual(await captureFlatProjects(request),file);
await restoreFlatProjects(request,file);assert.equal(writes,1);
await assert.rejects(restoreFlatProjects(request,{...file,projects:Array(27).fill([])}));
assert.equal(writes,1);
console.log("PASS: flat browser archive geometry, CRC, chunked restore, read-back verification, unchanged-slot skip");

const moved=placeFlatProject(raw,0,"RENAMED");
assert.equal(decodeFlatProject(moved,0).name,"RENAMED");
assert.deepEqual(moved.slice(32),Array.from(raw.slice(32)));
assert.equal(flatProjectCollection([raw,placeFlatProject(raw,0)]).entries.length,1);
assert.equal(importFlatProjectCollection(file).entries.length,1);
assert.throws(()=>placeFlatProject(raw,27),/destination/);
assert.throws(()=>placeFlatProject(raw,0,"INVALID LONG NAME"),/printable/);
const arrangement=stageFlatProjectChanges(file,[{slot:0,record:raw},{slot:26,record:null}]);
assert.equal(decodeFlatProject(arrangement.projects[0],0).name,"TEST");
assert.equal(arrangement.projects[26],null);
assert.deepEqual(await applyFlatProjectChanges(request,file,[{slot:0,record:raw},{slot:26,record:null}]),arrangement);
const oldWrites=writes;
await assert.rejects(applyFlatProjectChanges(request,file,[{slot:1,record:raw}]),/changed since/);
assert.equal(writes,oldWrites);
console.log("PASS: rename/rebase preserves sound data, offline deduplication, selective arrangement writes and stale-device protection");
