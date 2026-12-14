// Real storage controller, isolated in-memory FS/transaction fixtures. No browser,
// actual IndexedDB, game or native writer. No dependencies beyond Node built-ins.
const assert=require('node:assert/strict');
const vm=require('node:vm');
const fs=require('node:fs');
const path=require('node:path');
const {webcrypto}=require('node:crypto');
const source=fs.readFileSync(path.join(__dirname,'../web/user-storage.js'),'utf8');
const root='/nfs3-storage-test-720',config='/game/fedata/config/config.dat';
const backend={records:new Map(),fail:false,holdNext:false};
const clone=e=>({...e,contents:e.contents?.slice(),timestamp:new Date(e.timestamp)});

function session() {
    const files=new Map(),dirs=new Map(),events=[];
    const FS={
        mkdirTree(p){while(p){dirs.set(p,{mode:0x4000,timestamp:new Date()});p=p.slice(0,p.lastIndexOf('/'));}},
        analyzePath(p){return {exists:files.has(p)||dirs.has(p)};},
        mount(){},isFile:m=>(m&0xf000)===0x8000,isDir:m=>(m&0xf000)===0x4000,
        readFile(p){assert.ok(files.has(p),p);return files.get(p).contents.slice();},
        writeFile(p,b){files.set(p,{mode:0x8000,timestamp:new Date(),contents:typeof b==='string'?new TextEncoder().encode(b):b.slice()});},
        unlink:p=>files.delete(p),utime(p,a,m){files.get(p).timestamp=new Date(m);},
        syncfs(populate,callback){queueMicrotask(()=>{
            const commit=()=>{
            if(backend.fail && !populate){backend.fail=false;callback(Error('Controlled transaction failure'));return;}
            if(populate) for(const [p,e] of backend.records) (FS.isFile(e.mode)?files:dirs).set(p,clone(e));
            else backend.records=new Map([...dirs,...files].filter(([p])=>p.startsWith(root+'/')).map(([p,e])=>[p,clone(e)]));
            callback(null);};
            if(!populate && backend.holdNext){backend.holdNext=false;backend.release=commit;backend.reached();}
            else commit();
        });}
    };
    const db={transaction(){
        const tx={};
        tx.objectStore=()=>({openCursor(){
            const values=[...backend.records];let index=0;const req={};
            const next=()=>queueMicrotask(()=>{
                req.result=index<values.length?{key:values[index][0],value:clone(values[index++][1]),continue:next}:null;
                req.onsuccess();if(!req.result)tx.oncomplete();
            });next();return req;
        }});
        return tx;
    }};
    const context=vm.createContext({Uint8Array,DataView,TextDecoder,Date,Map,Set,Promise,JSON,
        crypto:webcrypto,indexedDB:{},setTimeout,clearTimeout,
        navigator:{locks:{request:async(name,options,fn)=>fn({})},storage:{persisted:async()=>false}}});
    vm.runInContext(source,context);
    const storage=context.createNfsUserStorage({FS,IDBFS:{DB_STORE_NAME:'FILE_DATA',getDB:(r,cb)=>cb(null,db)}},{root,changed:info=>events.push({...info})});
    return {FS,storage,events};
}
function payload(w,h,fog=1){
    const b=new Uint8Array(0x20f0),v=new DataView(b.buffer);
    v.setUint32(0x1694,fog,true);v.setUint32(0,0x20f0,true);v.setUint16(0xd8,w,true);v.setUint16(0xda,h,true);
    v.setUint32(0x16a4,w,true);v.setUint32(0x16a8,h,true);v.setUint32(0x16ac,16,true);return b;
}

(async()=>{
    for(const [w,h] of [[640,480],[856,480],[1280,720],[1920,1080],[2560,1440],[3840,2160],[800,600],[1920,1080],[1280,720]]) {
        let s=session();assert.equal(await s.storage.initialize(),true);
        s.FS.mkdirTree('/game/fedata/config');s.FS.writeFile(config,payload(w,h));
        s.storage.fileClosed(config);assert.equal(await s.storage.flush(),true);
        assert.equal(s.storage.info().state,'ready');await s.storage.dispose();
        s=session();assert.equal(await s.storage.initialize(),true);
        assert.deepEqual(s.FS.readFile(config),payload(w,h));await s.storage.dispose();
    }
    const s=session();assert.equal(await s.storage.initialize(),true);
    const previous=s.FS.readFile(config);
    s.FS.writeFile(config,payload(640,480));backend.fail=true;s.storage.fileClosed(config);
    assert.equal(await s.storage.flush(),false);assert.equal(s.storage.info().state,'save-error');
    assert.deepEqual(backend.records.get(root+'/files/fedata/config/config.dat').contents,previous);
    assert.equal(await s.storage.retry(),true);await s.storage.dispose();
    await checkFogPreferences();
    for(const level of [0,1,2,3]) {
        backend.records=new Map();let s=session();await s.storage.initialize();
        const bytes=payload(1280,720);new DataView(bytes.buffer).setUint32(0xe8,level,true);
        s.FS.writeFile(config,bytes);s.storage.fileClosed(config);assert.equal(await s.storage.flush(),true);await s.storage.dispose();
        s=session();assert.equal(await s.storage.initialize(),true);
        assert.deepEqual(s.FS.readFile(config),bytes);await s.storage.dispose();
    }
    console.log('VIEW-DISTANCE-STORAGE-PASS: all four native ordinals preserved byte-for-byte through controlled commit/restore.');
    console.log('STORAGE-CONTROLLER-PASS: existing config validation, close snapshots, hashes/manifest, commit/restore of 640/800/856/720/1080/1440/2160 preferences, explicit failure/retry.');
    console.log('Controlled memory/transaction fixtures only; actual Safari IndexedDB durability, game writer and reload retention remain manual.');
})().catch(e=>{console.error(e);process.exitCode=1;});

async function checkFogPreferences() {
    const manifest=root+'/manifest.json';
    const readManifest=()=>JSON.parse(new TextDecoder().decode(backend.records.get(manifest).contents));
    function downgrade() {
        const old=readManifest();old.schema=1;delete old.preferences;
        backend.records.get(manifest).contents=new TextEncoder().encode(JSON.stringify(old));
    }
    for(const flag of [0,1,42]) {
        backend.records=new Map();let s=session();await s.storage.initialize();
        assert.equal(s.storage.setFogLevel('high'),true);await s.storage.flush();
        s.FS.writeFile(config,payload(1280,720,flag));s.storage.fileClosed(config);
        s.FS.writeFile('/game/fedata/save/probe.kot',payload(800,600,flag));s.storage.fileClosed('/game/fedata/save/probe.kot');
        await s.storage.flush();await s.storage.dispose();downgrade();
        const before=backend.records.get(root+'/files/fedata/save/probe.kot').contents.slice();
        if(flag===0)backend.fail=true; // Failed migration preserves remote v1.
        s=session();assert.equal(await s.storage.initialize(),true);
        assert.equal(s.storage.info().fogLevel,flag===0?'off':'original');
        if(flag===0){assert.equal(readManifest().schema,1);assert.equal(s.storage.info().state,'save-error');assert.equal(await s.storage.retry(),true);}
        assert.equal(readManifest().schema,2);
        assert.deepEqual(s.FS.readFile(config),payload(1280,720,flag));
        assert.deepEqual(backend.records.get(root+'/files/fedata/save/probe.kot').contents,before);
        await s.storage.dispose();
    }
    backend.records=new Map();let absent=session();await absent.storage.initialize();
    absent.storage.setFogLevel('high');await absent.storage.flush();await absent.storage.dispose();downgrade();
    absent=session();assert.equal(await absent.storage.initialize(),true);assert.equal(absent.storage.info().fogLevel,'original');await absent.storage.dispose();
    backend.records=new Map();let s=session();await s.storage.initialize();
    assert.equal(s.storage.info().fogLevel,'original');
    for(const level of ['medium','high','extreme','off','original']) {
        assert.equal(s.storage.setFogLevel(level),true);assert.equal(await s.storage.flush(),true);
        assert.equal(readManifest().preferences.fogLevel,level);await s.storage.dispose();
        s=session();assert.equal(await s.storage.initialize(),true);
        assert.equal(s.storage.info().fogLevel,level);assert.equal(s.storage.info().committedFogLevel,level);
    }
    for(const invalid of ['invalid',2,null,'High'])assert.equal(s.storage.setFogLevel(invalid),false);
    assert.equal(s.storage.info().fogLevel,'original');
    let reached;const held=new Promise(resolve=>{reached=resolve;});
    backend.holdNext=true;backend.reached=reached;
    s.storage.setFogLevel('medium');const saving=s.storage.flush();await held;
    assert.equal(s.storage.info().state,'saving');assert.equal(s.storage.info().committedFogLevel,'original');
    s.storage.setFogLevel('high');assert.equal(s.storage.info().committedFogLevel,'original');
    assert.equal(readManifest().preferences.fogLevel,'original');
    backend.release();assert.equal(await saving,true);
    assert.equal(readManifest().preferences.fogLevel,'high');assert.equal(s.storage.info().committedFogLevel,'high');
    backend.fail=true;s.storage.setFogLevel('off');assert.equal(await s.storage.flush(),false);
    assert.equal(readManifest().preferences.fogLevel,'high');assert.equal(s.storage.info().committedFogLevel,'high');
    assert.equal(s.storage.info().preferencePending,true);assert.equal(await s.storage.retry(),true);
    assert.equal(readManifest().preferences.fogLevel,'off');await s.storage.dispose();
    backend.records.get(manifest).contents=new TextEncoder().encode(JSON.stringify({...readManifest(),preferences:{fogLevel:'invalid'}}));
    const preserved=backend.records.get(manifest).contents.slice();s=session();
    assert.equal(await s.storage.initialize(),false);assert.equal(s.storage.info().state,'blocked');
    assert.deepEqual(backend.records.get(manifest).contents,preserved);
    assert.equal(s.storage.temporary(),true);assert.equal(s.storage.setFogLevel('medium'),true);
    assert.deepEqual(backend.records.get(manifest).contents,preserved);await s.storage.dispose();
    // An unrelated unchanged packaged baseline cannot clear an unsaved preference.
    backend.records=new Map();s=session();const records=new Uint8Array(0x4197c);new DataView(records.buffer).setUint32(0,0x10,true);
    s.FS.writeFile('/game/fedata/stats/records.dat',records);await s.storage.initialize();
    backend.fail=true;s.storage.setFogLevel('high');assert.equal(await s.storage.flush(),false);
    s.storage.fileClosed('/game/fedata/stats/records.dat');assert.equal(s.storage.info().state,'save-error');
    assert.equal(s.storage.info().preferencePending,true);assert.equal(await s.storage.retry(),true);await s.storage.dispose();
    console.log('FOG-STORAGE-PASS: default, v1 Off/On/unknown migration, preserved native payloads, failed migration/retry, five levels restore, invalid schema/value, held transaction and concurrent edits.');
}
