'use strict';

const assert=require('node:assert/strict');
const http=require('node:http');
const crypto=require('node:crypto');
const {spawn}=require('node:child_process');
const path=require('node:path');
const {once}=require('node:events');
const {test}=require('node:test');
const {createExperimentalRelay}=require('../experiments/net4g6a/relay.cjs');
const {pack,unpack,OP,CHUNK}=require('../experiments/net1/relay.cjs');

const HOST_ALIAS=0x0100000a;
const DEFAULT_ORIGIN='http://127.0.0.1:8001';
const LISTENER=0x10000;
const CLIENT_STREAM=7;

function upgradeStatus(port,path='/net1',origin=DEFAULT_ORIGIN){
 return new Promise((resolve,reject)=>{
  const req=http.request({hostname:'127.0.0.1',port,path,headers:{
   Origin:origin,Connection:'Upgrade',Upgrade:'websocket','Sec-WebSocket-Version':'13',
   'Sec-WebSocket-Key':crypto.randomBytes(16).toString('base64')
  }},res=>{res.resume();resolve(res.statusCode);});
  req.on('upgrade',(res,socket)=>{socket.destroy();resolve(res.statusCode);});
  req.on('error',reject);
  req.setTimeout(3000,()=>req.destroy(new Error('Upgrade timed out')));
  req.end();
 });
}

async function endpoint(port){
 const ws=new WebSocket(`ws://127.0.0.1:${port}/net1`);
 ws.binaryType='arraybuffer';
 const pending=[];
 let waiter;
 ws.addEventListener('message',event=>{
  const msg=unpack(Buffer.from(event.data));
  if(waiter){const resolve=waiter;waiter=undefined;resolve(msg);}
  else pending.push(msg);
 });
 const closed=once(ws,'close');
 await once(ws,'open',{signal:AbortSignal.timeout(3000)});
 function next(){
  if(pending.length)return Promise.resolve(pending.shift());
  assert(!waiter,'Only one reader per endpoint');
  return new Promise((resolve,reject)=>{
   const timer=setTimeout(()=>{waiter=undefined;reject(new Error('Transport message timed out'));},3000);
   waiter=msg=>{clearTimeout(timer);resolve(msg);};
  });
 }
 return {
  send:(...args)=>ws.send(pack(...args)),
  raw:data=>ws.send(data), next, pending, closed,
  close:()=>{ws.close();return closed;}
 };
}

async function register(port,t,role=0){
 const peer=await endpoint(port);
 t.after(()=>peer.close());
 peer.send(OP.HELLO,0,role);
 const msg=await expect(peer,OP.READY,0);
 peer.address=msg.a;
 return peer;
}

async function expect(peer,op,id,value){
 const msg=await peer.next();
 assert.equal(msg.op,op);
 assert.equal(msg.id,id);
 if(value!==undefined)assert.equal(msg.a,value);
 return msg;
}

async function claim(peer,role,serial){
 peer.send(OP.ROLE,0,role,serial);
 assert.equal((await expect(peer,OP.ROLE_READY,0,role)).b,serial);
}

async function connect(host,client,port,sourcePort,id=CLIENT_STREAM){
 const source=Buffer.alloc(2);
 source.writeUInt16LE(sourcePort);
 client.send(OP.CONNECT,id,port,HOST_ALIAS,source);
 const accepted=await expect(host,OP.ACCEPTED,LISTENER);
 assert.equal(accepted.b,client.address);
 assert.equal(accepted.data.readUInt16LE(),sourcePort);
 assert.notEqual(accepted.a,LISTENER);
 await expect(client,OP.CONNECTED,id,sourcePort);
 return accepted.a;
}

async function listen(t,opts={}){
 const relay=createExperimentalRelay({port:0,origins:[undefined,DEFAULT_ORIGIN],log:()=>{},...opts});
 const port=await relay.listen();
 t.after(()=>relay.close());
 return port;
}

for(let n=2;n<=8;++n)for(const reverse of n===2?[false]:[false,true]){
 test(`capacity 8 carries ${n} endpoints and rejoin (${reverse?'reverse':'direct'} order)`,async t=>{
 const port=await listen(t);
 const endpoints=[];
 for(let i=0;i<n;++i)endpoints.push(await register(port,t));
 assert.deepEqual(endpoints.map(p=>p.address),Array.from({length:n},(_,i)=>(i+3)*0x1000000+10));
 const [host]=endpoints.splice(reverse||n===2?n-1:0,1);
 const clients=reverse?endpoints.reverse():endpoints;
 if(n===8)assert.equal(await upgradeStatus(port),503);
 for(const [index,client] of clients.entries())await claim(client,2,index+1);
 clients[0].send(OP.CONNECT,CLIENT_STREAM,9803,HOST_ALIAS);
 await expect(clients[0],OP.FAILURE,CLIENT_STREAM,10061);
 await claim(host,1,n);
 clients[0].send(OP.ROLE,0,1,100);
 assert.equal((await expect(clients[0],OP.FAILURE,0,10048)).b,100);
 host.send(OP.LISTEN,LISTENER,9803);
 await expect(host,OP.LISTENING,LISTENER);
 const streams=[];
 for(const client of clients)streams.push(await connect(host,client,9803,49152));
 assert.equal(new Set(streams).size,n-1);

 const chunks=(index,marker)=>[Buffer.from([0,255,index,marker]),Buffer.alloc(CHUNK,index+marker),Buffer.from([255,marker])];
 for(const [i,client] of clients.entries()){
  for(const data of chunks(i,1))client.send(OP.DATA,CLIENT_STREAM,0,0,data);
  for(const data of chunks(i,32))host.send(OP.DATA,streams[i],0,0,data);
 }
 // The relay may interleave different streams, but it preserves each byte sequence.
 const received=new Map(streams.map(s=>[s,[]]));
 for(let i=0;i<streams.length*3;++i){
  const msg=await host.next();
  assert.equal(msg.op,OP.DATA);
  assert(received.has(msg.id),'Unexpected stream');
  received.get(msg.id).push(msg.data);
 }
 for(const [i,client] of clients.entries()){
  assert.deepEqual(received.get(streams[i]),chunks(i,1));
  for(const data of chunks(i,32))assert.deepEqual((await expect(client,OP.DATA,CLIENT_STREAM)).data,data);
 }
 const leaving=clients[0];
 const tail=Buffer.from([0,254,3,1,0,17]);
 leaving.send(OP.DATA,CLIENT_STREAM,0,0,tail);
 await leaving.close();
 assert.deepEqual((await expect(host,OP.DATA,streams[0])).data,tail);
 await expect(host,OP.RESET,streams[0],10054);
 if(clients.length>1){
  clients[1].send(OP.DATA,CLIENT_STREAM,0,0,tail);
  assert.deepEqual((await expect(host,OP.DATA,streams[1])).data,tail);
 }
 const rejoin=await register(port,t);
 assert.equal(rejoin.address,leaving.address);
 await claim(rejoin,2,101);
 rejoin.send(OP.DATA,CLIENT_STREAM,0,0,tail);
 await expect(rejoin,OP.FAILURE,CLIENT_STREAM,10038);
 const fresh=await connect(host,rejoin,9803,49152);
 assert(!streams.includes(fresh));
 rejoin.send(OP.DATA,CLIENT_STREAM,0,0,tail);
 assert.deepEqual((await expect(host,OP.DATA,fresh)).data,tail);
 rejoin.send(OP.FIN,CLIENT_STREAM);
 await expect(host,OP.FIN,fresh);
 host.send(OP.DATA,fresh,0,0,tail);
 assert.deepEqual((await expect(rejoin,OP.DATA,CLIENT_STREAM)).data,tail);
 rejoin.send(OP.CLOSE,CLIENT_STREAM);
 await expect(host,OP.CLOSE,fresh);
 host.send(OP.CLOSE,fresh);
 await claim(rejoin,0,102);
 assert.deepEqual([host,...clients,rejoin].map(p=>p.pending.length),Array(n+1).fill(0));
 });
}

test('transport validation rejects invalid addresses, IDs and envelopes while other endpoints remain live',async t=>{
 assert.throws(()=>createExperimentalRelay({port:8004}),/outside/);
 for(const n of [0,1,9,2.5,NaN])assert.throws(()=>createExperimentalRelay({maxEndpoints:n}),/2\.\.8/);
 const port=await listen(t,{maxEndpoints:3});
 assert.equal(await upgradeStatus(port,'/net1','http://example.invalid'),403);
 assert.equal(await upgradeStatus(port,'/missing'),403);
 const host=await register(port,t,1);
 const client=await register(port,t,2);
 assert.equal(host.address,HOST_ALIAS);
 assert.equal(client.address,0x0200000a);
 const duplicateHost=await endpoint(port);
 t.after(()=>duplicateHost.close());
 duplicateHost.send(OP.HELLO,0,1);
 await expect(duplicateHost,OP.FAILURE,0,10048);
 await duplicateHost.closed;
 const a=await register(port,t,2);
 assert.equal(a.address,0x0300000a);
 assert.equal(await upgradeStatus(port),503);
 a.send(OP.HELLO,0,2);
 await a.closed;

 for(const data of [pack(OP.HELLO,0,3),Buffer.alloc(23),pack(OP.HELLO,0,0,0,Buffer.from([1]))]){
  const invalid=await endpoint(port);
  t.after(()=>invalid.close());
  invalid.raw(data);
  await invalid.closed;
 }
 host.send(OP.LISTEN,LISTENER,65536);
 await expect(host,OP.FAILURE,LISTENER,10048);
 host.send(OP.LISTEN,LISTENER,9803);
 await expect(host,OP.LISTENING,LISTENER);
 host.send(OP.LISTEN,LISTENER,9804);
 await expect(host,OP.FAILURE,LISTENER,10048);
 client.send(OP.CONNECT,CLIENT_STREAM,9803,0xff00000a);
 await expect(client,OP.FAILURE,CLIENT_STREAM,10061);
 await connect(host,client,9803,49152);
 for(let i=1;i<7;++i)await connect(host,client,9803,49152+i,CLIENT_STREAM+i);
 client.send(OP.CONNECT,CLIENT_STREAM+7,9803,HOST_ALIAS);
 await expect(client,OP.FAILURE,CLIENT_STREAM+7,10055);
 const malformed=await register(port,t,2);
 malformed.send(OP.CONNECT,CLIENT_STREAM,9803,HOST_ALIAS,Buffer.from([0]));
 await malformed.closed;
});

test('session boundaries isolate identical virtual IDs and release them for a new session',async t=>{
 const first=await listen(t),second=await listen(t);
 const a=await register(first,t,1),b=await register(second,t,1);
 const ca=await register(first,t,2),cb=await register(second,t,2);
 assert.equal(ca.address,cb.address);
 a.send(OP.LISTEN,LISTENER,9803);
 await expect(a,OP.LISTENING,LISTENER);
 cb.send(OP.CONNECT,CLIENT_STREAM,9803,HOST_ALIAS);
 await expect(cb,OP.FAILURE,CLIENT_STREAM,10061);
 b.send(OP.LISTEN,LISTENER,9803);
 await expect(b,OP.LISTENING,LISTENER);
 const sa=await connect(a,ca,9803,49152),sb=await connect(b,cb,9803,49152);
 assert.equal(sa,sb);
 ca.send(OP.DATA,CLIENT_STREAM,0,0,Buffer.from([11]));
 cb.send(OP.DATA,CLIENT_STREAM,0,0,Buffer.from([22]));
 assert.deepEqual((await expect(a,OP.DATA,sa)).data,Buffer.from([11]));
 assert.deepEqual((await expect(b,OP.DATA,sb)).data,Buffer.from([22]));
 cb.send(OP.DATA,sa,0,0,Buffer.from([33]));
 await expect(cb,OP.FAILURE,sa,10038);
 await a.close();
 await expect(ca,OP.RESET,CLIENT_STREAM,10054);
 ca.send(OP.CONNECT,CLIENT_STREAM,9803,HOST_ALIAS);
 await expect(ca,OP.FAILURE,CLIENT_STREAM,10061);
 await ca.close();
 const nextHost=await register(first,t,1),nextClient=await register(first,t,2);
 assert.equal(nextHost.address,a.address);
 assert.equal(nextClient.address,ca.address);
 nextHost.send(OP.LISTEN,LISTENER,9803);
 await expect(nextHost,OP.LISTENING,LISTENER);
 const sa2=await connect(nextHost,nextClient,9803,49152);
 assert.notEqual(sa2,sa);
 b.send(OP.DATA,sb,0,0,Buffer.from([44]));
 assert.deepEqual((await expect(cb,OP.DATA,CLIENT_STREAM)).data,Buffer.from([44]));
 assert(!nextClient.pending.length&&!nextHost.pending.length);
});

test('closing one half cannot close or reset a reused stream ID',async t=>{
 const port=await listen(t);
 const host=await register(port,t,1);
 const client=await register(port,t,2);
 host.send(OP.LISTEN,LISTENER,9803);
 await expect(host,OP.LISTENING,LISTENER);
 const first=await connect(host,client,9803,49152);
 client.send(OP.CLOSE,CLIENT_STREAM);
 await expect(host,OP.CLOSE,first);
 const second=await connect(host,client,9803,49152);
 host.send(OP.DATA,first,0,0,Buffer.from([99]));
 await expect(host,OP.FAILURE,first,10057);
 host.send(OP.CLOSE,first);
 host.send(OP.DATA,second,0,0,Buffer.from([22]));
 assert.deepEqual((await expect(client,OP.DATA,CLIENT_STREAM)).data,Buffer.from([22]));
 const other=await register(port,t,2);
 const third=await connect(host,other,9803,49152);
 host.send(OP.CLOSE,second);
 await expect(client,OP.CLOSE,CLIENT_STREAM);
 other.send(OP.LISTEN,88,9803);
 await expect(other,OP.LISTENING,88);
 // Claim a real replacement stream on the old host-local ID after CLOSE.
 host.send(OP.CONNECT,second,9803,other.address);
 const replacement=await expect(other,OP.ACCEPTED,88);
 await expect(host,OP.CONNECTED,second);
 // Dropping the old peer must not reset the replacement.
 await client.close();
 host.send(OP.DATA,second,0,0,Buffer.from([33]));
 assert.deepEqual((await expect(other,OP.DATA,replacement.a)).data,Buffer.from([33]));
 host.send(OP.DATA,third,0,0,Buffer.from([44]));
 assert.deepEqual((await expect(other,OP.DATA,CLIENT_STREAM)).data,Buffer.from([44]));
 assert.equal(host.pending.length,0);
});

test('standalone service uses its configured origin and stops independently',async t=>{
 const relay=path.resolve(__dirname,'../experiments/net4g6a/relay.cjs');
 const origin='http://127.0.0.1:8015';
 const args=port=>[relay,'--port',String(port),'--max-endpoints','8','--origin',origin];
 const service=spawn(process.execPath,args(0),{stdio:['ignore','pipe','pipe']});
 const stopped=once(service,'exit');
 t.after(async()=>{if(service.exitCode===null&&service.signalCode===null)service.kill();await stopped;});
 service.stderr.resume();
 const [banner]=await once(service.stdout,'data',{signal:AbortSignal.timeout(3000)});
 const match=banner.toString().match(/127\.0\.0\.1:(\d+)\/net1 maxEndpoints=8/);
 assert(match);
 const port=Number(match[1]);
 assert.equal(await upgradeStatus(port),403);
 assert.equal(await upgradeStatus(port,'/net1',origin),101);
 const collision=spawn(process.execPath,args(port),{stdio:['ignore','ignore','pipe']});
 let diagnostic='';
 collision.stderr.on('data',chunk=>{diagnostic+=chunk;});
 assert.deepEqual(await once(collision,'close'),[1,null]);
 assert.match(diagnostic,/EADDRINUSE/);
 assert.equal(await upgradeStatus(port,'/net1',origin),101);
 service.kill('SIGTERM');
 assert.deepEqual(await stopped,[0,null]);
 await assert.rejects(upgradeStatus(port,'/net1',origin),{code:'ECONNREFUSED'});
});
