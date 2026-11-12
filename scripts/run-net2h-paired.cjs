'use strict';
// Two isolated Node/WASM processes, actual NET-1 loopback WebSocket relay.
// No browser, game UI, saved data, ACK synthesis or game-clock writes.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {fork}=require('node:child_process');
const crypto=require('node:crypto');
const {createRelay,pack,unpack,OP}=require('../experiments/net1/relay.cjs');
const js=path.resolve(process.argv[2]||'');
const inverseMode=process.argv.includes('--inverse');
const expectClientBlocked=process.argv.includes('--expect-client-blocked');
const expectHostBlocked=process.argv.includes('--expect-host-blocked');
const automaticRoles=process.argv.includes('--automatic-roles');
if(process.argv[3]==='--child'){
 const [role,scenario,port,fixture]=process.argv.slice(4);
 assert(['host','client'].includes(role));
 for(const key of ['window','document','indexedDB','WebGL2RenderingContext'])assert.equal(typeof globalThis[key],'undefined');
 process.chdir(path.dirname(js));
 const runtime=require(js);
 let socket,poll,finished=false;
 function drain(){
  if(!socket||socket.readyState!==WebSocket.OPEN)return;
  for(let i=0;i<256;++i){
   const p=runtime._net2h_take();if(!p)return;
   const bytes=runtime.HEAPU8,n=runtime.HEAPU32[p>>>2];assert(n<=16408);
   const data=Buffer.from(bytes.subarray(p+4,p+4+n));
   process.send({event:'wire',role,envelope:data.toString('base64')});socket.send(data);
  }
  throw Error('Unbounded outgoing test traffic');
 }
 runtime.onRuntimeInitialized=()=>{
  assert(!runtime.nfsUserStorage);
  runtime.FS.writeFile('/guest-image.bin',fs.readFileSync(path.join(fixture,'guest-image.bin')));
  runtime._net2h_init();
  socket=new WebSocket('ws://127.0.0.1:'+port+'/net1');socket.binaryType='arraybuffer';
  socket.onopen=()=>socket.send(pack(OP.HELLO,0,automaticRoles?0:role==='host'?1:2));
  socket.onmessage=e=>{
   if(finished)return;
   const data=Buffer.from(e.data),m=unpack(data),p=runtime._malloc(data.length);
   process.send({event:'incoming',role,envelope:data.toString('base64')});
   if(automaticRoles&&m.op===OP.ROLE_READY){
    assert.equal(m.a,role==='host'?1:2);assert.equal(m.b,1);
    runtime._free(p);process.send({event:'transportReady',role,pid:process.pid});return;
   }
   runtime.HEAPU8.set(data,p);runtime._net2h_receive(p,data.length);runtime._free(p);
   if(m.op===OP.READY){
    if(automaticRoles)socket.send(pack(OP.ROLE,0,role==='host'?1:2,1));
    else process.send({event:'transportReady',role,pid:process.pid});
   }
   if(m.op===OP.LISTENING)process.send({event:'listening',role});
   if(m.op===OP.FAILURE)throw Error('Relay failure '+m.a);
  };
  socket.onerror=e=>{throw Error('Harness WebSocket: '+e.message);};
  socket.onclose=()=>{if(finished)process.exit(process.exitCode||0);};
  // Test I/O pumping only; does not change guest clocks or pacing.
  poll=setInterval(drain,1);
 };
 runtime.onExit=code=>{
  finished=true;clearInterval(poll);process.exitCode=code;
  process.send({event:'finished',role,code});socket.close();
 };
 process.on('message',m=>{
  if(m.command==='main')runtime.callMain([role,scenario]);
  else if(m.command==='go')runtime._net2h_control(1);
  else if(m.command==='resume')runtime._net2h_control(2);
  else if(m.command==='cleanup')runtime._net2h_control(3);
  else throw Error('Unknown parent command');
 });
}else{
 const fixture=path.resolve(process.argv[3]||''),output=path.resolve(process.argv[4]||'');
 const repeats=Number(process.argv[5]||1),root=path.resolve(__dirname,'..');
 assert(fs.existsSync(js)&&fs.existsSync(path.join(fixture,'evidence.json')));
 assert.equal(path.basename(js),'net2h_paired.js','Only the isolated harness executable may be run');
 const manifest=JSON.parse(fs.readFileSync(path.join(fixture,'evidence.json'))),built=JSON.parse(fs.readFileSync(path.join(path.dirname(js),'net2h-fixture-inputs.json')));
 const continueChain=manifest.continueChain===true;
 const finish=manifest.finishBarrier===true;
 const summary=manifest.summary33Barrier===true;
 const earlyQuit=manifest.earlyQuitChain===true;
 const blockedPhase=earlyQuit?32:summary?33:finish?7:continueChain?9:manifest.runtimeBarrierPhase===8?8:16;
 if(finish){
  assert.equal(manifest.calls.length,2);
  for(const c of manifest.calls){assert.equal(c.phase,7);assert.equal(c.callsite,'0x4c556e');}
 }
 if(continueChain){
  assert.equal(manifest.scope,manifest.continueAdmission?'NET-2M production Continue component; not a UI/race replay':'NET-2L Continue barrier component; not a UI/race replay');
  assert.equal(manifest.commonAdmission,manifest.continueAdmission===true);
  assert.deepEqual(manifest.calls.filter(c=>c.role==='host').map(c=>c.callsite),['0x4c588d','0x4c58af']);
  assert.deepEqual(manifest.calls.filter(c=>c.role==='client').map(c=>c.callsite),['0x4c59f0','0x4c5a0c']);
 }
 const blockedScenario='retention'+blockedPhase;
 if(blockedPhase===8){
  assert(['NET-2J runtime barrier8 component; not an Escape/UI/race replay','NET-2K runtime barrier8 component; not an Escape/UI/race replay'].includes(manifest.scope));
  assert.equal(manifest.calls.length,2);
  for(const c of manifest.calls){assert.equal(c.phase,8);assert.equal(c.callsite,'0x4c56c7');}
 }
 for(const [key,file] of [['generatedHeader','net2h_fixture.h'],['mappedImage','guest-image.bin']]){
  assert.deepEqual(manifest[key],built[key],'Build and fixture mismatch');
  const data=fs.readFileSync(path.join(fixture,file));assert.equal(data.length,manifest[key].size);
  assert.equal(crypto.createHash('sha256').update(data).digest('hex'),manifest[key].sha256);
 }
 assert(output.startsWith(root+path.sep+'local'+path.sep)||output.startsWith(root+path.sep+'build'+path.sep));
 assert(Number.isInteger(repeats)&&repeats>=1&&repeats<=100);
 fs.mkdirSync(output,{recursive:false});
 async function run(scenario,iteration){
  const relayEvents=[],wire=[],incomingData={host:[],client:[]},children={},rows={},prepared=new Set(),drained=new Set(),blocked=[];
  // Node's standard WebSocket sends no Origin. This ephemeral test server
  // accepts that explicit test origin; production relay defaults are unchanged.
  const relay=createRelay({port:0,origins:[undefined],log:s=>relayEvents.push(s)});
  const port=await relay.listen();let timer;
  try{
   await new Promise((resolve,reject)=>{
    let hostStarted=false,clientStarted=false,finished=0,oldStopReady=false,clientWaitingSeven=false;
    const ready=new Set();
    timer=setTimeout(()=>reject(Error('NET2H watchdog: original native sequence did not complete')),30000);
    for(const role of ['host','client']){
     rows[role]={text:'',records:[],pid:null};
     const child=fork(__filename,[js,'--child',role,scenario,String(port),fixture,...(automaticRoles?['--automatic-roles']:[])],{stdio:['ignore','pipe','pipe','ipc']});children[role]=child;
     let stdout='';
     child.stdout.on('data',data=>{
      rows[role].text+=data;assert(rows[role].text.length<2*1024*1024,'Bounded log exceeded');
      stdout+=data;
      for(let at;(at=stdout.indexOf('\n'))>=0;){
       const line=stdout.slice(0,at);stdout=stdout.slice(at+1);
       if(line.startsWith('NET2R-WAITING ')){
        assert.equal(role,'client');assert.equal(scenario,'inverse7');
        children.host.send({command:'go'});continue;
       }
       const match=/^(NET2H-[A-Z]+) (\{.*\})$/.exec(line);if(!match)continue;
       const value=JSON.parse(match[2]);rows[role].records.push({event:match[1],...value});
       if(match[1]==='NET2H-EARLYWAIT'&&earlyQuit){
        assert.equal(role,'client');assert.equal(value.phase,7);assert.equal(value.callbacks,1);assert.equal(value.request,0);
        clientWaitingSeven=true;if(expectHostBlocked&&oldStopReady)resolve();
       }
       if(match[1]==='NET2H-READY'){
        prepared.add(role);
        if(prepared.size===2){
         if(scenario==='inverse7')children.client.send({command:'go'});
         else for(const c of Object.values(children))c.send({command:'go'});
        }
       }
       if(match[1]==='NET2H-BLOCKED'){
        assert([blockedScenario,'inverse7'].includes(scenario));blocked.push(role);
        assert.equal(value.phase,continueChain?(role==='host'?9:1):blockedPhase);
        assert(value.pendingWithBytes>=512);
        const order=scenario==='inverse7'?['client','host']:finish||summary||earlyQuit?['host']:continueChain?['host','client']:['client','host'];
        assert.deepEqual(blocked,order.slice(0,blocked.length));
        if(expectClientBlocked&&scenario==='inverse7'&&role==='client'){
         assert.equal(value.queued,6);assert.equal(value.consumed,0);
         assert.equal(value.depth,1);assert(value.waiting>0);
         assert(rows.client.text.includes('NET2R-POLICY oldHostOnly=1 clock=0 request=0 callbacks=0'));
         resolve();continue;
        }
        if(expectHostBlocked&&(summary||earlyQuit)&&role==='host'){
         assert.equal(value.queued,6);assert.equal(value.consumed,0);
         assert(rows.host.text.includes((earlyQuit?'NET3A':'NET2S')+'-POLICY missingScope=1 clock=0 callbacks=0'));
         oldStopReady=true;
         if(earlyQuit?clientWaitingSeven:drained.has('client'))resolve();
         continue;
        }
        // Admit the client first. Its ORIGINAL reply must reach the still-held
        // host, which records its own queued-six-byte stop before admission.
        children[role].send({command:'resume'});
       }
       if(match[1]==='NET2H-DRAINED'){
        drained.add(role);if(drained.size===2)for(const c of Object.values(children))c.send({command:'cleanup'});
        if(expectHostBlocked&&oldStopReady&&role==='client')resolve();
       }
      }
     });
     child.stderr.on('data',data=>{rows[role].text+=data;});
     child.on('error',reject);
     child.on('message',m=>{
      if(m.event==='transportReady'){
       rows[role].pid=m.pid;ready.add(role);
       if(ready.size===2&&!hostStarted){hostStarted=true;children.host.send({command:'main'});}
      }else if(m.event==='listening'){
       assert.equal(role,'host');assert(ready.has('client'),'Client runtime must be ready before native connect');
       if(!clientStarted){clientStarted=true;children.client.send({command:'main'});}
      }else if(m.event==='incoming'){
       const packet=unpack(Buffer.from(m.envelope,'base64'));
       if(packet.op===OP.DATA)incomingData[role].push(packet.data.toString('hex'));
       relayEvents.push(role+' RX '+JSON.stringify({...packet,data:packet.data.toString('hex')}));
      }else if(m.event==='wire'){
       const envelope=Buffer.from(m.envelope,'base64'),packet=unpack(envelope);
       relayEvents.push(role+' TX '+JSON.stringify({...packet,data:packet.data.toString('hex')}));
       if(packet.op===OP.DATA){
        assert.equal(packet.data.length,6);assert.equal(packet.data.readUInt16BE(0),4);assert.equal(packet.data[2],4);
        wire.push({role,phase:packet.data.readUInt16LE(4),bytes:packet.data.toString('hex')});
       }
      }
     });
     child.on('close',(code,signal)=>{
      rows[role].code=code;rows[role].signal=signal;
      if(code!==0)return reject(Error(role+' failed: '+code+' '+signal));
      if(++finished===2)resolve();
     });
    }
   });
   if(expectHostBlocked&&summary){
    assert.deepEqual(blocked,['host']);
    assert.deepEqual(wire.map(x=>[x.role,x.phase]),[['host',33],['client',33]]);
    assert(rows.client.records.some(x=>x.event==='NET2H-COMPLETE'&&x.phase===33));
    return {scenario,iteration,expectedBlocked:true,roles:Object.fromEntries(Object.entries(rows).map(([k,v])=>[k,{pid:v.pid,records:v.records}])),wire,relayEvents};
   }
   if(expectHostBlocked&&earlyQuit){
    assert.deepEqual(blocked,['host']);assert.deepEqual(wire.map(x=>[x.role,x.phase]),[['host',32],['client',32]]);
    assert(rows.client.records.some(x=>x.event==='NET2H-COMPLETE'&&x.phase===32));
    assert(rows.client.records.some(x=>x.event==='NET2H-EARLYWAIT'&&x.phase===7));
    return {scenario,iteration,expectedBlocked:true,roles:Object.fromEntries(Object.entries(rows).map(([k,v])=>[k,{pid:v.pid,records:v.records}])),wire,relayEvents};
   }
   if(expectClientBlocked&&scenario==='inverse7'){
    assert.deepEqual(blocked,['client']);assert.equal(wire.length,1);
    assert.equal(wire[0].role,'host');assert.equal(wire[0].phase,7);
    return {scenario,iteration,expectedBlocked:true,roles:Object.fromEntries(Object.entries(rows).map(([k,v])=>[k,{pid:v.pid,records:v.records}])),wire,relayEvents};
   }
   const expected=(scenario===blockedScenario||scenario==='inverse7')&&!continueChain&&!earlyQuit?[blockedPhase]:manifest.calls.filter(c=>c.role==='host').map(c=>c.phase);
   assert.notEqual(rows.host.pid,rows.client.pid);
   for(const role of ['host','client']){
    const r=rows[role].records;
    assert.equal(r.filter(x=>x.event==='NET2H-PASS').length,1);
    const threads=r.filter(x=>x.event==='NET2H-THREAD');assert.equal(threads.length,2);
    assert.equal(threads[0].kind,'main');assert.equal(threads[1].kind,'receiver');
    for(const field of ['guestThread','hostThread','fs'])assert.notEqual(threads[0][field],threads[1][field]);
    assert.deepEqual(r.filter(x=>x.event==='NET2H-COMPLETE').map(x=>x.phase),expected);
    assert.deepEqual(wire.filter(x=>x.role===role).map(x=>x.phase),expected);
    assert.deepEqual(incomingData[role],wire.filter(x=>x.role!==role).map(x=>x.bytes),'Exact ordered TCP payload delivery');
    const callbackPC=role==='host'?'0x4a6c8b':'0x4a6ccd';
    assert.deepEqual(r.filter(x=>x.pc===callbackPC).map(x=>x.phase),expected);
    assert.equal(r.find(x=>x.event==='NET2H-TRANSPORT').consumed,6*expected.length);
    if(inverseMode){
     const policyLine=rows[role].text.split('\n').find(x=>x.startsWith('NET2I-POLICY '));
     const policy=JSON.parse(policyLine.slice('NET2I-POLICY '.length));
     assert([5,6,7].includes(policy.schema));assert.equal(policy.callbacks.find(x=>x.phase===7).count,1);
     assert.equal(policy.waitOutcomes.ackConsumed,role==='host'?1:0);
     assert.equal(policy.waitOutcomes.timeoutBranches,0);assert.equal(policy.waitOutcomes.inactivePeerBranches,0);
     assert.equal(policy[role==='host'?'hostFinish7':'clientFinish7'].nativeReturns,1);
    }
    if(earlyQuit){
     const policy=JSON.parse(rows[role].text.split('\n').find(x=>x.startsWith('NET2I-POLICY ')).slice('NET2I-POLICY '.length));
     assert.equal(policy.schema,7);
     for(const phase of [32,7])assert.equal(policy.callbacks.find(x=>x.phase===phase).count,1);
     assert.equal(policy.waitOutcomes.ackConsumed,role==='host'?2:0);
     assert.equal(policy.waitOutcomes.timeoutBranches,0);assert.equal(policy.waitOutcomes.inactivePeerBranches,0);
     assert.equal(policy.hostEarlyQuit32.nativeReturns,role==='host'?1:0);
     assert.equal(policy.hostEarlyQuit32.calls,role==='host'?policy.hostEarlyQuit32.scopeExits:0);
     assert.equal(policy[role==='host'?'hostFinish7':'clientFinish7'].nativeReturns,1);
     assert.equal(r.filter(x=>x.event==='NET2H-QUITCONTROL').length,1);
     assert.deepEqual(r.filter(x=>x.event==='NET2H-TEARDOWN').map(x=>[x.pc,x.inputEnabled]),[['0x4c5573',1],['0x4c559d',0]]);
    }
    if(summary){
     const policy=JSON.parse(rows[role].text.split('\n').find(x=>x.startsWith('NET2I-POLICY ')).slice('NET2I-POLICY '.length));
     assert([6,7].includes(policy.schema));assert.equal(policy.callbacks.find(x=>x.phase===33).count,1);
     assert.equal(policy.waitOutcomes.ackConsumed,role==='host'?1:0);
     assert.equal(policy.waitOutcomes.timeoutBranches,0);assert.equal(policy.waitOutcomes.inactivePeerBranches,0);
     assert.equal(policy.hostSummary33.nativeReturns,role==='host'?1:0);
     assert.equal(policy.hostSummary33.calls,role==='host'?policy.hostSummary33.scopeExits:0);
    }
   }
   if(scenario===blockedScenario||scenario==='inverse7'){
    assert.deepEqual(blocked,scenario==='inverse7'?['client','host']:finish||summary||earlyQuit?['host']:continueChain?['host','client']:['client','host']);
    for(const role of ['host','client'])assert.equal(rows[role].records.filter(x=>x.event==='NET2H-BLOCKED').length,(finish||summary||earlyQuit)&&scenario!=='inverse7'&&role==='client'?0:1);
   }
   return {scenario,iteration,roles:Object.fromEntries(Object.entries(rows).map(([k,v])=>[k,{pid:v.pid,code:v.code,records:v.records}])),wire,relayEvents};
  }finally{
   clearTimeout(timer);
   for(const c of Object.values(children))if(c.exitCode===null)c.kill();
   await relay.close();
   fs.writeFileSync(path.join(output,scenario+'-'+iteration+'-relay.json'),JSON.stringify(relayEvents,null,2)+'\n');
   for(const role of ['host','client'])fs.writeFileSync(path.join(output,scenario+'-'+iteration+'-'+role+'.log'),rows[role]?.text||'');
  }
 }
 (async()=>{
  const results=[];
  for(let i=0;i<repeats;++i)for(const scenario of expectHostBlocked?[blockedScenario]:expectClientBlocked?['inverse7']:inverseMode?['inverse7','sequence']:[blockedScenario,'sequence']){
   results.push(await run(scenario,i));
   fs.writeFileSync(path.join(output,'results.json'),JSON.stringify(results,null,2)+'\n');
   console.log('NET2H-PAIR-PASS '+scenario+' repetition='+i);
  }
 })().catch(e=>{console.error(e);process.exitCode=1;});
}
