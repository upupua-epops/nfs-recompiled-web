'use strict';
const assert=require('node:assert/strict'),net=require('node:net'),crypto=require('node:crypto');
const {createRelay,pack,unpack,OP,WINDOW,CHUNK}=require('../experiments/net1/relay.cjs');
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
 const events=[],relay=createRelay({port:0,log:s=>{events.push(s);if(process.env.NET1_TEST_TRACE)console.log(s);}});let a,b;
 try{const port=await relay.listen();a=await peer(port,1);b=await peer(port,2);
  a.send(OP.LISTEN,1,9803);assert.equal((await a.next()).op,OP.LISTENING);
  // Different virtual hosts can bind/listen on the same port. Duplicate local
  // binds remain an error and lookup must include the remote IP.
  b.send(OP.LISTEN,2,9803);assert.equal((await b.next()).op,OP.LISTENING);
  b.send(OP.LISTEN,3,9803);assert.equal((await b.next()).a,10048);
  b.send(OP.CONNECT,6,9803,0x0300000a);assert.equal((await b.next()).a,10061);
  b.send(OP.CONNECT,7,9803,0x0100000a);const accepted=await a.next();assert.equal(accepted.op,OP.ACCEPTED);assert.equal((await b.next()).op,OP.CONNECTED);const target=accepted.a;
  // Deliberate WebSocket fragmentation plus arbitrary TCP segmentation.
  const envelope=pack(OP.DATA,7,0,0,Buffer.from('first-fragmented'));
  b.socket.write(masked(envelope.subarray(0,9),2,false));b.socket.write(masked(envelope.subarray(9),0,true));
  const first=await a.next();assert.equal(first.id,target);assert.equal(first.data.toString(),'first-fragmented');a.send(OP.CREDIT,target,first.data.length);assert.equal((await b.next()).a,first.data.length);
  const image=Buffer.alloc(WINDOW);for(let i=0;i<image.length;i++)image[i]=i%251;
  for(let i=0;i<4;i++)b.send(OP.DATA,7,0,0,image.subarray(i*CHUNK,(i+1)*CHUNK));
  const chunks=[];for(let i=0;i<4;i++)chunks.push((await a.next()).data);assert.deepEqual(Buffer.concat(chunks),image);
  // Credit only after consumer removes bytes; acknowledgements are partial.
  a.send(OP.CREDIT,target,19);assert.equal((await b.next()).a,19);a.send(OP.CREDIT,target,WINDOW-19);assert.equal((await b.next()).a,WINDOW-19);
  b.send(OP.FIN,7);assert.equal((await a.next()).op,OP.FIN);
  a.send(OP.DATA,target,0,0,Buffer.from('reverse'));assert.equal((await b.next()).data.toString(),'reverse');
  // Second connection must not deliver into the first stream.
  b.send(OP.CONNECT,8,9803,0x0100000a);const second=await a.next();assert.notEqual(second.a,target);assert.equal((await b.next()).op,OP.CONNECTED);
  b.send(OP.DATA,8,0,0,Buffer.from('isolated'));assert.equal((await a.next()).id,second.a);
  b.send(OP.CLOSE,8);assert.equal((await a.next()).op,OP.CLOSE);
  const source=Buffer.alloc(2);source.writeUInt16LE(49152);
  b.send(OP.CONNECT,10,9803,0x0100000a,source);const bound=await a.next();assert.equal(bound.op,OP.ACCEPTED);assert.equal(bound.b,0x0200000a);assert.equal(bound.data.readUInt16LE(0),49152);
  const completed=await b.next();assert.equal(completed.op,OP.CONNECTED);assert.equal(completed.a,49152);
  b.send(OP.CONNECT,11,9803,0x0100000a,source);assert.equal((await b.next()).a,10048);
  b.send(OP.CLOSE,10);assert.equal((await a.next()).op,OP.CLOSE);
  b.socket.destroy();const reset=await a.next();assert.equal(reset.op,OP.RESET);assert.equal(reset.id,target);
  // A new transport cannot inherit the old virtual connection.
  b=await peer(port,2);b.send(OP.DATA,7,0,0,Buffer.from('stale'));assert.equal((await b.next()).op,OP.FAILURE);
  b.send(OP.CONNECT,9,9999,0x0100000a);assert.equal((await b.next()).a,10061);
  console.log('NET1-RELAY-PASS: real WebSocket framing/fragmentation, paired virtual streams, exact ordered bytes, full window/partial credits, FIN, isolation, close/reset, reconnect and refused connection; no WASM lobby claim');
 }catch(e){console.error(events);throw e;}finally{a?.socket.destroy();b?.socket.destroy();await relay.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
