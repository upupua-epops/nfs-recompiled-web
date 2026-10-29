// Storage/runtime bridge only; no DOM, browser, game, or real IndexedDB.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const levels=['off','original','medium','high','extreme'];
let ready=false,stored='original',runtime=1,reject=false,writes=0;
const Module={_nfs_web_set_fog_level(index){assert.ok(index>=0 && index<5);runtime=index;return 1;},nfsUserStorage:{
  canStart:()=>ready,info:()=>({fogLevel:stored}),
  setFogLevel(value){if(reject)return false;stored=value;++writes;return true;}
}};
const context=vm.createContext({});vm.runInContext(fs.readFileSync('web/fog-state.js','utf8'),context);
const state=context.createNfsFogState({Module});state.refresh();assert.equal(state.commit(2),false);
ready=true;stored='high';state.refresh();assert.equal(runtime,3);assert.equal(writes,0);
for(const [index,value] of levels.entries()) {assert.equal(state.commit(index),true);assert.equal(stored,value);assert.equal(runtime,index);}
for(const value of [-1,5,1.5,null,'2'])assert.equal(state.commit(value),false);
reject=true;assert.equal(state.commit(2),false);assert.equal(runtime,4);assert.equal(stored,'extreme');
assert.ok(!fs.readFileSync('web/shell.html','utf8').includes('id="fog-level"'));
assert.ok(!fs.readFileSync('web/shell.html','utf8').includes('nfsFogControls'));
console.log('FOG-STATE-PASS: restore before Start, five named commits, invalid rejection, rollback on failed ownership update; external selector removed. Storage transaction completion tested separately.');
