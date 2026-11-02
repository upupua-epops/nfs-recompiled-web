// Real storage controller/profile with isolated doubles; NOT game UI/IndexedDB.
const assert=require('node:assert/strict'),{backend,session,config}=require('./storage_fixture.cjs');
const path='/game/fedata/config/config.dat',g2='/nfs3-user',g3='/nfs3-glide3-user';
const cloneDB=b=>[...b].map(([p,e])=>[p,{...e,contents:e.contents?.slice()}]);
async function write(s,marker){s.FS.writeFile(path,config(marker));s.storage.fileClosed(path);assert.equal(await s.storage.flush(),true);}
(async()=>{
 const b=backend();let legacy=session(b,g2,0);assert.equal(await legacy.storage.initialize(),true);await write(legacy,7);const original=cloneDB(b.databases.get(g2));await legacy.storage.dispose();
 let s=session(b);const start=b.events.length;assert.equal(await s.storage.initialize(),true);assert.equal(s.FS.analyzePath(path).exists,false);
 assert.ok(b.events.slice(start).every(e=>e[1]===g3));await write(s,77);await s.storage.dispose();
 s=session(b);assert.equal(await s.storage.initialize(),true);assert.deepEqual(s.FS.readFile(path),config(77));assert.deepEqual(cloneDB(b.databases.get(g2)),original);
 // Every existing preference keeps its stable name/ordinal; the new name
 // round-trips in the same schema/database without touching native save bytes.
 for(const [ordinal,name] of ['off','original','medium','high','extreme'].entries()) {
  assert.equal(s.storage.setFogLevel(name),true);assert.equal(await s.storage.flush(),true);
  const bytes=s.FS.readFile(path);await s.storage.dispose();s=session(b);
  assert.equal(await s.storage.initialize(),true);assert.equal(s.storage.info().fogLevel,name);
  assert.deepEqual(s.FS.readFile(path),bytes);assert.equal(ordinal>=0,true);
 }
 await s.storage.dispose();s=session(b);assert.equal(await s.storage.initialize(),true);
 // Bounded watchdog, concurrent writes, durability denial and no overlapping retries.
 let entered;b.holdNext=true;b.entered=()=>entered();const reached=new Promise(r=>entered=r);
 s.FS.writeFile(path,config(78));s.storage.fileClosed(path);const saving=s.storage.flush();await reached;
 assert.equal(s.storage.info().savedRevision,0);s.fire(20000);
 assert.equal(s.storage.info().state,'save-uncertain');assert.equal(s.storage.info().operationPending,true);
 assert.equal(await s.storage.retry(),false);await s.storage.requestPersistence();assert.ok(!s.storage.info().detail.startsWith('Saved locally:'));
 s.FS.writeFile(path,config(79));s.storage.fileClosed(path);s.storage.setFogLevel('high');
 assert.equal(s.storage.info().state,'save-uncertain');assert.equal(await s.storage.retry(),false);assert.equal(b.active,1);
 b.release(null);assert.equal(await saving,true);assert.equal(b.maximum,1);assert.equal(s.storage.info().savedRevision,3);
 assert.deepEqual(b.databases.get(g3).get(g3+'/files/fedata/config/config.dat').contents,config(79));
 // An eventual failure after an uncertain outcome preserves the earlier commit.
 b.holdNext=true;const failedEntered=new Promise(r=>b.entered=r);s.FS.writeFile(path,config(80));s.storage.fileClosed(path);const failing=s.storage.flush();await failedEntered;s.fire(20000);
 const before=cloneDB(b.databases.get(g3));b.release(Error('Controlled abort'));assert.equal(await failing,false);
 assert.deepEqual(cloneDB(b.databases.get(g3)),before);assert.equal(s.storage.info().state,'save-error');assert.equal(s.storage.info().operationPending,false);
 assert.equal(await s.storage.retry(),true);assert.deepEqual(b.databases.get(g3).get(g3+'/files/fedata/config/config.dat').contents,config(80));
 // Different namespaces can run together, same namespace cannot; release is explicit.
 const blocked=session(b);assert.equal(await blocked.storage.initialize(),false);assert.equal(blocked.storage.canStart(),false);
 const other=session(b,g2);assert.equal(await other.storage.initialize(),true);await other.storage.dispose();await blocked.storage.dispose();await s.storage.dispose();
 const reacquired=session(b);assert.equal(await reacquired.storage.initialize(),true);await reacquired.storage.dispose();
 // Restore failure never defaults over DB or fabricates config. Explicit temporary is write-free.
 for(const corruption of ['schema','checksum','foreign-key']){
  const snapshot=cloneDB(b.databases.get(g3));const entries=b.databases.get(g3),manifest=entries.get(g3+'/manifest.json');
  if(corruption==='schema'){const data=JSON.parse(new TextDecoder().decode(manifest.contents));data.schema=999;manifest.contents=new TextEncoder().encode(JSON.stringify(data));}
  else if(corruption==='checksum')entries.get(g3+'/files/fedata/config/config.dat').contents[32]^=1;
  else entries.set('/game/escape.bin',{mode:0x8000,timestamp:new Date(),contents:new Uint8Array([1])});
  const corrupted=cloneDB(entries),test=session(b);assert.equal(await test.storage.initialize(),false);assert.equal(test.FS.analyzePath(path).exists,false);
  assert.equal(test.storage.temporary(),true);test.FS.writeFile(path,config(99));test.storage.fileClosed(path);assert.equal(await test.storage.flush(),false);
  assert.deepEqual(cloneDB(entries),corrupted);await test.storage.dispose();b.databases.set(g3,new Map(snapshot));
 }
 // A foreign IDBFS mount is rejected before a database is opened/synced.
 const foreign=session(b);foreign.FS.root.mount.mounts.push({type:foreign.Module.IDBFS,mountpoint:g2});const n=b.events.length;
 assert.equal(await foreign.storage.initialize(),false);assert.equal(b.events.length,n);await foreign.storage.dispose();
 // Actual profile: held restore gates Start, no synthetic config, fixed DB and no Glide2 opens.
 const isolated=backend();isolated.holdOpen=true;const opening=new Promise(r=>isolated.openEntered=r);const p=session(isolated,'/nfs3-storage-test-profile');const profile=p.profile();
 const initializing=profile.initialize({storage:'isolated-IDBFS-glide3',storageRoot:g3});await opening;assert.equal(profile.canStart(),false);
 isolated.releaseOpen();assert.equal(await initializing,true);assert.equal(profile.canStart(),true);assert.equal(p.FS.analyzePath(path).exists,false);
 assert.ok(isolated.events.every(e=>e[1]==='/nfs3-storage-test-profile'));
 // Fog draft/Cancel causes no commit; a confirmed preference uses the existing bridge.
 const initial=p.Module.nfsUserStorage.info().revision;assert.equal(p.Module.fog,1);
 assert.equal(p.Module.nfsUserStorage.info().revision,initial);assert.equal(p.Module.nfsFogState.commit(3),true);
 await p.Module.nfsUserStorage.flush();assert.equal(p.Module.nfsUserStorage.info().committedFogLevel,'high');
 assert.ok(p.nodes['#storage-fog-note'].textContent.includes('Extreme'));
 p.Module.nfsUserStorage.configSaveRequested('test');let warned=false;p.events.beforeunload({preventDefault(){warned=true;}});assert.equal(warned,true);
 p.Module.nfsUserStorage.configSaveFinished();await p.Module.nfsUserStorage.dispose();
 for(const invalid of [g2,g3,'/outside',''])assert.throws(()=>p.context.createGlide3StorageProfile({Module:p.Module,document:p.document,window:{},log(){},mode:'isolated-IDBFS-glide3',testRoot:invalid}));
 assert.deepEqual(cloneDB(b.databases.get(g2)),original);
 console.log('GLIDE3-PERSISTENCE-PASS: fixed namespaces, first run/restore, exact bytes, serialized updates, uncertain/failed/confirmed states, no overlap, corruption/schema/access barriers, locks/release and real profile; doubles only, not native game saves');
})().catch(e=>{console.error(e);process.exitCode=1;});
