'use strict';
// Original EA lobby functions over real virtual TCP. No constructed EA payloads.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {fork}=require('node:child_process');
const {createRelay}=require('../experiments/net1/relay.cjs');
if(process.argv[2]==='--child'){
 const [file,fixture,role,name]=process.argv.slice(3);global.location={search:''};
 const runtime=require(path.resolve(file));runtime.onRuntimeInitialized=()=>{runtime.FS.writeFile('/guest-image.bin',fs.readFileSync(path.join(fixture,'guest-image.bin')));runtime.callMain([role,name]);};
 process.on('message',m=>runtime._net4b_command(m.id,m.op));runtime.onExit=code=>process.exit(code);
}else{
 const file=path.resolve(process.argv[2]),fixture=path.resolve(process.argv[3]),out=path.resolve(process.argv[4]);fs.mkdirSync(out,{recursive:false});
 const peers=[],events=[];let serial=0;
 const relay=createRelay({port:8004,maxEndpoints:3,origins:[undefined],log:s=>events.push(s)});
 async function spawn(role,name){
  const child=fork(__filename,['--child',file,fixture,role,name],{stdio:['ignore','pipe','pipe','ipc']});const p={role,name,child,text:'',error:'',pending:new Map()};peers.push(p);
  let resolveReady,rejectReady;const ready=new Promise((r,j)=>{resolveReady=r;rejectReady=j;});const timeout=setTimeout(()=>rejectReady(Error('Native init timeout '+name)),15000);let pending='';
  child.stdout.on('data',b=>{pending+=b;for(;;){const i=pending.indexOf('\n');if(i<0)break;const line=pending.slice(0,i);pending=pending.slice(i+1);if(line.startsWith('NET4B-EVENTS ')){p.native=JSON.parse(line.slice(13));}if(line==='NET4B-READY'){p.text+=line+'\n';clearTimeout(timeout);resolveReady(p);}if(line.startsWith('NET4B-RESULT ')){const r=JSON.parse(line.slice(13));p.latest=r;const key=r.state.sessionRaw+JSON.stringify(r.state.players)+r.state.optionsRaw;if(key!==p.stateKey){p.stateKey=key;p.text+=line+'\n';}else p.coalesced=(p.coalesced||0)+1;const c=p.pending.get(r.id);if(!c)continue;clearTimeout(c.timer);p.pending.delete(r.id);c.resolve(r);}}});
  child.stderr.on('data',b=>{p.error+=b;assert(p.error.length<2*1024*1024);});
  child.on('exit',code=>{clearTimeout(timeout);p.code=code;rejectReady(Error(name+' native exit '+code));for(const c of p.pending.values()){clearTimeout(c.timer);c.reject(Error(name+' exited '+code));}});
  p.call=op=>new Promise((resolve,reject)=>{const id=++serial;const timer=setTimeout(()=>{p.pending.delete(id);reject(Error('Native command timeout '+name+'/'+op));},15000);p.pending.set(id,{resolve,reject,timer});child.send({id,op});});
  await ready;return p;
 }
 (async()=>{
  try{
   await relay.listen();const host=await spawn('host','NET4BHOST');const c1=await spawn('client','NET4BONE');const c2=await spawn('client','NET4BTWO');
   const created=await host.call(1);assert.equal(created.result,1);console.log('NET4B HOST created',created.state.machineCount);
   let ticking=false;const tick=setInterval(async()=>{if(ticking)return;ticking=true;try{await host.call(5);}catch(e){console.error(e);clearInterval(tick);}finally{ticking=false;}},10);
   try{
    for(const c of [c1,c2]){assert.equal((await c.call(2)).result,1);assert.equal((await c.call(3)).result,1);const joined=await c.call(4);assert.equal(joined.result,1);console.log('NET4B joined',c.name,joined.state.machineCount);}
    async function coherent(count,clients){
     for(let attempt=0;attempt<100;attempt++){
      const h=await host.call(5),cs=await Promise.all(clients.map(c=>c.call(5)));
      if(h.state.machineCount===count&&cs.every(c=>c.state.machineCount===count&&c.state.sessionRaw.slice(0,200)+c.state.sessionRaw.slice(204)===h.state.sessionRaw.slice(0,200)+h.state.sessionRaw.slice(204)&&c.state.optionsRaw===h.state.optionsRaw))return [h,...cs];
      await new Promise(r=>setTimeout(r,10));
     }throw Error('Native membership did not converge to '+count);
    }
    const [h,a,b]=await coherent(3,[c1,c2]);
    for(let stay=0;stay<10;++stay){await new Promise(r=>setTimeout(r,100));await coherent(3,[c1,c2]);}
    assert.deepEqual([h.state.localMachine,a.state.localMachine,b.state.localMachine],[0,1,2]);
    fs.writeFileSync(path.join(out,'three-machines.json'),JSON.stringify({host:h,client1:a,client2:b},null,2)+'\n');console.log('NET4B three native machines present');
    await c1.call(6);const afterLeave=await coherent(2,[c2]);
    fs.writeFileSync(path.join(out,'client1-left.json'),JSON.stringify(afterLeave,null,2)+'\n');
    assert.equal(afterLeave[1].state.localMachine,1);for(let stay=0;stay<10;++stay){await new Promise(r=>setTimeout(r,100));await coherent(2,[c2]);}console.log('NET4B client1 left; client2 retained');
    assert.equal((await c1.call(2)).result,1);assert.equal((await c1.call(3)).result,1);assert.equal((await c1.call(4)).result,1);
    const rejoined=await coherent(3,[c2,c1]);assert.deepEqual(rejoined.map(x=>x.state.localMachine).sort(),[0,1,2]);
    for(let stay=0;stay<10;++stay){await new Promise(r=>setTimeout(r,100));await coherent(3,[c2,c1]);}
    fs.writeFileSync(path.join(out,'client1-rejoined.json'),JSON.stringify(rejoined,null,2)+'\n');console.log('NET4B original rejoin and shared session/options PASS');
    assert(host.native.disconnects>=1);for(const c of [c1,c2]){assert(c.native.dispatches[0]>=1);assert(c.native.sessionsApplied>=2);assert(c.native.dispatches[1]>=2);assert(c.native.dispatches[2]>=2);}
    fs.writeFileSync(path.join(out,'result.json'),JSON.stringify({pass:true,scope:'Native machine session/options join/leave/rejoin; frontend player/UI records NOT exercised',native:peers.map(p=>({name:p.name,...p.native}))},null,2)+'\n');
   }finally{clearInterval(tick);}
  }finally{
   for(const p of peers){p.child.kill();fs.writeFileSync(path.join(out,p.name+'.log'),p.text+p.error);fs.writeFileSync(path.join(out,p.name+'-latest.json'),JSON.stringify({coalesced:p.coalesced||0,native:p.native,latest:p.latest},null,2)+'\n');}
   fs.writeFileSync(path.join(out,'relay.json'),JSON.stringify(events,null,2)+'\n');await relay.close();
  }
 })().catch(e=>{console.error(e);process.exitCode=1;});
}
