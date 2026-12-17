import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
const {instance}=await WebAssembly.instantiate(readFileSync("build/emu/felucca.wasm"),{});
const e=instance.exports;
const advance=(n=4)=>{for(let i=0;i<n;i++)e.web_render(1024);};
e.web_nor_erase();e.web_boot();
assert.equal(e.web_flat_storage_ready(),1,"cold boot detects flash and commits FPS1 ownership before saving");
advance(180);
e.web_flat_set_attack(31);assert.equal(e.web_flat_save(0),0,"first project SAVE after cold boot");
e.web_flat_set_attack(99);assert.equal(e.web_flat_save(26),0);
assert.equal(e.web_flat_active(),26);
e.web_buttons(1<<11);advance(60);e.web_buttons(0);advance();
assert.equal(e.web_flat_recall_mode(),1,"hold REC enters live recall");
e.web_keys(1);advance();assert.equal(e.web_flat_active(),0);
assert.equal(e.web_flat_attack(),31);assert.equal(e.web_flat_local_key(0),255);
e.web_keys(0);advance();
e.web_keys(1<<26);advance();assert.equal(e.web_flat_active(),26);
assert.equal(e.web_flat_attack(),99);assert.equal(e.web_flat_local_key(26),255);
e.web_keys(0);advance();
e.web_keys(1<<8);advance();assert.equal(e.web_flat_active(),26,"empty key does not alter project");
e.web_keys(0);advance();
e.web_buttons(1<<11);advance(60);e.web_buttons(0);advance();
assert.equal(e.web_flat_recall_mode(),0,"hold REC exits live recall");
e.web_keys(1);advance();assert.notEqual(e.web_flat_local_key(0),255,"keyboard plays again");
e.web_keys(0);advance();
// Factory preset comparison survives project save/reload and ignores
// project-only mix adjustments. Test all factory FM6 sounds as well.
assert.equal(e.web_mpr_assign(0,32),0);
assert.equal(e.web_flat_modified(0),0,"unmodified factory sound");
const attack=e.web_flat_attack(),changed=attack===99?98:99;
e.web_flat_set_attack(changed);assert.equal(e.web_flat_modified(0),1);
assert.equal(e.web_flat_save(12),0);
e.web_flat_set_attack(attack);assert.equal(e.web_flat_modified(0),0,"reverting exact parameter clears star");
e.web_midi(0xcf,12,0);advance();
assert.equal(e.web_flat_attack(),changed);
assert.equal(e.web_flat_modified(0),1,"project recall does not reset preset baseline");
for(let i=0;i<96;i++){
    assert.equal(e.web_mpr_assign(0,32+i),0);
    assert.equal(e.web_flat_modified(0),0,"freshly loaded factory slot "+(i+33));
}
console.log("PASS: real panel events select projects 01 and 27; empty slot safe; no local notes during recall.");
