// Real storage controller with isolated transaction doubles; never user databases.
const assert=require('node:assert/strict');
const {backend,session,config}=require('./storage_fixture.cjs');
const decode=e=>JSON.parse(new TextDecoder().decode(e.contents));
const clone=db=>new Map([...db].map(([k,v])=>[k,{...v,contents:v.contents?.slice()}]));
async function seed(b,root,name){
 const s=session(b,root);assert.equal(await s.storage.initialize(),true);
 for(const [path,marker] of [['fedata/config/config.dat',77],['fedata/save/existing.kot',91]]){
  s.FS.writeFile('/game/'+path,config(marker));s.storage.fileClosed('/game/'+path);
 }
 assert.equal(s.storage.setFogLevel('high'),true);assert.equal(await s.storage.flush(),true);
 await s.storage.dispose();
 const e=b.databases.get(root).get(root+'/manifest.json'),m=decode(e);
 m.preferences.fogLevel=name;e.contents=new TextEncoder().encode(JSON.stringify(m));
 return clone(b.databases.get(root));
}
function samePayloads(before,after,root){
 assert.deepEqual([...after.keys()].sort(),[...before.keys()].sort());
 for(const [path,e] of before)if(path!==root+'/manifest.json')assert.deepEqual(after.get(path),e,path);
 const a=decode(before.get(root+'/manifest.json')),b=decode(after.get(root+'/manifest.json'));
 assert.equal(b.preferences.fogLevel,'original');a.preferences.fogLevel='original';assert.deepEqual(b,a);
}
(async()=>{
 for(const root of ['/nfs3-user','/nfs3-glide3-user'])for(const fail of [false,true]){
  const b=backend(),before=await seed(b,root,'castillayleon');
  b.holdNext=true;const entered=new Promise(resolve=>b.entered=resolve);
  let s=session(b,root);const initializing=s.storage.initialize();await entered;
  assert.equal(s.storage.info().fogLevel,'original');assert.equal(s.storage.info().committedFogLevel,'castillayleon');
  assert.equal(s.storage.info().savedRevision,0);assert.equal(s.storage.info().state,'saving');
  assert.equal(s.storage.info().detail.startsWith('Saved locally'),false);
  assert.deepEqual(b.databases.get(root),before);assert.deepEqual(s.FS.readFile('/game/fedata/config/config.dat'),config(77));
  assert.equal(s.storage.setFogLevel('castillayleon'),false);assert.equal(await s.storage.retry(),false);
  b.release(fail?Error('controlled quota failure'):null);assert.equal(await initializing,true);
  if(fail){
   assert.equal(s.storage.info().state,'save-error');assert.equal(s.storage.info().preferencePending,true);
   assert.deepEqual(b.databases.get(root),before);assert.equal(s.storage.info().committedFogLevel,'castillayleon');
   assert.equal(await s.storage.retry(),true);
  }
  assert.equal(b.maximum,1);assert.equal(s.storage.info().committedFogLevel,'original');
  samePayloads(before,b.databases.get(root),root);await s.storage.dispose();
  const writes=b.writes;s=session(b,root);assert.equal(await s.storage.initialize(),true);
  assert.equal(s.storage.info().fogLevel,'original');assert.equal(b.writes,writes);
  assert.deepEqual(s.FS.readFile('/game/fedata/save/existing.kot'),config(91));await s.storage.dispose();
 }
 for(const name of ['off','original','medium','high','extreme']){
  const b=backend(),root='/nfs3-glide3-user',before=await seed(b,root,name),writes=b.writes;
  const s=session(b,root);assert.equal(await s.storage.initialize(),true);
  assert.equal(s.storage.info().fogLevel,name);assert.equal(b.writes,writes);assert.deepEqual(b.databases.get(root),before);
  await s.storage.dispose();
 }
 for(const invalid of ['CastillayLeon','castillayleon-unknown']){
  const b=backend(),root='/nfs3-glide3-user',before=await seed(b,root,invalid);
  const s=session(b,root);assert.equal(await s.storage.initialize(),false);assert.deepEqual(b.databases.get(root),before);await s.storage.dispose();
 }
 console.log('FOG-RETIREMENT-PASS: only the exact retired preference migrates; both roots, confirmed/failed/retried transactions, no overlap, all payloads/other settings retained, existing five preferences unchanged; doubles only');
})().catch(e=>{console.error(e);process.exitCode=1;});
