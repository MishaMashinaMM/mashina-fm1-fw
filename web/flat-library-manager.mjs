/* SPDX-License-Identifier: GPL-3.0-only */
import {connectLibraryMidi} from "./presets-library-midi.mjs";
import {captureUser,capability,libraryBackupFile} from "./presets-library-sync.mjs";
import {decodeRecord} from "./presets-library-codec.mjs";
import {captureFlatProjects,flatProjectManifest,decodeFlatProject,placeFlatProject,flatProjectCollection,importFlatProjectCollection,readFlatProjects,stageFlatProjectChanges,applyFlatProjectChanges} from "./flat-projects-backup.mjs";
import {flatUserRecord,flatUserBank,userCollection,importUserCollection,applyFlatUserChanges,renameSoundRecord} from "./flat-user-backup.mjs";
import {captureFlatDevice,restoreFlatDevice,validateFlatDevice} from "./flat-device-backup.mjs";
import {encodeUsbFullBackup,decodeUsbFullBackup} from "./usb-full-backup.mjs";
const $=id=>document.getElementById(id),equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b),number=(i,n=2)=>String(i).padStart(n,"0");
let dev=null,busy=false,base=null,users=null,writable=false,queue=new Map(),collection=[],picked=-1,factory=[];
let userQueue=new Map(),userRecords=[],userPicked=-1,fullSource=null;
const status=(msg,error=false)=>{$("status").textContent=msg;$("status").dataset.state=error?"error":"ok";};
function downloadBlob(name,blob){
    const url=URL.createObjectURL(blob),a=document.createElement("a");
    a.href=url;a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(url),2000);
}
function download(name,value){downloadBlob(name,new Blob([JSON.stringify(value,null,2)],{type:"application/json"}));}
function tab(name){
    for(const b of document.querySelectorAll("[data-tab]"))b.setAttribute("aria-selected",String(b.dataset.tab===name));
    for(const s of document.querySelectorAll("section[id^=tab-]"))s.hidden=s.id!=="tab-"+name;
}
for(const b of document.querySelectorAll("[data-tab]"))b.onclick=()=>tab(b.dataset.tab);
function button(label,fn,disabled=false){const b=document.createElement("button");b.textContent=label;b.disabled=disabled;b.onclick=fn;return b;}
function td(row,value){const c=document.createElement("td");if(typeof value==="string")c.textContent=value;else c.append(value);row.append(c);return c;}
function addCollection(raw){collection=flatProjectCollection([...collection,...raw]).entries;picked=-1;}
function nextAt(i){return queue.has(i)?queue.get(i):base?.projects[i]??null;}
function stage(i,raw){
    if(!base)throw Error("Connect FM1 before staging destination changes");
    const next=raw===null?null:placeFlatProject(raw,i);
    if(equal(next,base.projects[i]))queue.delete(i);else queue.set(i,next);
}
function currentArrangement(){return stageFlatProjectChanges(base,[...queue].map(([slot,record])=>({slot,record})));}
function userAt(i){return userQueue.has(i)?userQueue.get(i):users?.[i]??null;}
function stageUser(i,raw){
    if(!users)throw Error("Read USER slots first");
    const r=raw===null?null:flatUserRecord(raw);
    if(equal(r,users[i]))userQueue.delete(i);else userQueue.set(i,r);
}
function addUserRecords(records){userRecords=userCollection([...userRecords,...records]);userPicked=-1;}
function renderUser(){
    $("user-refresh").disabled=busy||!dev;
    $("user-add-factory").disabled=busy||!factory.length;$("user-add-device").disabled=busy||!users;
    $("user-save-collection").disabled=busy||!userRecords.length;$("user-import").disabled=busy;
    $("user-place").disabled=busy||!users||userPicked<0;$("user-remove").disabled=busy||userPicked<0;
    $("user-apply").disabled=busy||!dev||!writable||!users||!userQueue.size;
    $("user-clear").disabled=busy||!userQueue.size;
    $("user-queue-info").textContent=userQueue.size?userQueue.size+" staged USER change(s). Saved projects are unaffected.":"No changes staged.";
    const ur=$("user-rows");ur.replaceChildren();
    for(let i=0;i<32;i++){
        const row=document.createElement("tr"),r=userAt(i),p=r&&decodeRecord(r);
        td(row,number(i+1,3));const c=td(row,p?p.name+" · "+p.engine:users?"Empty":"Not inspected");
        if(userQueue.has(i)){c.classList.add("pending");c.textContent="→ "+c.textContent;}
        const actions=document.createElement("div");actions.className="row";
        actions.append(button("Rename",()=>{const name=prompt("Preset name (1–12 characters)",p.name);if(name!==null)try{stageUser(i,renameSoundRecord(r,name));render();}catch(e){status(e.message,true);}},busy||!p),
            button("Clear",()=>{stageUser(i,null);render();},busy||!p),
            button("Undo",()=>{userQueue.delete(i);render();},busy||!userQueue.has(i)));
        td(row,actions);
        row.draggable=!!p&&!busy;
        row.ondragstart=e=>e.dataTransfer.setData("text/plain","user-slot:"+i);
        row.ondragover=e=>{if(users&&!busy)e.preventDefault();};
        row.ondrop=e=>{e.preventDefault();if(!users||busy)return;try{
            const [kind,n]=e.dataTransfer.getData("text/plain").split(":"),j=Number(n);
            if(kind==="user-slot"&&Number.isInteger(j)&&j>=0&&j<32&&j!==i){const a=userAt(j),b=userAt(i);if(a){stageUser(i,a);stageUser(j,b);}}
            else if(kind==="user-collection"&&userRecords[j])stageUser(i,userRecords[j]);
            render();
        }catch(err){status(err.message,true);}};
        ur.append(row);
    }
    const list=$("user-collection");list.replaceChildren();const query=$("user-search").value.trim().toLowerCase();
    userRecords.forEach((r,i)=>{const p=decodeRecord(r);if(query&&!p.name.toLowerCase().includes(query))return;
        const b=button(p.name+" · "+p.engine,()=>{userPicked=i;render();},busy);
        if(i===userPicked)b.classList.add("selected");b.draggable=!busy;b.ondragstart=e=>e.dataTransfer.setData("text/plain","user-collection:"+i);list.append(b);
    });
}
function render(){
    $("connection").textContent=dev?dev.name+(writable?" · Writable":" · Read-only"):"Disconnected";
    $("connect").disabled=busy||!!dev;$("disconnect").disabled=busy||!dev;
    $("project-refresh").disabled=busy||!dev;
    $("full-export").disabled=busy||!dev||!base;
    $("full-import").disabled=busy;
    $("full-usb-export").disabled=busy||!fullSource;
    $("full-json-export").disabled=busy||!fullSource;
    $("full-restore").disabled=busy||!dev||!writable||!base||!fullSource||!!queue.size||!!userQueue.size;
    $("full-summary").textContent=fullSource?fullSource.projects.filter(Boolean).length+" projects · "+fullSource.userPresets.filter(Boolean).length+" USER presets · live state and settings":"No backup selected.";
    for(const id of ["project-export","backup-export","collection-capture"])$(id).disabled=busy||!base;
    $("project-stage-export").disabled=busy||!base||!queue.size;
    $("user-export").disabled=busy||!users;$("library-export").disabled=busy||!factory.length;
    $("project-count").textContent=base?base.projects.filter(Boolean).length+" / 27 saved":"Not inspected";
    const rows=$("project-rows");rows.replaceChildren();
    for(let i=0;i<27;i++){
        const row=document.createElement("tr"),raw=nextAt(i),p=raw&&decodeFlatProject(raw,i);
        td(row,number(i+1));const label=document.createElement("div");
        const title=document.createElement("strong");title.textContent=p?p.name||"Unnamed":base?"Empty":"Not inspected";
        const details=document.createElement("div");details.className="fine";details.textContent=p?p.tracks.map((t,k)=>"T"+(k+1)+": "+(t.name||"—")).join(" · "):"";
        label.append(title,details);if(queue.has(i)){label.classList.add("pending");title.textContent="→ "+title.textContent;}
        td(row,label);
        const action=document.createElement("div");action.className="row";
        action.append(button("Rename",()=>{const name=prompt("Project name (1–12 characters)",p.name);if(name===null)return;try{stage(i,placeFlatProject(raw,i,name));render();}catch(e){status(e.message,true);}},busy||!p),
        button("Clear",()=>{stage(i,null);render();},busy||!p),
        button("Undo",()=>{queue.delete(i);render();},busy||!queue.has(i)));
        td(row,action);
        row.draggable=!!p&&!busy;
        row.ondragstart=e=>e.dataTransfer.setData("text/plain","slot:"+i);
        row.ondragover=e=>{if(!busy&&base)e.preventDefault();};
        row.ondrop=e=>{e.preventDefault();if(busy||!base)return;try{
            const [kind,n]=e.dataTransfer.getData("text/plain").split(":"),source=Number(n);
            if(kind==="slot"&&Number.isInteger(source)&&source>=0&&source<27&&source!==i){
                const a=nextAt(source),b=nextAt(i);if(a){stage(i,a);stage(source,b);}
            }else if(kind==="collection"&&collection[source])stage(i,collection[source]);
            render();
        }catch(err){status(err.message,true);}};
        rows.append(row);
    }
    const list=$("collection-list");list.replaceChildren();
    const query=$("project-search").value.trim().toLowerCase();
    for(let i=0;i<collection.length;i++){
        const p=decodeFlatProject(collection[i]);if(query&&!p.name.toLowerCase().includes(query))continue;
        const b=button(p.name||"Unnamed project",()=>{picked=i;render();},busy);
        if(i===picked)b.classList.add("selected");
        b.draggable=!busy;b.ondragstart=e=>e.dataTransfer.setData("text/plain","collection:"+i);
        list.append(b);
    }
    $("collection-count").textContent=collection.length+" offline projects";
    $("collection-export").disabled=busy||!collection.length;
    $("place").disabled=busy||!base||picked<0;$("remove").disabled=busy||picked<0;
    $("apply").disabled=busy||!dev||!writable||!base||!queue.size;$("clear").disabled=busy||!queue.size;
    $("queue-info").textContent=queue.size?queue.size+" staged slot change(s). No flash writes until confirmed.":"No changes staged.";
    for(const id of ["project-import","bank-import"])$(id).disabled=busy;
    renderUser();
    const lr=$("library-rows");lr.replaceChildren();const q=$("library-search").value.trim().toLowerCase();
    for(let i=0;i<factory.length;i++){const p=decodeRecord(factory[i]);if(q&&!p.name.toLowerCase().includes(q))continue;const row=document.createElement("tr");td(row,number(i+33,3));td(row,p.name);td(row,String(p.engine));lr.append(row);}
}
async function run(fn){
    if(busy)return;busy=true;render();
    try{await fn();}catch(e){status(e.message,true);}finally{busy=false;render();}
}
async function inspect(connection){
    const cap=await capability(connection.request);
    if(cap.slots!==96||cap.writable)throw Error("Connect the new flat-project MASHINA firmware");
    const manifest=await flatProjectManifest(connection.request);
    const projects=await captureFlatProjects(connection.request,(n,total)=>status("Reading projects "+n+"/"+total));
    const u=await captureUser(connection.request,(n,total)=>status("Reading USER "+n+"/"+total));
    if(!connection.connected||dev!==connection)throw Error("Connection lost");
    base=projects;users=flatUserBank(u);writable=manifest.writable;queue.clear();userQueue.clear();
    status("Device projects and USER presets verified. Factory LIBRARY is read-only.");
}
function disconnect(){
    dev?.close();dev=null;writable=false;base=null;users=null;queue.clear();userQueue.clear();render();
}
$("connect").onclick=()=>run(async()=>{
    let c;c=await connectLibraryMidi({onDisconnect:()=>{if(dev===c){disconnect();status("Disconnected. Refresh before any further writes.",true);}}});
    dev=c;try{await inspect(c);}catch(e){disconnect();throw e;}
});
$("disconnect").onclick=()=>{if(!(queue.size||userQueue.size)||confirm("Discard staged changes and disconnect?")){disconnect();status("Disconnected.");}};
$("project-refresh").onclick=()=>{if(!(queue.size||userQueue.size)||confirm("Discard staged changes and refresh?"))run(async()=>{base=null;writable=false;queue.clear();await inspect(dev);});};
for(let i=0;i<27;i++){const o=document.createElement("option");o.value=i;o.textContent=number(i+1);$("destination").append(o);}
$("place").onclick=()=>{try{stage(Number($("destination").value),collection[picked]);render();}catch(e){status(e.message,true);}};
$("remove").onclick=()=>{if(picked>=0){collection.splice(picked,1);picked=-1;render();}};
$("clear").onclick=()=>{queue.clear();render();};
$("project-search").oninput=render;$("library-search").oninput=render;
$("collection-capture").onclick=()=>{addCollection(base.projects.filter(Boolean));render();};
$("collection-export").onclick=()=>download("mashina-project-collection.json",flatProjectCollection(collection));
$("project-export").onclick=$("backup-export").onclick=()=>download("mashina-projects-27.json",base);
$("project-stage-export").onclick=()=>download("mashina-projects-arrangement.json",currentArrangement());
$("user-export").onclick=()=>download("mashina-user-presets.json",libraryBackupFile(users.flatMap((r,slot)=>r?[{slot,...decodeRecord(r)}]:[]),"user",32));
$("library-export").onclick=()=>download("mashina-factory-presets.json",libraryBackupFile(factory.map((r,slot)=>({slot,...decodeRecord(r)})),"library",96));
function input(id,fn){$(id).onchange=e=>{const file=e.target.files?.[0];e.target.value="";if(file)run(async()=>fn(JSON.parse(await file.text())));};}
for(let i=0;i<32;i++){const o=document.createElement("option");o.value=i;o.textContent=number(i+1,3);$("user-destination").append(o);}
$("user-search").oninput=render;
$("user-add-factory").onclick=()=>{addUserRecords(factory);render();};
$("user-add-device").onclick=()=>{addUserRecords(users.filter(Boolean));render();};
$("user-save-collection").onclick=()=>download("mashina-user-collection.json",{format:"mashina-user-collection",version:1,records:userRecords});
$("user-place").onclick=()=>{try{stageUser(Number($("user-destination").value),userRecords[userPicked]);render();}catch(e){status(e.message,true);}};
$("user-remove").onclick=()=>{if(userPicked>=0){userRecords.splice(userPicked,1);userPicked=-1;render();}};
$("user-clear").onclick=()=>{userQueue.clear();render();};
$("user-refresh").onclick=()=>{if(!userQueue.size||confirm("Discard staged USER changes and refresh?"))run(async()=>{users=null;userQueue.clear();users=flatUserBank(await captureUser(dev.request));status("USER slots refreshed.");});};
input("user-import",file=>{addUserRecords(importUserCollection(file));status("Preset collection imported. Select a USER destination.");});
$("user-apply").onclick=()=>{if(!confirm("Write "+userQueue.size+" USER slot change(s)? Saved project sounds will remain unchanged."))return;
    run(async()=>{const c=dev,old=users,changes=[...userQueue].map(([slot,record])=>({slot,record}));
        try{const after=await applyFlatUserChanges(c.request,old,changes,(n,total)=>status("Writing USER "+n+"/"+total));
            if(dev!==c||!c.connected)throw Error("Connection lost");users=after;userQueue.clear();status("USER changes written and verified. Projects unchanged.");
        }catch(e){users=null;userQueue.clear();writable=false;throw Error(e.message+" — Refresh device data before another write.");}
    });
};
const fullProgress=(phase,n,total)=>status(phase+" "+n+"/"+total);
$("full-export").onclick=()=>run(async()=>{
    const c=dev,full=await captureFlatDevice(c.request,fullProgress);
    if(dev!==c||!c.connected)throw Error("Connection lost");
    fullSource=full;download("mashina-complete-device.json",full);status("Complete device backup saved. Staged edits are not included.");
});
$("full-usb-export").onclick=()=>run(()=>{
    const bytes=encodeUsbFullBackup(fullSource);
    downloadBlob("MASHINA.MFB",new Blob([bytes],{type:"application/octet-stream"}));
    status("USB backup exported. Copy the .MFB file into the MASHINA folder on a FAT32 stick.");
});
$("full-import").onchange=e=>{
    const file=e.target.files?.[0];e.target.value="";
    if(file)run(async()=>{
        fullSource=/\.mfb$/i.test(file.name)?decodeUsbFullBackup(new Uint8Array(await file.arrayBuffer())):validateFlatDevice(JSON.parse(await file.text()));
        status("Complete backup validated. Review before restoring.");
    });
};
$("full-json-export").onclick=()=>run(()=>{
    download("mashina-complete-device.json",fullSource);status("Selected backup saved as JSON.");
});
$("full-restore").onclick=()=>{if(!confirm("Replace the device's USER presets, projects, settings and live performance? Save the current complete backup first."))return;
    run(async()=>{const c=dev;writable=false;
        try{const after=await restoreFlatDevice(c.request,fullSource,fullProgress);
            if(dev!==c||!c.connected)throw Error("Connection lost");
            base=readFlatProjects({format:"mashina-flat-projects",version:1,projects:after.projects});users=after.userPresets;writable=true;
            status("Complete device restored and verified.");
        }catch(e){base=users=null;throw Error(e.message+" — Refresh before writing again. Keep your backup.");}
    });
};
input("project-import",file=>{addCollection(importFlatProjectCollection(file).entries);status("Offline projects imported. Select a destination or drag to a device slot.");});
input("bank-import",file=>{const bank=readFlatProjects(file);if(!base)throw Error("Connect FM1 before staging a complete bank restore");
    if(!confirm("Stage all 27 positions, including empty-slot clears? No device writes yet."))return;
    queue.clear();bank.projects.forEach((r,i)=>stage(i,r));tab("projects");status("Review staged project bank restoration before writing.");
});
$("apply").onclick=()=>{if(!confirm("Write "+queue.size+" project slot change(s)? Save a backup first if needed. Do not disconnect USB."))return;
    run(async()=>{const c=dev,before=base,changes=[...queue].map(([slot,record])=>({slot,record}));
        try{
            const after=await applyFlatProjectChanges(c.request,before,changes,(n,total)=>status("Writing project slots "+n+"/"+total));
            if(dev!==c||!c.connected)throw Error("Connection lost");
            base=after;queue.clear();status("Project changes written and verified.");
        }catch(e){base=null;writable=false;queue.clear();throw Error(e.message+" — Refresh device data before another write. Keep your offline backup.");}
    });
};
window.addEventListener("beforeunload",e=>{if(busy||queue.size||userQueue.size){e.preventDefault();e.returnValue="";}else dev?.close();});
render();
(async()=>{try{const r=await fetch("./factory-final-library.json");if(!r.ok)throw Error("Factory catalog unavailable");const j=await r.json();if(j.records.length!==96)throw Error("Invalid factory geometry");factory=j.records.map(r=>decodeRecord(r).recordBytes);render();}catch(e){status(e.message,true);}})();
