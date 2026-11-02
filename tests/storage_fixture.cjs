// In-memory transaction/lock doubles. Never opens browser storage or runs NFS.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const {webcrypto}=require('node:crypto');
const copy=e=>({...e,contents:e.contents?.slice(),timestamp:new Date(e.timestamp)});
const config=marker=>{const b=new Uint8Array(0x20f0);new DataView(b.buffer).setUint32(0,0x20f0,true);b[32]=marker;return b;};
function backend(){return {databases:new Map(),locks:new Map(),events:[],active:0,maximum:0,writes:0};}
function session(shared,root='/nfs3-glide3-user',watchdog=20000){
 const files=new Map(),dirs=new Map(),timers=new Map(),logs=[],states=[];let clockId=0;
 const dbEntries=name=>{if(!shared.databases.has(name))shared.databases.set(name,new Map());return shared.databases.get(name);};
 const IDBFS={DB_STORE_NAME:'FILE_DATA',getDB(name,cb){
  shared.events.push(['open',name]);
  const opened=()=>cb(null,{transaction(){const tx={};tx.objectStore=()=>({openCursor(){const rows=[...dbEntries(name)];let i=0;const request={};
   const next=()=>queueMicrotask(()=>{request.result=i<rows.length?{key:rows[i][0],value:copy(rows[i++][1]),continue:next}:null;request.onsuccess();if(!request.result)tx.oncomplete();});next();return request;}});return tx;}});
  if(shared.holdOpen){shared.holdOpen=false;shared.releaseOpen=opened;shared.openEntered();}else opened();
 }};
 const FS={root:{mount:{type:{},mountpoint:'/',mounts:[]}},
  mkdirTree(p){while(p){dirs.set(p,{mode:0x4000,timestamp:new Date()});p=p.slice(0,p.lastIndexOf('/'));}},
  analyzePath:p=>({exists:files.has(p)||dirs.has(p)}),isFile:m=>(m&0xf000)===0x8000,isDir:m=>(m&0xf000)===0x4000,
  readFile(p){assert.ok(files.has(p),p);return files.get(p).contents.slice();},
  writeFile(p,bytes){files.set(p,{mode:0x8000,timestamp:new Date(),contents:typeof bytes==='string'?new TextEncoder().encode(bytes):bytes.slice()});},
  unlink:p=>files.delete(p),utime(p,a,m){files.get(p).timestamp=new Date(m);},
  mount(type,options,p){assert.equal(type,IDBFS);assert.equal(options.autoPersist,false);FS.root.mount.mounts.push({type,mountpoint:p});shared.events.push(['mount',p]);},
  syncfs(populate,cb){queueMicrotask(()=>{
   const mounted=FS.root.mount.mounts;assert.equal(mounted.length,1);const name=mounted[0].mountpoint;shared.events.push(['sync',name,populate]);
   if(populate){for(const [p,e] of dbEntries(name))(FS.isFile(e.mode)?files:dirs).set(p,copy(e));cb(null);return;}
   ++shared.active;shared.maximum=Math.max(shared.maximum,shared.active);
   const finish=error=>{--shared.active;if(!error){shared.databases.set(name,new Map([...dirs,...files].filter(([p])=>p.startsWith(name+'/')).map(([p,e])=>[p,copy(e)])));++shared.writes;}cb(error);};
   if(shared.holdNext){shared.holdNext=false;shared.release=finish;shared.entered();}else finish(shared.fail?(shared.fail=false,Error('Controlled quota/access failure')):null);
  });}
 };
 const context=vm.createContext({Uint8Array,DataView,TextDecoder,Date,Map,Set,Promise,JSON,crypto:webcrypto,indexedDB:{},
  setTimeout(fn,ms){const id=++clockId;timers.set(id,{fn,ms});return id;},clearTimeout:id=>timers.delete(id),
  navigator:{locks:{async request(name,options,callback){assert.equal(options.ifAvailable,true);if(shared.locks.has(name))return callback(null);const token={};shared.locks.set(name,token);try{return await callback(token);}finally{shared.locks.delete(name);}}},storage:{persisted:async()=>false,persist:async()=>false}}});
 for(const name of ['web/user-storage.js','web/fog-state.js','experiments/modern-glide3/storage_profile.js'])vm.runInContext(fs.readFileSync(name,'utf8'),context);
 const Module={FS,IDBFS,_nfs_web_set_fog_level(index){Module.fog=index;return 1;}};
 const storage=context.createNfsUserStorage(Module,{root,saveWatchdogMs:watchdog,log:line=>logs.push(line),changed:info=>states.push({...info})});
 function fire(ms){for(const [id,t] of [...timers])if(t.ms===ms){timers.delete(id);t.fn();}}
 const nodes={};const document={querySelector:id=>nodes[id]??={hidden:false,disabled:true,textContent:''}};const events={};const window={addEventListener:(event,fn)=>{events[event]=fn;}};
 const profile=()=>context.createGlide3StorageProfile({Module,document,window,log:(...s)=>logs.push(s.join(' ')),mode:'isolated-IDBFS-glide3',testRoot:root.startsWith('/nfs3-storage-test-')?root:null});
 return {Module,FS,storage,files,dirs,timers,fire,logs,states,profile,nodes,document,events,context};
}
module.exports={backend,session,config};
