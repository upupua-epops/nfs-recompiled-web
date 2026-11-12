'use strict';
const assert=require('node:assert/strict'),net=require('node:net'),crypto=require('node:crypto');
const {createRelay,pack,unpack,OP}=require('../experiments/net1/relay.cjs');
function masked(payload,op=2,fin=true){const n=payload.length,h=n<126?2:4,b=Buffer.alloc(h+4+n);b[0]=(fin?128:0)|op;b[1]=128|(n<126?n:126);if(n>=126)b.writeUInt16BE(n,2);const mask=crypto.randomBytes(4);mask.copy(b,h);for(let i=0;i<n;i++)b[h+4+i]=payload[i]^mask[i%4];return b;}
async function peer(port,role){
 const socket=net.connect(port,'127.0.0.1');const queue=[],waiters=[];let bytes=Buffer.alloc(0),upgraded=false;
 let resolveOpen,rejectOpen;const opened=new Promise((r,j)=>{resolveOpen=r;rejectOpen=j;});
 socket.on('connect',()=>socket.write('GET /net1 HTTP/1.1\r\nHost: 127.0.0.1:'+port+'\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: '+crypto.randomBytes(16).toString('base64')+'\r\nOrigin: http://127.0.0.1:8001\r\n\r\n'));
 socket.on('data',b=>{bytes=Buffer.concat([bytes,b]);if(!upgraded){const at=bytes.indexOf('\r\n\r\n');if(at<0)return;assert(bytes.subarray(0,at).toString().includes('101 Switching Protocols'));bytes=bytes.subarray(at+4);upgraded=true;resolveOpen();}
  while(bytes.length>=2){let n=bytes[1]&127,h=2;if(n===126){if(bytes.length<4)return;n=bytes.readUInt16BE(2);h=4;}assert(n!==127);if(bytes.length<h+n)return;const p=bytes.subarray(h,h+n);bytes=bytes.subarray(h+n);const value=unpack(p);if(waiters.length)waiters.shift()(value);else queue.push(value);}
 });
 socket.on('error',rejectOpen);
 const result={socket,send:(...args)=>socket.write(masked(pack(...args))),next:()=>queue.length?Promise.resolve(queue.shift()):new Promise((r,j)=>{const timer=setTimeout(()=>j(Error('Message timeout')),3000);waiters.push(v=>{clearTimeout(timer);r(v);});})};
 await opened;result.send(OP.HELLO,0,role);assert.equal((await result.next()).op,OP.READY);return result;
}
(async()=>{
 const relay=createRelay({port:0,log:()=>{}});let first,second;
 try{
  const port=await relay.listen();first=await peer(port,0);second=await peer(port,0);
  let serial=0;
  const role=async(p,value,error=0)=>{const id=++serial;p.send(OP.ROLE,0,value,id);const m=await p.next();assert.equal(m.op,error?OP.FAILURE:OP.ROLE_READY);assert.equal(m.a,error||value);assert.equal(m.b,id);};
  // First browser explicitly becomes CLIENT; registration order chooses no role.
  await role(first,2);
  first.send(OP.CONNECT,1,9803,0x0100000a);assert.equal((await first.next()).a,10061);
  second.send(OP.LISTEN,1,9803);assert.equal((await second.next()).op,OP.LISTENING);
  await role(second,1);await role(first,1,10048);
  first.send(OP.CONNECT,2,9803,0x0100000a);
  const accepted=await second.next();assert.equal(accepted.op,OP.ACCEPTED);assert.equal((await first.next()).op,OP.CONNECTED);
  assert([0x0300000a,0x0400000a].includes(accepted.b));
  await role(first,0,10056); // Identity cannot change with live streams.
  const bytes=Buffer.from([4,0,33,0,0,255,17,5]);
  first.send(OP.DATA,2,0,0,bytes);assert.deepEqual((await second.next()).data,bytes);
  second.send(OP.CREDIT,accepted.a,bytes.length);assert.equal((await first.next()).a,bytes.length);
  first.send(OP.CLOSE,2);assert.equal((await second.next()).op,OP.CLOSE);
  second.send(OP.CLOSE,accepted.a);assert.equal((await first.next()).op,OP.CLOSE);
  await role(first,0);await role(second,0);
  // Cancel/retry and swap choices without reconnecting or changing endpoint IP.
  await role(second,2);await role(second,0);await role(first,1);await role(second,2);
  first.send(OP.LISTEN,3,9803);assert.equal((await first.next()).op,OP.LISTENING);
  second.send(OP.CONNECT,3,9803,0x0100000a);const swapped=await first.next();assert.equal(swapped.op,OP.ACCEPTED);assert.equal((await second.next()).op,OP.CONNECTED);
  second.send(OP.DATA,3,0,0,bytes);assert.deepEqual((await first.next()).data,bytes);
  console.log('NET3-ROLE-RELAY-PASS: neutral pair, first opener CLIENT, absent/duplicate HOST, active-link rejection, opaque bytes, release, cancel/retry and role swap; no native lobby claim');
 }finally{first?.socket.destroy();second?.socket.destroy();await relay.close();}
 for(const fixedHost of [false,true]){
  const mixed=createRelay({port:0,log:()=>{}});let h,c;
  try{
   const port=await mixed.listen();h=await peer(port,fixedHost?1:0);c=await peer(port,fixedHost?0:2);
   const automatic=fixedHost?c:h;automatic.send(OP.ROLE,0,fixedHost?2:1,1);assert.equal((await automatic.next()).op,OP.ROLE_READY);
   h.send(OP.LISTEN,1,9803);assert.equal((await h.next()).op,OP.LISTENING);
   c.send(OP.CONNECT,2,9803,0x0100000a);assert.equal((await h.next()).op,OP.ACCEPTED);assert.equal((await c.next()).op,OP.CONNECTED);
  }finally{h?.socket.destroy();c?.socket.destroy();await mixed.close();}
 }
 console.log('NET3-MIXED-OVERRIDES-PASS: automatic HOST/fixed CLIENT and fixed HOST/automatic CLIENT use the same virtual HOST alias');
})().catch(e=>{console.error(e);process.exitCode=1;});
