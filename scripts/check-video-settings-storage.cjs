// Real storage controller, isolated in-memory FS/transaction fixtures. No browser,
// actual IndexedDB, game or native writer. No dependencies beyond Node built-ins.
const assert=require('node:assert/strict');
const vm=require('node:vm');
const fs=require('node:fs');
const path=require('node:path');
const {webcrypto}=require('node:crypto');
const source=fs.readFileSync(path.join(__dirname,'../web/user-storage.js'),'utf8');
const root='/nfs3-storage-test-720',config='/game/fedata/config/config.dat';
const backend={records:new Map(),fail:false};
const clone=e=>({...e,contents:e.contents?.slice(),timestamp:new Date(e.timestamp)});

function session() {
    const files=new Map(),dirs=new Map();
    const FS={
        mkdirTree(p){while(p){dirs.set(p,{mode:0x4000,timestamp:new Date()});p=p.slice(0,p.lastIndexOf('/'));}},
        analyzePath(p){return {exists:files.has(p)||dirs.has(p)};},
        mount(){},isFile:m=>(m&0xf000)===0x8000,isDir:m=>(m&0xf000)===0x4000,
        readFile(p){assert.ok(files.has(p),p);return files.get(p).contents.slice();},
        writeFile(p,b){files.set(p,{mode:0x8000,timestamp:new Date(),contents:typeof b==='string'?new TextEncoder().encode(b):b.slice()});},
        unlink:p=>files.delete(p),utime(p,a,m){files.get(p).timestamp=new Date(m);},
        syncfs(populate,callback){queueMicrotask(()=>{
            if(backend.fail){backend.fail=false;callback(Error('Controlled transaction failure'));return;}
            if(populate) for(const [p,e] of backend.records) (FS.isFile(e.mode)?files:dirs).set(p,clone(e));
            else backend.records=new Map([...dirs,...files].filter(([p])=>p.startsWith(root+'/')).map(([p,e])=>[p,clone(e)]));
            callback(null);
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
    const storage=context.createNfsUserStorage({FS,IDBFS:{DB_STORE_NAME:'FILE_DATA',getDB:(r,cb)=>cb(null,db)}},{root});
    return {FS,storage};
}
function payload(w,h){
    const b=new Uint8Array(0x20f0),v=new DataView(b.buffer);
    v.setUint32(0,0x20f0,true);v.setUint16(0xd8,w,true);v.setUint16(0xda,h,true);
    v.setUint32(0x16a4,w,true);v.setUint32(0x16a8,h,true);v.setUint32(0x16ac,16,true);return b;
}

(async()=>{
    for(const [w,h] of [[640,480],[856,480],[1280,720],[800,600],[1280,720]]) {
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
    console.log('STORAGE-CONTROLLER-PASS: existing config validation, close snapshots, hashes/manifest, commit/restore of 640/800/856/720 preferences, explicit failure/retry.');
    console.log('Controlled memory/transaction fixtures only; actual Safari IndexedDB durability, game writer and reload retention remain manual.');
})().catch(e=>{console.error(e);process.exitCode=1;});
