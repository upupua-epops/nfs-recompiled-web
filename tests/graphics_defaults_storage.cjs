// Existing storage controller with transaction doubles; no real IndexedDB.
const assert=require('node:assert/strict');
const {backend,session,config}=require('./storage_fixture.cjs');
const path='/game/fedata/config/config.dat';
(async()=>{
 const db=backend();let s=session(db);
 assert.equal(await s.storage.initialize(),true);
 assert.equal(s.FS.analyzePath(path).exists,false); // No fabricated first-run file.
 const bytes=config(91),view=new DataView(bytes.buffer);
 view.setUint32(4,6,true);
 // Deliberately lower settings and Off are valid persisted choices.
 for(const [offset,value] of [[0xd8,800|(600<<16)],[0xdc,2],[0xe0,0],[0xe4,0],
                             [0xe8,2],[0xec,1],[0xf0,2],[0x1698,2]])view.setUint32(offset,value,true);
 s.FS.writeFile(path,bytes);s.storage.fileClosed(path);
 assert.equal(await s.storage.flush(),true);await s.storage.dispose();
 s=session(db);assert.equal(await s.storage.initialize(),true);
 assert.deepEqual(s.FS.readFile(path),bytes); // Entire record, other data included.
 const changed=bytes.slice();new DataView(changed.buffer).setUint32(0xd8,1920|(1080<<16),true);
 s.FS.writeFile(path,changed);s.storage.fileClosed(path);
 assert.equal(await s.storage.flush(),true);await s.storage.dispose();
 s=session(db);assert.equal(await s.storage.initialize(),true);
 assert.deepEqual(s.FS.readFile(path),changed);await s.storage.dispose();
 console.log('GRAPHICS-DEFAULTS-STORAGE-PASS: empty store, lower saved choices, complete bytes preserved, explicit mode change and restore; transaction doubles');
})().catch(e=>{console.error(e);process.exitCode=1;});
