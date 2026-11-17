'use strict';
// N independent VMs, authentic resource parsing and original UI Ready/Start.
// No admission candidate, EA payload injection, ACK or readiness writes.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict'),crypto=require('node:crypto');
const {fork}=require('node:child_process');
const {createRelay,unpack}=require('../experiments/net4d1/relay.cjs');
const stageResources=require('../experiments/net4d1b/resources.cjs');
if(process.argv[2]==='--child'){
 const [js,fixture,assets,role,name,port]=process.argv.slice(3);global.location={search:''};
 assert.equal(typeof global.indexedDB,'undefined');
 let wireSequence=0;const Base=global.WebSocket;
 function trace(direction,data){const m=unpack(Buffer.from(data));if(++wireSequence<=2048)process.send({wire:{sequence:wireSequence,direction,op:m.op,stream:m.id,a:m.a,b:m.b,bytes:m.data.length,hash:crypto.createHash('sha256').update(m.data).digest('hex'),prefix:m.data.subarray(0,32).toString('hex')}});}
 global.WebSocket=class extends Base{
  constructor(url,protocols){assert.equal(url,'ws://127.0.0.1:8004/net1');super('ws://127.0.0.1:'+port+'/net1',protocols);this.addEventListener('message',e=>trace('received',e.data));}
  send(data){super.send(data);trace('sent',data);}
 };
 const runtime=require(js);
 runtime.onRuntimeInitialized=()=>{
  assert(!runtime.nfsUserStorage);runtime.FS.writeFile('/guest-image.bin',fs.readFileSync(path.join(fixture,'guest-image.bin')));
  console.log('NET4D1B-RESOURCES '+JSON.stringify(stageResources(runtime.FS,assets)));
  runtime.callMain([role,name]);
 };
 process.on('message',m=>{
  if(m.command==='snapshot'){
   const read=fn=>JSON.parse(runtime.UTF8ToString(fn()));
   process.send({snapshotId:m.id,value:{transition:read(runtime._nfs_net2b_transition_snapshot),barriers:read(runtime._nfs_net2i_barrier_snapshot)}});
  }else runtime._net4d1_command(m.id,m.op);
 });
 runtime.onExit=code=>process.exit(code);
 process.on('disconnect',()=>process.exit(125)); // Only this owned test process.
}else{
 const [jsArg,fixtureArg,assetsArg,outArg,nArg]=process.argv.slice(2);
 const js=path.resolve(jsArg),fixture=path.resolve(fixtureArg),assets=path.resolve(assetsArg),out=path.resolve(outArg),n=Number(nArg);
 assert([2,3,4,8].includes(n));assert.equal(path.basename(js),'net4d1b_race.js');
 const root=path.resolve(__dirname,'..');assert(out.startsWith(root+path.sep+'local'+path.sep));
 const manifest=JSON.parse(fs.readFileSync(path.join(fixture,'evidence.json'))),built=JSON.parse(fs.readFileSync(path.join(path.dirname(js),'net4d1-inputs.json')));
 for(const [key,file] of [['generatedHeader','net2h_fixture.h'],['mappedImage','guest-image.bin']])assert.equal(crypto.createHash('sha256').update(fs.readFileSync(path.join(fixture,file))).digest('hex'),manifest[key].sha256);
 assert.equal(built.fixtureSHA256,manifest.generatedHeader.sha256);fs.mkdirSync(out,{recursive:false});
 const peers=[],wire=[],timeline=[],relayEvents=[];let serial=0,port=0,closing=false;
 const began=process.hrtime.bigint(),now=()=>Number(process.hrtime.bigint()-began)/1e6,delay=ms=>new Promise(r=>setTimeout(r,ms));
 const relay=createRelay({port:0,maxEndpoints:n,origins:[undefined],log:text=>relayEvents.push({ms:now(),text})});
 async function spawn(index){
  const role=index?'client':'host',name='N4D1BH'+index;
  const child=fork(__filename,['--child',js,fixture,assets,role,name,String(port)],{stdio:['ignore','pipe','pipe','ipc']});
  const p={index,role,name,child,pending:new Map(),text:'',error:'',knownWarnings:0};peers.push(p);
  let readyResolve,readyReject;const ready=new Promise((r,j)=>{readyResolve=r;readyReject=j;});const timer=setTimeout(()=>readyReject(Error('Native bootstrap timeout '+name)),20000);let stdout='',stderr='';
  child.stdout.on('data',b=>{stdout+=b;for(;;){const i=stdout.indexOf('\n');if(i<0)break;const line=stdout.slice(0,i);stdout=stdout.slice(i+1);try{
   if(line==='NET4D1-READY'){clearTimeout(timer);readyResolve(p);}
   if(line.startsWith('NET4D1B-BOOTSTRAP '))p.bootstrap=JSON.parse(line.slice('NET4D1B-BOOTSTRAP '.length));
   if(line.startsWith('NET4D1-EVENTS '))p.native=JSON.parse(line.slice('NET4D1-EVENTS '.length));
   if(line.startsWith('NET4D1-PREFLIGHT '))p.preflight=JSON.parse(line.slice('NET4D1-PREFLIGHT '.length));
   if(line.startsWith('NET4D1-VM '))p.vm=JSON.parse(line.slice('NET4D1-VM '.length));
   if(line.startsWith('NET4D1-RESULT ')){
    const r=JSON.parse(line.slice('NET4D1-RESULT '.length));r.native=p.native;r.preflight=p.preflight;r.vm=p.vm;p.latest=r;
    const key=JSON.stringify([r.state.sessionRaw,r.state.players,r.preflight.localReadyInput]);
    if(key!==p.key){p.key=key;p.text+=JSON.stringify({ms:now(),result:r})+'\n';}
    const item=p.pending.get(r.id);if(item){clearTimeout(item.timer);p.pending.delete(r.id);timeline.push({ms:now(),name,op:item.op,result:r.result,ready:r.preflight.localReadyInput,barrierCalls:r.preflight.barriers.calls});item.resolve(r);}
   }else if(line.startsWith('NET4D1B-')||line==='NET4D1-READY')p.text+=line+'\n';
  }catch(e){p.parseError=e.message;p.child.kill();}}});
  child.stderr.on('data',b=>{stderr+=b;for(;;){const i=stderr.indexOf('\n');if(i<0)break;const line=stderr.slice(0,i);stderr=stderr.slice(i+1);if(line==='warning: unsupported syscall: __syscall_mprotect'){if(p.knownWarnings++)continue;}p.error+=line+'\n';if(p.error.length>512*1024){child.kill();readyReject(Error('Diagnostic bound'));}}});
  child.on('message',m=>{
   if(m.wire)wire.push({ms:now(),name,...m.wire});
   if(m.snapshotId){const item=p.pending.get(m.snapshotId);if(item){clearTimeout(item.timer);p.pending.delete(m.snapshotId);item.resolve(m.value);}}
  });
  child.on('exit',code=>{p.code=code;clearTimeout(timer);readyReject(Error(name+' exited '+code));for(const item of p.pending.values()){clearTimeout(item.timer);item.reject(Error((closing?'Test process stopped: ':'Unexpected exit: ')+name));}p.pending.clear();});
  const request=(message,op)=>new Promise((resolve,reject)=>{if(!child.connected||p.code!==undefined){reject(Error('Child unavailable '+name));return;}const id=++serial,timer=setTimeout(()=>{p.pending.delete(id);reject(Error('Command timeout '+name+'/'+op));},15000);p.pending.set(id,{timer,resolve,reject,op});child.send({id,...message});});
  p.call=op=>request({op},op);p.snapshot=()=>request({command:'snapshot'},'snapshot');
  await ready;assert(p.bootstrap&&p.bootstrap.catalogCount>0&&p.bootstrap.readyButton);return p;
 }
 let result={pass:false,n};
 (async()=>{
  let tick;
  try{
   port=await relay.listen();for(let i=0;i<n;i++)await spawn(i);const host=peers[0],clients=peers.slice(1);
   assert.equal((await host.call(1)).result,1);
   let polling=false;tick=setInterval(async()=>{if(polling)return;polling=true;try{await host.call(5);}catch(e){if(!closing)console.error(e);}finally{polling=false;}},10);
   for(const c of clients)for(const op of [2,3,4])assert.equal((await c.call(op)).result,1);
   clearInterval(tick);tick=null;while(polling)await delay(1);
   async function converge(predicate){
    for(let i=0;i<100;i++){
     const rows=await Promise.all(peers.map(p=>p.call(5)));
     if(rows.every(r=>r.state.machineCount===n)&&predicate(rows))return rows;
     await delay(10);
    }throw Error('Native frontend state did not converge');
   }
   const populated=await converge(rows=>rows.every(r=>r.state.players.slice(0,n).every(p=>p.recordType===3&&p.name)));
   assert.deepEqual(populated.map(r=>r.state.localMachine).sort((a,b)=>a-b),Array.from({length:n},(_,i)=>i));
   assert.equal((await host.call(9)).preflight.localReadyInput,0,'Original HOST guard rejects Ready before remote players');
   for(const c of clients){const key=await c.call(9);assert.equal(key.preflight.localReadyInput,1);}
   await converge(rows=>rows.every(r=>r.state.players.slice(1,n).every(p=>p.byte08===1)));
   assert.equal((await host.call(9)).preflight.localReadyInput,1);
   const prepared=await converge(rows=>rows.every(r=>r.state.players.slice(0,n).every(p=>p.byte08===1)));
   for(const row of prepared){
    assert.equal(Buffer.from(row.state.sessionRaw,'hex').readUInt32LE(120),1,'Native Client-Server topology');
    assert.equal(row.state.sharedSessionHashExcludingLocalMachine,prepared[0].state.sharedSessionHashExcludingLocalMachine);
    assert.equal(row.state.optionsRaw,prepared[0].state.optionsRaw);
    assert.deepEqual(row.state.players,prepared[0].state.players);
   }
   const startResults={},startErrors={};
   // Clients exercise the entire native Start preflight repeatedly, just as
   // their original frontend does while HOST request1 has not arrived yet.
   // Once Start is in a native wait no further command is queued to that VM.
   const startOne=async p=>{
    for(let attempt=0;attempt<100;attempt++){
     const r=await p.call(7);if(r.result===1){startResults[p.name]=r;return;}
     assert.equal(r.result,0);await p.call(5);await delay(1);
    }throw Error('Start never left native preflight '+p.name);
   };
   const starts=peers.map(p=>startOne(p).catch(e=>{startErrors[p.name]=e.message;}));
   await Promise.race([Promise.all(starts),delay(2500)]);
   const firstSnapshots=await Promise.all(peers.map(p=>p.snapshot()));
   await delay(250);
   const snapshots=await Promise.all(peers.map(p=>p.snapshot()));
   result={pass:false,n,scope:'Original frontend preparation and first two readiness barriers only; no resource loading/race execution',fixtureSHA256:built.fixtureSHA256,
    prepared,bootstrap:peers.map(p=>({name:p.name,...p.bootstrap})),startResults,firstSnapshots,snapshots};
   if(n===2){assert.equal(Object.keys(startResults).length,2);assert(snapshots.every(s=>s.barriers.calls===2&&s.barriers.scopeExits===2));}
   else{
    assert.equal(Object.keys(startResults).length,0);
    assert(snapshots[0].transition.threads.some(t=>t.latest.pc===0x4a6ab0&&t.latest.expectedBarrier===1));
    assert(snapshots.slice(1).every(s=>s.transition.threads.some(t=>t.latest.pc===0x4a6b87&&t.latest.expectedBarrier===1)));
    assert.equal(snapshots[0].barriers.calls,1);assert(snapshots.slice(1).every(s=>s.barriers.calls===2&&s.barriers.scopeExits===1));
    assert(snapshots.every(s=>s.barriers.handoffs===0));
    assert.equal(snapshots[0].barriers.callbacks.find(c=>c.phase===1).count,0);
    assert(snapshots.slice(1).every(s=>s.barriers.callbacks.find(c=>c.phase===1).count===1));
    const receiver=snapshots[0].transition.transport.waits.find(w=>w.entry===0x4df730);
    assert(receiver&&receiver.stage===3&&receiver.transportWake===receiver.vmReacquired+1,'Original HOST receiver is waiting for VM readmission');
    const pending=[];
    const live=snapshots[0].transition.transport.streams.filter(s=>s.state===5);
    assert.equal(live.length,n-1);
    for(const stream of live){
     const data=wire.filter(e=>e.name===host.name&&e.direction==='received'&&e.op===4&&e.stream===stream.id).slice(-2);
     assert.equal(data.length,2);
     const record=Buffer.from(data[0].prefix,'hex'),reply=Buffer.from(data[1].prefix,'hex');
     assert.equal(record[2],3);assert.equal(data[0].bytes,record.readUInt16BE(0)+2);
     assert.equal(reply[2],4);assert.equal(reply.readUInt16LE(4),1);assert.equal(data[1].bytes,6);
     assert.equal(stream.queued,data[0].bytes+data[1].bytes);
     const accepted=wire.find(e=>e.name===host.name&&e.direction==='received'&&e.op===11&&e.a===stream.id);assert(accepted);
     const sourcePort=Buffer.from(accepted.prefix,'hex').readUInt16LE(0);
     const owners=new Set(wire.filter(e=>e.direction==='received'&&e.op===8&&e.a===accepted.b).map(e=>e.name));
     const connected=wire.find(e=>owners.has(e.name)&&e.direction==='received'&&e.op===10&&e.a===sourcePort);assert(connected);
     const originalReplies=wire.filter(e=>e.name===connected.name&&e.direction==='sent'&&e.op===4&&e.stream===connected.stream).slice(-2);
     assert.deepEqual(originalReplies.map(e=>[e.bytes,e.hash]),data.map(e=>[e.bytes,e.hash]));
     pending.push({client:connected.name,hostStream:stream.id,clientStream:connected.stream,queued:stream.queued,recordBytes:data[0].bytes,replyBytes:data[1].bytes,replyHex:reply.toString('hex')});
    }
    result.pendingOriginalRecordsAndReplies=pending;
    for(let i=0;i<peers.length;i++){
     const a=firstSnapshots[i].transition.threads.find(t=>t.latest.expectedBarrier===1).latest;
     const b=snapshots[i].transition.threads.find(t=>t.latest.expectedBarrier===1).latest;
     assert.equal(a.nativeClock79c1a4,b.nativeClock79c1a4);assert.equal(b.vm.depth,1);assert(b.vm.waiting>0);
    }
   }
   assert(!relayEvents.some(e=>e.text.includes('relay-error')));
   result.pass=true;
   console.log('NET4D1B N='+n+' '+(n===2?'PASS native Start returned on both':'PASS native readiness stall observed with unchanged policy'));
   closing=true;for(const p of peers)p.child.kill();await Promise.all(starts);result.startErrorsAfterStop=startErrors;
  }finally{
   closing=true;if(tick)clearInterval(tick);for(const p of peers){p.child.kill();fs.writeFileSync(path.join(out,p.name+'.log'),p.text+p.error+'\nSDK mprotect warning repetitions: '+p.knownWarnings+'\n');}
   fs.writeFileSync(path.join(out,'result.json'),JSON.stringify(result,null,2)+'\n');
   fs.writeFileSync(path.join(out,'timeline.json'),JSON.stringify({clock:'controller monotonic receipt/completion milliseconds; not calibrated guest instruction times',timeline,relayEvents,wire},null,2)+'\n');await relay.close();
  }
 })().catch(e=>{console.error(e);process.exitCode=1;});
}
