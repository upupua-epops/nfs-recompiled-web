'use strict';
// N independent VMs, authentic resource parsing and original UI Ready/Start.
// Test-only A=current, B=unchanged HOST, C=HOST plus second-call CLIENT. No EA writes.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict'),crypto=require('node:crypto');
const {fork}=require('node:child_process');
const {createRelay,unpack}=require('../experiments/net4d1/relay.cjs');
const stageResources=require('../experiments/net4d1b/resources.cjs');
if(process.argv[2]==='--child'){
 const [js,fixture,assets,role,name,port,mode]=process.argv.slice(3);global.location={search:''};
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
  if(mode!=='A')runtime._net4d3_test_mode(mode==='C'?2:1);
  runtime._net4d4b_enable(1);runtime._net4d5b_enable(1);runtime.callMain([role,name]);
 };
 process.on('message',m=>{
  if(m.command==='snapshot'){
   const read=fn=>JSON.parse(runtime.UTF8ToString(fn()));
   const d=read(runtime._net4d3_snapshot);
   process.send({snapshotId:m.id,value:{groupPolicy:read(runtime._net4d5b_snapshot),diagnosis:read(runtime._net4d5btest_snapshot),loadingPolicy:read(runtime._net4d4b_snapshot),transition:read(runtime._nfs_net2b_transition_snapshot),barriers:read(runtime._nfs_net2i_barrier_snapshot),integration:d,
    candidate:{enabled:d.mode!==0,granted:d.hostGrants,negativeProjectionChecks:d.guardChecks?11:0,realNegativeChecks:d.guardChecks?4:0,acks:d.acks,rejections:d.rejects[0]},
    clientCandidate:{enabled:d.mode===2,granted:d.clientGrants,negativeProjectionChecks:d.guardChecks?11:0,realNegativeChecks:d.guardChecks?4:0,legs:d.clientLegs,rejections:d.rejects[1]}}});
  }else runtime._net4d1_command(m.id,m.op);
 });
 runtime.onExit=code=>process.exit(code);
 process.on('disconnect',()=>process.exit(125)); // Only this owned test process.
}else{
 const [jsArg,fixtureArg,assetsArg,outArg,nArg,mode='C',cyclesArg='1',loading='source',arrival='request-first']=process.argv.slice(2);
 const js=path.resolve(jsArg),fixture=path.resolve(fixtureArg),assets=path.resolve(assetsArg),out=path.resolve(outArg),n=Number(nArg);
 assert([2,3,4,8].includes(n));assert(['A','B','C'].includes(mode));assert.equal(path.basename(js),'net4e1_loading.js');assert(['whole','source','redistribute','done','scene','config','input','runtime'].includes(loading));assert(['request-first','simultaneous','client-first'].includes(arrival));
 const cycles=Number(cyclesArg);assert(cycles===1||(cycles===2&&mode==='C'));
 const root=path.resolve(__dirname,'..');assert(out.startsWith(root+path.sep+'local'+path.sep));
 const manifest=JSON.parse(fs.readFileSync(path.join(fixture,'evidence.json'))),built=JSON.parse(fs.readFileSync(path.join(path.dirname(js),'net4d1-inputs.json')));
 for(const [key,file] of [['generatedHeader','net2h_fixture.h'],['mappedImage','guest-image.bin']])assert.equal(crypto.createHash('sha256').update(fs.readFileSync(path.join(fixture,file))).digest('hex'),manifest[key].sha256);
 assert.equal(built.fixtureSHA256,manifest.generatedHeader.sha256);assert.equal(manifest.commonPolicy.sha256,crypto.createHash('sha256').update(fs.readFileSync(path.join(root,'experiments/net4d5b/admission.h'))).digest('hex'));
 assert.equal(built.policySHA256,crypto.createHash('sha256').update(fs.readFileSync(path.join(root,'experiments/net4d3/admission.h'))).digest('hex'));assert.equal(built.hostPolicySHA256,crypto.createHash('sha256').update(fs.readFileSync(path.join(root,'experiments/net4d3/admission.h'))).digest('hex'));assert.equal(built.fixtureSHA256,crypto.createHash('sha256').update(fs.readFileSync(path.join(fixture,'net2h_fixture.h'))).digest('hex'));assert.equal(manifest.control.sha256,crypto.createHash('sha256').update(fs.readFileSync(path.join(fixture,'net4d4a_control.h'))).digest('hex'));fs.mkdirSync(out,{recursive:false});
 const peers=[],wire=[],timeline=[],relayEvents=[];let serial=0,port=0,closing=false;
 const began=process.hrtime.bigint(),now=()=>Number(process.hrtime.bigint()-began)/1e6,delay=ms=>new Promise(r=>setTimeout(r,ms));
 const relay=createRelay({port:0,maxEndpoints:n,origins:[undefined],log:text=>relayEvents.push({ms:now(),text})});
 async function spawn(index){
  const role=index?'client':'host',name='N4D5B'+index;
  const child=fork(__filename,['--child',js,fixture,assets,role,name,String(port),mode],{stdio:['ignore','pipe','pipe','ipc']});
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
  p.call=op=>request({op},op);p.busySnapshots=0;
  p.snapshot=async()=>{for(let attempt=0;attempt<40;attempt++){
   const value=await request({command:'snapshot'},'snapshot');
   if(value.groupPolicy.phases&&value.diagnosis.phases&&value.loadingPolicy.phases&&value.integration.acks&&value.barriers.waitOutcomes&&value.transition.threads&&value.transition.transport?.streams)return value;
   ++p.busySnapshots;await delay(2);
  }throw Error('Diagnostic snapshot remains busy: '+name);};
  await ready;assert(p.bootstrap&&p.bootstrap.catalogCount>0&&p.bootstrap.readyButton);return p;
 }
 let result={pass:false,n,mode};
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
   result={pass:false,n,mode,fullStartComplete:Object.keys(startResults).length===n,scope:'Original frontend preparation and first two readiness barriers only; no resource loading/race execution',fixtureSHA256:built.fixtureSHA256,
    prepared,bootstrap:peers.map(p=>({name:p.name,...p.bootstrap})),startResults,firstSnapshots,snapshots};
   if(n===2||mode==='C'){assert.equal(Object.keys(startResults).length,n);assert(snapshots.every(s=>s.barriers.calls===2&&s.barriers.scopeExits===2));}
   else if(mode==='A'){
    assert.equal(Object.keys(startResults).length,0);
    assert(snapshots[0].transition.threads.some(t=>t.latest.pc===0x4a6ab0&&t.latest.expectedBarrier===1));
    assert(snapshots.slice(1).every(s=>s.transition.threads.some(t=>t.latest.pc===0x4a6b87&&t.latest.expectedBarrier===1)));
    assert.equal(snapshots[0].barriers.calls,1);assert(snapshots.slice(1).every(s=>s.barriers.calls===2&&s.barriers.scopeExits===1));
    assert(snapshots.every(s=>s.barriers.handoffs===0));
    assert.equal(snapshots[0].barriers.callbacks.find(c=>c.phase===1).count,0);
    assert(snapshots.slice(1).every(s=>s.barriers.callbacks.find(c=>c.phase===1).count===1));
    const receiver=snapshots[0].transition.transport.waits.find(w=>w.entry===0x4df730);
    assert(receiver&&[3,4].includes(receiver.stage),'Original receiver has reached the VM acquisition path');
    if(receiver.stage===3)assert.equal(receiver.transportWake,receiver.vmReacquired+1);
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
   if(mode==='B'&&n>2){
    assert.equal(Object.keys(startResults).length,0);
    assert.equal(snapshots[0].barriers.calls,2);assert.equal(snapshots[0].barriers.scopeExits,1);
    assert(snapshots.slice(1).every(s=>s.barriers.calls===2&&s.barriers.scopeExits===1));
    const hostPolicy=snapshots[0].candidate;
    assert(hostPolicy.granted>0);assert.equal(hostPolicy.negativeProjectionChecks,11);assert.equal(hostPolicy.realNegativeChecks,4);
    for(let peer=1;peer<n;peer++){
     assert.equal(hostPolicy.acks[0].published[peer],1);assert.equal(hostPolicy.acks[0].consumed[peer],1);
     assert.equal(hostPolicy.acks[1].published[peer],0);assert.equal(hostPolicy.acks[1].consumed[peer],0);
    }
    result.secondLegPending=[];
    for(const [index,s] of snapshots.slice(1).entries()){
     assert.equal(s.candidate.granted,0);
     const stream=s.transition.transport.streams.find(stream=>stream.state===5);assert(stream&&stream.queued>=6);
     const client=clients[index];
     const registration=wire.filter(e=>e.name===client.name&&e.direction==='received'&&e.op===8).at(-1);assert(registration);
     const accepted=wire.find(e=>e.name===host.name&&e.direction==='received'&&e.op===11&&e.b===registration.a);assert(accepted);
     const sourcePort=Buffer.from(accepted.prefix,'hex').readUInt16LE(0);
     assert(wire.some(e=>e.name===client.name&&e.direction==='received'&&e.op===10&&e.a===sourcePort&&e.stream===stream.id));
     const hostStream=snapshots[0].transition.transport.streams.find(t=>t.id===accepted.a);assert(hostStream);
     assert.equal(hostStream.queued,0);
     assert.equal(hostStream.rxBytes,stream.txBytes);assert.equal(hostStream.rxHash,stream.txHash);
     assert.equal(hostStream.txBytes,stream.rxBytes);assert.equal(hostStream.txHash,stream.rxHash);
     const requests=wire.filter(e=>e.name===client.name&&e.direction==='received'&&e.op===4&&e.bytes===6);
     const replies=wire.filter(e=>e.name===client.name&&e.direction==='sent'&&e.op===4&&e.bytes===6);
     assert.equal(requests.length,2);assert.equal(replies.length,1);
     for(const e of [...requests,...replies])assert.equal(e.prefix,'000404f90100');
     const receiver=s.transition.transport.waits.find(w=>w.entry===0x4df730);
     // stage=4 can describe the receiver's last completed transport wait:
     // it may now be queued on a different VM acquisition. Do not infer a
     // current lock location solely from that historical stage marker.
     assert(receiver&&[3,4].includes(receiver.stage));
     if(receiver.stage===3)assert.equal(receiver.transportWake,receiver.vmReacquired+1);
     const wait=s.transition.threads.find(t=>t.latest.pc===0x4a6b87).latest;
     assert.equal(wait.vm.depth,1);assert(wait.vm.waiting>0);
     // Native type-3 player refreshes may precede the six-byte second
     // request. Do not mislabel the entire queue as a single EA message.
     result.secondLegPending.push({client:client.name,stream:stream.id,hostStream:hostStream.id,queued:stream.queued,requestHex:requests[1].prefix,requests:2,replies:1,lastTransportWaitStage:receiver.stage});
    }
    result.newBoundary='CLIENT retains VM at 4a6b87 in second readiness call 49acc0; CLIENT admission is outside HOST-only authorization';
   }
   if(mode==='C'){
    result.completedLinks=[];
    for(const s of snapshots){
     for(const key of ['timeoutBranches','inactivePeerBranches','cancelBranches'])assert.equal(s.barriers.waitOutcomes[key],0);
     assert.equal(s.barriers.drops,0);
    }
    assert.equal(snapshots[0].barriers.waitOutcomes.ackConsumed,2*(n-1));
    for(let peer=1;peer<n;peer++)for(const leg of snapshots[0].candidate.acks){
     assert.equal(leg.published[peer],1);assert.equal(leg.consumed[peer],1);
    }
    for(const [index,s] of snapshots.slice(1).entries()){
     const client=clients[index],candidate=s.clientCandidate;
     assert.equal(s.barriers.callbacks.find(c=>c.phase===1).count,2);
     for(const leg of candidate.legs)for(const field of ['callbacks','requests','consumed','replies','returns'])assert.equal(leg[field],1);
     if(n>2){assert(candidate.granted>0);assert.equal(candidate.negativeProjectionChecks,11);assert.equal(candidate.realNegativeChecks,4);}
     else assert.equal(candidate.granted,0);
     const registration=wire.filter(e=>e.name===client.name&&e.direction==='received'&&e.op===8).at(-1);assert(registration);
     const accepted=wire.find(e=>e.name===host.name&&e.direction==='received'&&e.op===11&&e.b===registration.a);assert(accepted);
     const sourcePort=Buffer.from(accepted.prefix,'hex').readUInt16LE(0);
     const connected=wire.find(e=>e.name===client.name&&e.direction==='received'&&e.op===10&&e.a===sourcePort);assert(connected);
     const stream=s.transition.transport.streams.find(e=>e.id===connected.stream);assert(stream);
     const hostStream=snapshots[0].transition.transport.streams.find(e=>e.id===accepted.a);assert(hostStream);
     assert.equal(hostStream.queued,0);assert.equal(stream.queued,0);
     assert.equal(hostStream.rxBytes,stream.txBytes);assert.equal(hostStream.rxHash,stream.txHash);
     assert.equal(hostStream.txBytes,stream.rxBytes);assert.equal(hostStream.txHash,stream.rxHash);
     const requests=wire.filter(e=>e.name===client.name&&e.direction==='received'&&e.op===4&&e.bytes===6);
     const replies=wire.filter(e=>e.name===client.name&&e.direction==='sent'&&e.op===4&&e.bytes===6);
     assert.equal(requests.length,2);assert.equal(replies.length,2);
     for(const e of [...requests,...replies])assert.equal(e.prefix,'000404f90100');
     const sentRequests=wire.filter(e=>e.name===host.name&&e.direction==='sent'&&e.op===4&&e.stream===hostStream.id&&e.bytes===6);
     const receivedReplies=wire.filter(e=>e.name===host.name&&e.direction==='received'&&e.op===4&&e.stream===hostStream.id&&e.bytes===6);
     assert.deepEqual(sentRequests.map(e=>e.hash),requests.map(e=>e.hash));
     assert.deepEqual(receivedReplies.map(e=>e.hash),replies.map(e=>e.hash));
     result.completedLinks.push({client:client.name,hostStream:hostStream.id,clientStream:stream.id,requests:2,replies:2,hostQueued:0,clientQueued:0});
    }
    assert.equal(snapshots[0].clientCandidate.granted,0);
    assert.equal(snapshots[0].barriers.callbacks.find(c=>c.phase===1).count,2*(n-1));
   }
   assert(snapshots.every(s=>s.clientCandidate.enabled===(mode==='C')));
   if(mode!=='C')assert(snapshots.every(s=>s.clientCandidate.granted===0));
   assert(snapshots.every(s=>s.candidate.enabled===(mode!=='A')));
   if(mode==='A')assert(snapshots.every(s=>s.candidate.granted===0));
   if(n===2)assert(snapshots.every(s=>s.candidate.granted===0));
   assert(!relayEvents.some(e=>e.text.includes('relay-error')));
   if(cycles===2){
    // Invoke the same whole original Start gate again on the existing native
    // ready session. No roster, flags, request or ACK is written by the test.
    const repeated={};
    await Promise.all(peers.map(async p=>{
     for(let attempt=0;attempt<100;attempt++){
      const r=await p.call(7);if(r.result===1){repeated[p.name]=r;return;}
      assert.equal(r.result,0);await p.call(5);await delay(1);
     }throw Error('Repeated original Start did not return '+p.name);
    }));
    const after=await Promise.all(peers.map(p=>p.snapshot()));
    for(const s of after){
     assert.equal(s.barriers.calls,4);assert.equal(s.barriers.scopeExits,4);
     assert.equal(s.integration.epoch,2);assert.equal(s.integration.calls,2);assert.equal(s.integration.exits,2);assert(s.integration.closed);
     for(const key of ['timeoutBranches','inactivePeerBranches','cancelBranches'])assert.equal(s.barriers.waitOutcomes[key],0);
    }
    for(let peer=1;peer<n;peer++)for(const leg of after[0].candidate.acks){assert.equal(leg.published[peer],1);assert.equal(leg.consumed[peer],1);}
    for(const s of after.slice(1))for(const leg of s.clientCandidate.legs)for(const field of ['callbacks','requests','consumed','replies','returns'])assert.equal(leg[field],1);
    result.repeat={description:'Second whole native Start in the same prepared component session; not a race/lobby lifecycle test',returns:repeated,snapshots:after};
   }
   assert.equal(mode,'C');assert.equal(cycles,1);
   const loadResults={},loadErrors={};
   const commands={whole:10,source:11,redistribute:12,done:13,scene:14,config:15,input:16,runtime:17};
   const firstPhase={source:15,redistribute:23,done:31,scene:13,config:3,input:5,runtime:5}[loading];
   const loadOne=async p=>{try{loadResults[p.name]=await p.call(commands[loading]);}catch(e){loadErrors[p.name]=e.message;}};
   const loadingCalls=[];
   if(loading!=='whole'&&arrival==='request-first'){
    // Reproduce the observed Safari arrival order, using only actual original
    // callbacks as the gate. Idle command VMs are normally unlocked. No ACK,
    // request or guest field is written by this controller.
    loadingCalls.push(loadOne(host));
    for(const c of clients){let published=false;
     for(let tries=0;tries<200;tries++){
      const s=await c.snapshot();const cb=s.diagnosis.phases.find(e=>e.phase===firstPhase);
      if(cb&&cb.callbacks===1){published=true;break;}await delay(5);
     }assert(published,'Real original callback must precede this component');
    }
    loadingCalls.push(...clients.map(loadOne));
   }else if(loading!=='whole'&&arrival==='client-first'){
    loadingCalls.push(...clients.slice().reverse().map(loadOne));
    for(const c of clients){let waiting=false;
     for(let tries=0;tries<200;tries++){
      const s=await c.snapshot();waiting=s.transition.threads.some(t=>t.latest.pc===0x4a6b87&&t.latest.expectedBarrier===firstPhase);
      if(waiting)break;await delay(5);
     }assert(waiting,'CLIENT must enter the real original pending loop before HOST');
    }
    loadingCalls.push(loadOne(host));
   }else loadingCalls.push(...peers.map(loadOne));
   await Promise.race([Promise.all(loadingCalls),delay(1500)]);
   result.loading={kind:loading,arrival,wholeLoadingExecuted:loading==='whole',results:loadResults,errors:loadErrors};
   if(loading==='whole'){
    await Promise.all(loadingCalls);
    assert.equal(Object.keys(loadResults).length,0);
    assert(peers.every(p=>p.error.includes('NET4D1-UNAVAILABLE pc=0x444be0')));
    result.loading.boundary='Original 49bab0 reaches unimplemented Loading UI 444be0 BEFORE resource barriers; no fake UI return';
   }else{
    const first=await Promise.all(peers.map(p=>p.snapshot()));await delay(250);
    const last=await Promise.all(peers.map(p=>p.snapshot()));
    result.loading.firstSnapshots=first;result.loading.snapshots=last;
    result.loading.coverage='Original frame + role/source-owner loop + epilogue; not whole Loading, redistribution or a race';
    result.loading.coverage='Independent original component '+loading+'; no claim of contiguous Loading, outer optional guards, scene or world';
    const completed=loading==='source'?Array.from({length:n},(_,i)=>15+i):loading==='redistribute'?Array.from({length:n},(_,i)=>23+i):loading==='done'?[31]:loading==='scene'?[13]:loading==='config'?[3,4]:[5,6];
    await Promise.all(loadingCalls);assert.equal(Object.keys(loadResults).length,n);
    for(const row of last)for(const phase of completed){const p=row.diagnosis.phases[phase],g=row.groupPolicy.phases[phase];
     assert.equal(p.calls,1);assert.equal(p.returns,1);assert.equal(g.calls,1);assert.equal(g.exits,1);assert.equal(g.returns,1);
     if(row===last[0])for(let peer=1;peer<n;peer++){assert.equal(p.published[peer],1);assert.equal(p.consumed[peer],1);assert.equal(g.ackPublished[peer],1);assert.equal(g.ackConsumed[peer],1);}
     else for(const value of [p.callbacks,p.requests,p.replies,g.callbacks,g.published,g.consumed,g.replies])assert.equal(value,1);
    }
    if(loading==='runtime'){result.loading.pauseCoordinationAttempt=true;result.loading.nativeStateLogs=peers.map(p=>({name:p.name,state:p.error.split('\n').filter(l=>l.startsWith('NET4E1-STATE'))}));result.loading.runtime8=last.map(s=>s.diagnosis.phases[8]);}
    if(n===2)assert(last.every(s=>s.groupPolicy.hostGrants===0&&s.groupPolicy.clientGrants===0));
    if(loading==='config'){
     for(const row of last.slice(1)){assert.equal(row.diagnosis.configChunks,11);assert.equal(row.diagnosis.configBytes,2192);assert.equal(row.diagnosis.configCursor,2192);assert.equal(last[0].diagnosis.configHashBeforeLocalRestore,row.diagnosis.configHashBeforeLocalRestore);assert.equal(row.diagnosis.configHexBeforeLocalRestore.length,4384);assert.equal(last[0].diagnosis.configHexBeforeLocalRestore,row.diagnosis.configHexBeforeLocalRestore);}
    }
    if(loading==='input')for(const row of last){assert.equal(row.diagnosis.inputCredit,3);assert.equal(row.diagnosis.inputEnabledAfterReturn,0);}
    result.loading.completed=completed;result.loading.outcome=loading==='runtime'?'Only input5/6 barriers completed; whole pause routine invoked; inspect runtime8 counters, not a race or menu validation':'All original component barriers returned; not contiguous graphical Loading or race';
    for(const row of last)for(const key of ['timeoutBranches','inactivePeerBranches','cancelBranches'])assert.equal(row.barriers.waitOutcomes[key],0);
    result.loading.successor=last.map((s,index)=>({role:index?'client':'host',machine:index,waits:s.transition.threads.filter(t=>t.latest.expectedBarrier>=firstPhase).map(t=>t.latest)}));
   }
   result.pass=true;
   console.log('NET4D5B N='+n+' '+loading+': '+(result.loading.outcome||result.loading.boundary));
   closing=true;for(const p of peers)p.child.kill();await Promise.all([...starts,...loadingCalls]);result.startErrorsAfterStop=startErrors;result.loading.errorsAfterStop=loadErrors;
  }finally{
   result.snapshotBusyRetries=peers.map(p=>({name:p.name,count:p.busySnapshots}));closing=true;if(tick)clearInterval(tick);for(const p of peers){p.child.kill();fs.writeFileSync(path.join(out,p.name+'.log'),p.text+p.error+'\nSDK mprotect warning repetitions: '+p.knownWarnings+'\n');}
   fs.writeFileSync(path.join(out,'result.json'),JSON.stringify(result,null,2)+'\n');
   fs.writeFileSync(path.join(out,'timeline.json'),JSON.stringify({clock:'controller monotonic receipt/completion milliseconds; not calibrated guest instruction times',timeline,relayEvents,wire},null,2)+'\n');await relay.close();
  }
 })().catch(e=>{console.error(e);process.exitCode=1;});
}
