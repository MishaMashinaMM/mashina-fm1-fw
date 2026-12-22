import assert from "node:assert/strict";
import {bkCrc} from "../web/fm1backup.js";
import {encodeUsbFullBackup,decodeUsbFullBackup,MFB_HEADER,MFB_RECORDS} from "../web/usb-full-backup.mjs";
import {placeFlatProject} from "../web/flat-projects-backup.mjs";
const raw=new Uint8Array(1860);raw.set([70,80,67,49,1,0,4,0]);raw.fill(255,8,14);raw.set([84,69,83,84],14);raw[26]=127;raw[27]=6;
const covered=new Uint8Array(raw.length-4);covered.set(raw.slice(0,28));covered.set(raw.slice(32),28);
new DataView(raw.buffer).setUint32(28,bkCrc(covered),true);
const live=Array.from(raw).concat(255),settings=Array(648).fill(0);settings.splice(0,4,54,82,69,80);
const backup={format:"mashina-flat-device",version:1,projects:Array(27).fill(null),userPresets:Array(32).fill(null),
  live:{bytes:live,crc:bkCrc(live)},settings:{bytes:settings,crc:bkCrc(settings)}};
backup.projects[26]=placeFlatProject(raw,26);
const out=encodeUsbFullBackup(backup),v=new DataView(out.buffer);
assert.equal(MFB_HEADER,508);assert.equal(MFB_RECORDS,61);
assert.equal(String.fromCharCode(...out.slice(0,4)),"MFB1");
assert.equal(v.getUint32(4,true),1);assert.equal(v.getUint32(8,true),out.length);
assert.equal(v.getUint32(12,true),61);
assert.equal(v.getUint32(504,true),bkCrc(out.slice(0,504)));
let pos=MFB_HEADER;
for(const [i,r] of [...backup.userPresets,...backup.projects,settings,live].entries()){
  assert.equal(v.getUint32(16+i*8,true),r?.length??0);
  assert.equal(v.getUint32(20+i*8,true),bkCrc(r??[]));
  assert.deepEqual(Array.from(out.slice(pos,pos+(r?.length??0))),r??[]);
  pos+=r?.length??0;
}
assert.equal(pos,out.length);
const broken=structuredClone(backup);broken.live.bytes[10]^=1;
assert.throws(()=>encodeUsbFullBackup(broken));
assert.throws(()=>encodeUsbFullBackup({...backup,format:"sampler"}));
console.log("PASS: MFB1 header, record ordering, checksums, 27th project, detached live, and malformed JSON rejection");

assert.deepEqual(decodeUsbFullBackup(out),backup);
for(const offset of [0,8,504,508,out.length-1]){
    const bad=out.slice();bad[offset]^=1;assert.throws(()=>decodeUsbFullBackup(bad));
}
assert.throws(()=>decodeUsbFullBackup(out.slice(0,-1)));
console.log("PASS: MFB import round trip and damaged/truncated file rejection");
