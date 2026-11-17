'use strict';
// Native network and Start preflight. No ready flags, EA records or ACK writes.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {fork}=require('node:child_process');
const crypto=require('node:crypto');
const {createRelay,capacityOverlay,unpack}=require('../experiments/net4d1/relay.cjs');
if(process.argv[2]==='--child'){
 const [file,fixture,role,name,port]=process.argv.slice(3);
 global.location={search:''};
 const WebSocketBase=global.WebSocket;
 let wireSequence=0;
 function trace(direction,data){
  const m=unpack(Buffer.from(data));
  if(++wireSequence<=256)process.send({wire:{sequence:wireSequence,direction,op:m.op,stream:m.id,a:m.a,b:m.b,
   payloadBytes:m.data.length,payloadSHA256:crypto.createHash('sha256').update(m.data).digest('hex'),
   prefix:m.data.subarray(0,16).toString('hex')}});
 }
 // Node-only plumbing: keep the real byte transport; redirect its fixed test
 // endpoint to this run's ephemeral relay, never to the live relay on 8004.
 global.WebSocket=class extends WebSocketBase{
  constructor(url,protocols){assert.equal(url,'ws://127.0.0.1:8004/net1');super('ws://127.0.0.1:'+port+'/net1',protocols);this.addEventListener('message',e=>trace('received',e.data));}
  send(data){super.send(data);trace('sent',data);}
 };
 const runtime=require(path.resolve(file));
 runtime.onRuntimeInitialized=()=>{runtime.FS.writeFile('/guest-image.bin',fs.readFileSync(path.join(fixture,'guest-image.bin')));runtime.callMain([role,name]);};
 process.on('message',m=>runtime._net4d1_command(m.id,m.op));
 runtime.onExit=code=>process.exit(code);
}else{
 const [fileArg,fixtureArg,outArg,nArg]=process.argv.slice(2);
 const file=path.resolve(fileArg),fixture=path.resolve(fixtureArg),out=path.resolve(outArg),n=Number(nArg);
 assert([2,3,4,8].includes(n));
 const root=path.resolve(__dirname,'..');
 assert(out.startsWith(root+path.sep+'local'+path.sep)||out.startsWith(root+path.sep+'build'+path.sep));
 const manifest=JSON.parse(fs.readFileSync(path.join(fixture,'evidence.json')));
 const built=JSON.parse(fs.readFileSync(path.join(path.dirname(file),'net4d1-inputs.json')));
 for(const [key,name] of [['generatedHeader','net2h_fixture.h'],['mappedImage','guest-image.bin']]){
  const data=fs.readFileSync(path.join(fixture,name));assert.equal(data.length,manifest[key].size);
  assert.equal(crypto.createHash('sha256').update(data).digest('hex'),manifest[key].sha256);
 }
 assert.equal(built.fixtureSHA256,manifest.generatedHeader.sha256);
 fs.mkdirSync(out,{recursive:false});
 const peers=[],timeline=[],relayEvents=[],wire=[];let serial=0,port=0;
 const began=process.hrtime.bigint();
 const elapsed=()=>Number(process.hrtime.bigint()-began)/1e6;
 const relay=createRelay({port:0,maxEndpoints:n,origins:[undefined],log:text=>relayEvents.push({ms:elapsed(),text})});
 async function spawn(role,index){
  const name='N4D1'+(role==='host'?'H':'C')+index;
  const child=fork(__filename,['--child',file,fixture,role,name,String(port)],{stdio:['ignore','pipe','pipe','ipc']});
  const p={role,name,index,child,text:'',error:'',pending:new Map()};peers.push(p);
  child.on('message',m=>{if(m.wire)wire.push({ms:elapsed(),name,...m.wire});});
  let resolveReady,rejectReady;const ready=new Promise((r,j)=>{resolveReady=r;rejectReady=j;});
  const timeout=setTimeout(()=>rejectReady(Error('Native init timeout '+name)),20000);let pending='';
  child.stdout.on('data',b=>{pending+=b;for(;;){const end=pending.indexOf('\n');if(end<0)break;const line=pending.slice(0,end);pending=pending.slice(end+1);
   if(line==='NET4D1-READY'){p.text+=line+'\n';clearTimeout(timeout);resolveReady(p);}
   if(line.startsWith('NET4D1-EVENTS '))p.native=JSON.parse(line.slice('NET4D1-EVENTS '.length));
   if(line.startsWith('NET4D1-VM '))p.vm=JSON.parse(line.slice('NET4D1-VM '.length));
   if(line.startsWith('NET4D1-PREFLIGHT '))p.preflight=JSON.parse(line.slice('NET4D1-PREFLIGHT '.length));
   if(line.startsWith('NET4D1-RESULT ')){
    const r=JSON.parse(line.slice('NET4D1-RESULT '.length));r.native=p.native;r.preflight=p.preflight;r.vm=p.vm;p.latest=r;
    const key=JSON.stringify([r.state.sessionRaw,r.state.players,r.state.optionsRaw,r.preflight]);
    if(key!==p.key){p.key=key;p.text+=JSON.stringify({ms:elapsed(),result:r})+'\n';}else p.coalesced=(p.coalesced||0)+1;
    const c=p.pending.get(r.id);if(c){clearTimeout(c.timer);p.pending.delete(r.id);timeline.push({ms:elapsed(),name:p.name,op:c.op,result:r.result,machines:r.state.machineCount,localMachine:r.state.localMachine,failurePC:r.preflight.failurePC});c.resolve(r);}
   }
  }});
  child.stderr.on('data',b=>{p.error+=b;if(p.error.length>2*1024*1024){child.kill();rejectReady(Error('Diagnostic bound '+name));}});
  child.on('exit',code=>{clearTimeout(timeout);p.code=code;rejectReady(Error(name+' exited '+code));for(const c of p.pending.values()){clearTimeout(c.timer);c.reject(Error(name+' exited '+code));}});
  p.call=op=>new Promise((resolve,reject)=>{const id=++serial;const timer=setTimeout(()=>{p.pending.delete(id);reject(Error('Native command timeout '+name+'/'+op));},15000);p.pending.set(id,{resolve,reject,timer,op});child.send({id,op});});
  await ready;return p;
 }
 const delay=ms=>new Promise(r=>setTimeout(r,ms));
 async function join(c){for(const op of [2,3,4])assert.equal((await c.call(op)).result,1,c.name+' join op '+op);}
 async function coherent(host,clients){
  for(let i=0;i<100;i++){
   const all=[await host.call(5),...await Promise.all(clients.map(c=>c.call(5)))];
   const h=all[0].state;
   if(all.every(r=>r.state.machineCount===all.length&&r.state.sharedSessionHashExcludingLocalMachine===h.sharedSessionHashExcludingLocalMachine&&r.state.optionsRaw===h.optionsRaw)){
    assert.deepEqual(all.map(r=>r.state.localMachine).sort((a,b)=>a-b),Array.from({length:all.length},(_,j)=>j));
    assert.deepEqual(h.slotToMachine.filter(x=>x>=0).sort((a,b)=>a-b),Array.from({length:all.length},(_,j)=>j));
    return all;
   }
   await delay(10);
  }throw Error('Native membership not coherent');
 }
 let result={pass:false,n};
 (async()=>{
  let tick;
  try{
   port=await relay.listen();const host=await spawn('host',0),clients=[];
   for(let i=1;i<n;i++)clients.push(await spawn('client',i));
   assert.equal((await host.call(1)).result,1);
   let ticking=false;tick=setInterval(async()=>{if(ticking)return;ticking=true;try{await host.call(5);}catch(e){clearInterval(tick);console.error(e);}finally{ticking=false;}},10);
   for(const c of clients)await join(c);
   let snapshot=await coherent(host,clients);
   // An actual native leave/rejoin also checks that another client's session
   // survives and that native machine IDs are reassigned without fabricated slots.
   await clients[0].call(6);await coherent(host,clients.slice(1));
   await join(clients[0]);snapshot=await coherent(host,clients);
   clearInterval(tick);tick=null;
   const attempts=[];
   for(const p of peers){
    const metadata=await p.call(8);assert.equal(metadata.result,0);assert.equal(metadata.preflight.catalogHead,0);
    const before=await p.call(5),started=await p.call(7);
    assert.equal(started.result,0);assert.equal(started.preflight.startEntries,1);
    assert.equal(started.preflight.failurePC,p.role==='host'?0x49ac38:0x49ac78);
    assert.equal(started.preflight.barrierCalls,0);
    assert.equal(started.state.sessionRaw,before.state.sessionRaw);
    assert.deepEqual(started.state.players,before.state.players);
    assert(started.state.players.every(x=>x.byte08===0));
    attempts.push({name:p.name,role:p.role,metadata,start:started});
   }
   assert.equal(relayEvents.filter(x=>x.text.includes('connected virtual stream')).length,n);
   assert(!relayEvents.some(x=>x.text.includes('relay-error')));
   const streams=[];
   for(const accepted of wire.filter(e=>e.name===host.name&&e.direction==='received'&&e.op===11)){
    const sourcePort=Buffer.from(accepted.prefix,'hex').readUInt16LE(0);
    const addresses=new Set(wire.filter(e=>e.direction==='received'&&e.op===8&&e.a===accepted.b).map(e=>e.name));
    const matches=wire.filter(e=>addresses.has(e.name)&&e.direction==='received'&&e.op===10&&e.a===sourcePort);
    assert.equal(matches.length,1,'Unique native peer/source port for Accepted');
    const connected=matches[0];
    const data=(name,direction,stream)=>wire.filter(e=>e.name===name&&e.direction===direction&&e.op===4&&e.stream===stream)
     .map(e=>({bytes:e.payloadBytes,sha256:e.payloadSHA256}));
    const outgoing=data(host.name,'sent',accepted.a),incoming=data(connected.name,'received',connected.stream);
    assert(outgoing.length>0);assert.deepEqual(incoming,outgoing,'Exact native payload delivery per connection');
    const replies=data(connected.name,'sent',connected.stream);
    assert.deepEqual(data(host.name,'received',accepted.a),replies);
    streams.push({client:connected.name,clientStream:connected.stream,hostStream:accepted.a,clientAddress:accepted.b,sourcePort,
     hostDataEnvelopes:outgoing.length,hostPayloadBytes:outgoing.reduce((s,e)=>s+e.bytes,0),clientDataEnvelopes:replies.length});
   }
   assert.equal(streams.length,n);
   result={pass:true,n,scope:'Native machine lobby/join/leave/rejoin and whole Start rejection, NOT race synchronization',
    nativeStartReached:true,raceBarriersReached:false,net4cStallReproduced:false,capacityOverlay,
    reason:'Frontend player records not initialized; native ready guard rejects Start; native car catalog lookup returns NULL',
    fixtureSHA256:built.fixtureSHA256,coreSHA256:built.coreSHA256,streams,snapshot,attempts};
   console.log('NET4D1 N='+n+' PASS native lobby; Start blocked before barriers (documented limitation)');
  }finally{
   if(tick)clearInterval(tick);
   for(const p of peers){p.child.kill();fs.writeFileSync(path.join(out,p.name+'.log'),p.text+p.error);}
   fs.writeFileSync(path.join(out,'timeline.json'),JSON.stringify({clock:'controller process.hrtime.bigint milliseconds since run start; receipt/completion times, not guest wait timestamps',wireLimitPerVM:256,timeline,relayEvents,wire},null,2)+'\n');
   fs.writeFileSync(path.join(out,'result.json'),JSON.stringify(result,null,2)+'\n');await relay.close();
  }
 })().catch(e=>{console.error(e);process.exitCode=1;});
}
