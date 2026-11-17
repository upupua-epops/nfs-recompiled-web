'use strict';
// Main-runtime branch: real production callbacks and real relay Hello/Ready only.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {createRelay,unpack}=require('../experiments/net1/relay.cjs');
const out=path.resolve(process.argv[2]);assert(out.startsWith(path.resolve(__dirname,'../local')+path.sep)&&!fs.existsSync(out));fs.mkdirSync(out);
const original=global.WebSocket,wire=[],events=[];let relayClosed=false;
const relay=createRelay({port:0,maxEndpoints:3,origins:[undefined],log:s=>events.push(s)});
(async()=>{const port=await relay.listen();global.location={search:''};
 global.WebSocket=class extends original{
  constructor(url,p){assert.equal(url,'ws://127.0.0.1:8004/net1');super('ws://127.0.0.1:'+port+'/net1',p);this.addEventListener('message',e=>wire.push({direction:'received',op:unpack(Buffer.from(e.data)).op}));}
  send(d){wire.push({direction:'sent',op:unpack(Buffer.from(d)).op});return super.send(d);}
 };
 const runtime=require('../build/net4e10-main-v1/net4e10_main.js');await new Promise(r=>runtime.onRuntimeInitialized=r);
 const read=()=>JSON.parse(runtime.UTF8ToString(runtime._net4e10_main_state()));
 assert.equal(runtime._net4e10_main_setup(),0);const before=read();assert(before.handle>0&&before.ready===0&&wire.length===0,'setup must return before real open/Hello');
 const ready=await new Promise((resolve,reject)=>{const limit=setTimeout(()=>{clearInterval(tick);reject(Error('real Ready timeout'));},10000);const tick=setInterval(()=>{const s=read();if(s.ready){clearInterval(tick);clearTimeout(limit);resolve(s);}},5);});
 assert.equal(ready.handle,before.handle);assert.equal(ready.dead,0);assert.equal(ready.revision,1);assert.deepEqual(wire,[{direction:'sent',op:1},{direction:'received',op:8}]);
 // The relay really closes the live socket; no callback is invoked by the test.
 await relay.close();relayClosed=true;
 const dead=await new Promise((resolve,reject)=>{const limit=setTimeout(()=>{clearInterval(tick);reject(Error('real close timeout'));},10000);const tick=setInterval(()=>{const s=read();if(s.dead){clearInterval(tick);clearTimeout(limit);resolve(s);}},5);});
 assert.equal(dead.handle,before.handle);assert.equal(dead.ready,0);assert(dead.revision>ready.revision);
 fs.writeFileSync(path.join(out,'result.json'),JSON.stringify({pass:true,before,ready,dead,wire,events,scope:'Real main-runtime setup/Hello/Ready/remote close; no native EA game/lobby or fake events'},null,2));console.log('NET4E10-MAIN-PASS real open, Ready, original callbacks, socket identity, real remote close');
})().catch(e=>{fs.writeFileSync(path.join(out,'failure.txt'),e.stack);console.error(e);process.exitCode=1;}).finally(async()=>{if(!relayClosed)await relay.close();});
