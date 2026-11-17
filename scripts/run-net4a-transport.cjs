'use strict';
// Isolated adapter/relay test. Payloads are opaque test bytes, never EA messages.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {fork}=require('node:child_process');
const http=require('node:http'),crypto=require('node:crypto');
const {createRelay,pack,unpack,OP,WINDOW,CHUNK}=require('../experiments/net1/relay.cjs');
if(process.argv[2]==='--child'){
 const [file,port,fixed]=process.argv.slice(3);let ws,pump;
 const runtime=require(path.resolve(file));
 runtime.onRuntimeInitialized=()=>{
  runtime._net4a_init(Number(fixed));ws=new WebSocket('ws://127.0.0.1:'+port+'/net1');ws.binaryType='arraybuffer';
  ws.onopen=()=>ws.send(pack(OP.HELLO,0,Number(fixed)));
  ws.onmessage=e=>{
   const data=Buffer.from(e.data),m=unpack(data);const p=runtime._malloc(data.length);runtime.HEAPU8.set(data,p);runtime._net4a_receive(p,data.length);runtime._free(p);
   process.send({kind:'wire',op:m.op,id:m.id,a:m.a,b:m.b,size:m.data.length});
   if(m.op===OP.READY){process.send({kind:'address',ip:m.a});runtime.callMain([]);}
  };
  ws.onerror=()=>{console.error('NET4A WebSocket error');process.exit(1);};
  pump=setInterval(()=>{for(;;){const p=runtime._net4a_take();if(!p)break;const n=runtime.HEAPU32[p>>>2];ws.send(Buffer.from(runtime.HEAPU8.subarray(p+4,p+4+n)));}},1);
 };
 runtime.onExit=code=>{clearInterval(pump);ws?.close();process.exit(code);};
 process.on('message',cmd=>{
  const bytes=Buffer.from(cmd.hex||'','hex'),p=runtime._malloc(Math.max(1,bytes.length));runtime.HEAPU8.set(bytes,p);
  runtime._net4a_command(cmd.id,cmd.op,cmd.a||0,cmd.b||0,cmd.c||0,p,bytes.length);runtime._free(p);
 });
}else{
 const file=path.resolve(process.argv[2]||''),output=path.resolve(process.argv[3]||'local/net4a-results');
 const repetitions=Number(process.argv[4]||2);assert(Number.isInteger(repetitions)&&repetitions>0&&repetitions<=20);
 assert(fs.existsSync(file));fs.mkdirSync(output,{recursive:false});
 let nextID=0;const results=[];
 async function scenario(mode,iteration){
  const relay=createRelay({port:0,maxEndpoints:3,origins:[undefined],log:()=>{}}),port=await relay.listen();const peers=[];let fourthRejected=false;
  async function spawn(label,fixed=0){
   const child=fork(__filename,['--child',file,String(port),String(fixed)],{stdio:['ignore','pipe','pipe','ipc']});
   const row={label,fixed,pid:child.pid,child,wire:[],stderr:'',text:'',pending:new Map()};peers.push(row);
   let resolveReady,rejectReady;const ready=new Promise((r,j)=>{resolveReady=r;rejectReady=j;});let stdout='';
   const timer=setTimeout(()=>rejectReady(Error('Guest ready timeout '+label)),10000);
   child.on('message',m=>{if(m.kind==='address')row.ip=m.ip;if(m.kind==='wire')row.wire.push(m);});
   child.stderr.on('data',b=>{row.stderr+=b;assert(row.stderr.length<1024*1024);});
   child.stdout.on('data',b=>{
    row.text+=b;stdout+=b;assert(row.text.length<3*1024*1024);
    for(;;){const at=stdout.indexOf('\n');if(at<0)break;const line=stdout.slice(0,at);stdout=stdout.slice(at+1);
     if(line==='NET4A-READY'){clearTimeout(timer);resolveReady(row);}
     if(line.startsWith('NET4A-RESULT ')){const result=JSON.parse(line.slice(13));const pending=row.pending.get(result.id);assert(pending,'Unrequested result');row.pending.delete(result.id);clearTimeout(pending.timer);pending.resolve(result);}
    }
   });
   row.exit=new Promise(resolve=>child.on('exit',code=>{clearTimeout(timer);row.code=code;for(const p of row.pending.values()){clearTimeout(p.timer);p.reject(Error(label+' exited '+code));}row.pending.clear();if(!row.ip)rejectReady(Error(label+' registration failed'));resolve(code);}));
   row.call=(op,a=0,b=0,c=0,bytes=Buffer.alloc(0))=>new Promise((resolve,reject)=>{const id=++nextID;const timer=setTimeout(()=>{row.pending.delete(id);reject(Error('Command timeout '+label+'/'+op));},10000);row.pending.set(id,{resolve,reject,timer});child.send({id,op,a,b,c,hex:bytes.toString('hex')});});
   await ready;return row;
  }
  const val=async(p,op,a,b,c,bytes)=>{const r=await p.call(op,a,b,c,bytes);return r.value;};
  const ok=async(...args)=>assert.equal(await val(...args),0);
  const claim=async(p,role,error=0)=>assert.equal(await val(p,1,role),error);
  const handles=hs=>{const b=Buffer.alloc(hs.length*4);hs.forEach((h,i)=>b.writeUInt32LE(h,4*i));return b;};
  const waitReadable=async(p,hs)=>{
   const start=performance.now();for(;;){const r=await p.call(9,0,0,0,handles(hs));if(r.ready.length)return r.ready;assert(performance.now()-start<5000,'Readiness timeout');await new Promise(r=>setTimeout(r,1));}
  };
  const receive=async(p,h,n,flags=0)=>{const r=await p.call(8,h,n,flags);assert.notEqual(r.value,0xffffffff,'Unexpected recv error '+r.error);assert.equal(r.hex.length,2*r.value);return Buffer.from(r.hex,'hex');};
  const receiveAll=async(p,h,n)=>{const chunks=[];let size=0;while(size<n){await waitReadable(p,[h]);const b=await receive(p,h,Math.min(CHUNK,n-size));assert(b.length);chunks.push(b);size+=b.length;}return Buffer.concat(chunks);};
  const exchange=async(p,h,q,other,bytes)=>{assert.equal(await val(p,7,h,0,0,bytes),bytes.length);assert.deepEqual(await receiveAll(q,other,bytes.length),bytes);};
  let host,c1,c2;
  const fixed=mode==='automatic'?[0,0,0]:mode==='fixed-clients'?[0,2,2]:[1,0,2];
  try{
   // Endpoint order is deliberately unrelated to role, including HOST last.
   c1=await spawn('c1',fixed[1]);c2=await spawn('c2',fixed[2]);host=await spawn('host',fixed[0]);
   assert.equal(new Set([host.ip,c1.ip,c2.ip]).size,3);
   await claim(c1,2);await claim(c2,2);
   const noHost=await c1.call(2);assert.notEqual(noHost.value,0xffffffff);
   if(!host.fixed){const failed=await c1.call(6,noHost.value,0x0100000a,9803);assert.equal(failed.value,0xffffffff);assert.equal(failed.error,10061);}
   await ok(c1,10,noHost.value);await claim(host,1);
   if(!c1.fixed){await claim(c1,1,10048);await claim(c1,2);}
   await new Promise((resolve,reject)=>{
    const req=http.request({hostname:'127.0.0.1',port,path:'/net1',headers:{Connection:'Upgrade',Upgrade:'websocket','Sec-WebSocket-Version':'13','Sec-WebSocket-Key':crypto.randomBytes(16).toString('base64')}},res=>{try{assert.equal(res.statusCode,503);fourthRejected=true;res.resume();resolve();}catch(e){reject(e);}});
    req.setTimeout(3000,()=>req.destroy(Error('Capacity timeout')));req.on('error',reject);req.on('upgrade',(_,socket)=>{socket.destroy();reject(Error('Fourth endpoint admitted'));});req.end();
   });
   if(mode==='automatic'){
    const peerListener=await val(c2,2);await ok(c2,3,peerListener,0,9803);await ok(c2,4,peerListener);
    const peerSocket=await val(c1,2);const refused=await c1.call(6,peerSocket,c2.ip,9803);assert.equal(refused.value,0xffffffff);assert.equal(refused.error,10061);
    await ok(c1,10,peerSocket);await ok(c2,10,peerListener);
   }
   let listener=await val(host,2);await ok(host,3,listener,0,9803);await ok(host,4,listener);
   async function connect(p){const h=await val(p,2);assert.notEqual(h,0xffffffff);await ok(p,6,h,0x0100000a,9803);const local=await p.call(12,h);assert.equal(local.value,0);assert.equal(local.ip,p.ip);assert(local.port>=49152);await waitReadable(host,[listener]);const r=await host.call(5,listener);assert.notEqual(r.value,0xffffffff);assert.equal(r.ip,p.ip);assert.equal(r.port,local.port);return {p,h,remote:r.value};}
   let a=await connect(c1),b=await connect(c2);assert.notEqual(a.remote,b.remote);
   const p1=Buffer.from('NET4A isolated stream A\0\xff'),p2=Buffer.from('NET4A isolated stream B\0\xfe');
   await Promise.all([exchange(c1,a.h,host,a.remote,p1),exchange(c2,b.h,host,b.remote,p2)]);
   await Promise.all([exchange(host,a.remote,c1,a.h,p2),exchange(host,b.remote,c2,b.h,p1)]);
   // Simultaneous readiness and overlapping client-local stream IDs are isolated.
   await val(c1,7,a.h,0,0,p1);await val(c2,7,b.h,0,0,p2);
   let seen=[];for(let i=0;i<30&&seen.length<2;i++){const r=await host.call(9,0,0,0,handles([a.remote,b.remote]));seen=r.ready;await new Promise(r=>setTimeout(r,1));}assert.deepEqual(seen,[a.remote,b.remote]);
   assert.deepEqual(await receive(host,a.remote,5,2),p1.subarray(0,5));assert.deepEqual(await receive(host,a.remote,5),p1.subarray(0,5));assert.deepEqual(await receiveAll(host,a.remote,p1.length-5),p1.subarray(5));assert.deepEqual(await receiveAll(host,b.remote,p2.length),p2);
   if(!c1.fixed){await claim(c1,0,10056);await claim(c1,2);}
   // Saturate one direction, prove the other stream still transfers, then return credit.
   await ok(host,13,a.remote,1);const full=Buffer.alloc(CHUNK,0x71);
   for(let i=0;i<WINDOW/CHUNK;i++)assert.equal(await val(host,7,a.remote,0,0,full),CHUNK);
   const saturated=await host.call(7,a.remote,0,0,Buffer.from('x'));assert.equal(saturated.value,0xffffffff);assert.equal(saturated.error,10035);
   await exchange(host,b.remote,c2,b.h,p1);assert.deepEqual(await receiveAll(c1,a.h,WINDOW),Buffer.alloc(WINDOW,0x71));
   const creditStart=performance.now();
   for(;;){const recovered=await host.call(7,a.remote,0,0,p1);if(recovered.value!==0xffffffff){assert.equal(recovered.value,p1.length);break;}assert.equal(recovered.error,10035);assert(performance.now()-creditStart<5000,'Credit not restored');await new Promise(r=>setTimeout(r,1));}
   assert.deepEqual(await receiveAll(c1,a.h,p1.length),p1);
   await exchange(c2,b.h,host,b.remote,p2);
   // Abrupt CLIENT1 loss resets only its HOST stream. CLIENT2 remains live.
   c1.child.kill();await c1.exit;await waitReadable(host,[a.remote]);const dead=await host.call(8,a.remote,1);assert.equal(dead.value,0xffffffff);assert.equal(dead.error,10054);await ok(host,10,a.remote);
   await exchange(c2,b.h,host,b.remote,p1);
   c1=await spawn('c1-rejoin',fixed[1]);await claim(c1,2);assert.notEqual(c1.ip,c2.ip);a=await connect(c1);await exchange(c1,a.h,host,a.remote,p2);
   // HOST loss reaches both clients; they retain independent role registrations.
   host.child.kill();await host.exit;
   for(const endpoint of [a,b]){await waitReadable(endpoint.p,[endpoint.h]);const dead=await endpoint.p.call(8,endpoint.h,1);assert.equal(dead.value,0xffffffff);assert.equal(dead.error,10054);await ok(endpoint.p,10,endpoint.h);}
   host=await spawn('host-rejoin',fixed[0]);await claim(host,1);listener=await val(host,2);await ok(host,3,listener,0,9803);await ok(host,4,listener);
   a=await connect(c1);b=await connect(c2);await exchange(c1,a.h,host,a.remote,p1);await exchange(c2,b.h,host,b.remote,p2);
   // Graceful half-close preserves buffered bytes and the reverse direction.
   assert.equal(await val(c1,7,a.h,0,0,p1),p1.length);await ok(c1,11,a.h,1);assert.deepEqual(await receiveAll(host,a.remote,p1.length),p1);await waitReadable(host,[a.remote]);assert.equal((await receive(host,a.remote,1)).length,0);await exchange(host,a.remote,c1,a.h,p2);await exchange(host,b.remote,c2,b.h,p1);
   for(const e of [a,b]){await ok(e.p,10,e.h);await ok(host,10,e.remote);}await ok(host,10,listener);
   for(const p of [c1,c2,host]){await claim(p,0);p.child.send({id:++nextID,op:0});assert.equal(await p.exit,0);}
   results.push({mode,iteration,fourthRejected,roleMode:fixed,processes:peers.map(p=>({label:p.label,pid:p.pid,ip:p.ip,code:p.code,wireEvents:p.wire.length})),EAExecuted:false,VMPolicyChanged:false});
   console.log('NET4A-PASS',mode,iteration,'three WASM guests, real Winsock/relay streams, bidirectional isolation, credit, half-close, disconnect and rejoin');
  }finally{
   fs.writeFileSync(path.join(output,mode+'-'+iteration+'-events.json'),JSON.stringify(peers.map(p=>({label:p.label,ip:p.ip,wire:p.wire})),null,2)+'\n');
   for(const p of peers){if(p.child.exitCode===null&&p.child.signalCode===null)p.child.kill();fs.writeFileSync(path.join(output,mode+'-'+iteration+'-'+p.label+'.log'),p.text+p.stderr);}
   await relay.close();fs.writeFileSync(path.join(output,'results.json'),JSON.stringify(results,null,2)+'\n');
  }
 }
 (async()=>{for(let i=0;i<repetitions;i++)for(const mode of ['automatic','mixed','fixed-clients'])await scenario(mode,i);})().catch(e=>{console.error(e);process.exitCode=1;});
}
