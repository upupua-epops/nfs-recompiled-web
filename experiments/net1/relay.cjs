'use strict';
// Loopback-only NET-1 byte relay. No game state, physics, public rooms or TCP proxy.
const http=require('node:http'),crypto=require('node:crypto');
const {performance}=require('node:perf_hooks');
const MAGIC=0x3154454e,WINDOW=65536,CHUNK=16384;
const OP={HELLO:1,LISTEN:2,CONNECT:3,DATA:4,CREDIT:5,FIN:6,CLOSE:7,READY:8,LISTENING:9,CONNECTED:10,ACCEPTED:11,FAILURE:12,RESET:13,ROLE:14,ROLE_READY:15};
function pack(op,id=0,a=0,b=0,data=Buffer.alloc(0)){
 const p=Buffer.alloc(24+data.length);[MAGIC,op,id,a,b,data.length].forEach((v,i)=>p.writeUInt32LE(v>>>0,4*i));data.copy(p,24);return p;
}
function unpack(p){if(p.length<24||p.length>24+CHUNK||p.readUInt32LE(0)!==MAGIC||p.readUInt32LE(20)!==p.length-24)throw Error('Invalid envelope');return {op:p.readUInt32LE(4),id:p.readUInt32LE(8),a:p.readUInt32LE(12),b:p.readUInt32LE(16),data:p.subarray(24)};}
function frame(p,opcode=2){const header=Buffer.alloc(p.length<126?2:4);header[0]=0x80|opcode;if(p.length<126)header[1]=p.length;else{header[1]=126;header.writeUInt16BE(p.length,2);}return Buffer.concat([header,p]);}
function createRelay({port=8002,origins=['http://127.0.0.1:8001'],log=console.log,maxEndpoints=2,experimental=false,ipxSession=null,ipxNine=false,vehicleData=null,packaged=false,onlineChat=null}={}){
 // Explicit transport-only NET-4A profile. Historical callers retain two peers.
 if(ipxNine&&(!experimental||ipxSession!=='ipx9'||![8,9].includes(maxEndpoints)))throw Error('IPX9 requires its isolated 8/9 endpoint profile');
 const ipxDedicated=ipxSession==='ipx17a', ipxExpanded=ipxSession==='ipx17b';
 if(packaged&&(!experimental||!ipxExpanded||maxEndpoints!==17||!Number.isInteger(port)||port<1024||port>65535))
  throw Error('Packaged relay requires the native 17-endpoint loopback service');
 if(ipxExpanded&&!packaged&&(!experimental||![8067,8068,8069,8074,8075,8076,8077,8078,8079,8081,8088].includes(port)||![10,11,13,17].includes(maxEndpoints)||([8074,8075,8076,8077,8078,8079,8081,8088].includes(port)&&maxEndpoints!==17)))
  throw Error('IPX17B requires its isolated test endpoint capacity');
 if(ipxDedicated&&(!experimental||maxEndpoints!==10))throw Error('IPX17A requires its isolated 10 endpoint profile');
 if(experimental){
  if(!Number.isInteger(maxEndpoints)||maxEndpoints<2||(!ipxNine&&!ipxDedicated&&!ipxExpanded&&maxEndpoints>8))throw Error('Experimental endpoint capacity must be 2..8');
 }else if(maxEndpoints!==2&&maxEndpoints!==3)throw Error('Only audited endpoint capacities 2/3 are available');
 const multipeer=maxEndpoints===3;
 const multipleClients=experimental?maxEndpoints>2:multipeer;
 const experimentalAddresses=experimental
  ?Array.from({length:maxEndpoints},(_,i)=>(i+3)*0x1000000+10):null;
 const roleTaken=(role,c)=>role!==0&&!(multipleClients&&role===2)&&roles.has(role)&&roles.get(role)!==c;
 const trackRole=c=>{if(c.role&&!(multipleClients&&c.role===2))roles.set(c.role,c);};
 const clients=new Set(),roles=new Map(),listeners=new Map();let nextAccepted=0x10000;
 const chatClients=new Set();
 const server=http.createServer((q,r)=>{r.writeHead(404);r.end();});
 function output(c,p){if(c.socket.destroyed||(experimental&&c.socket.writableEnded))return;if(c.socket.writableLength>2*WINDOW){c.socket.destroy();return;}c.socket.write(frame(p));}
 const ipx=ipxSession===null?null:require('../netipx1/relay.cjs').createSession({name:ipxSession,output});
 function fail(c,id,error){output(c,pack(OP.FAILURE,id,error));}
 function listenerOwnsId(c,id){return [...listeners.values()].some(l=>l.c===c&&l.id===id);}
 function detach(c){if(!clients.delete(c))return;if(ipx){ipx.close(c);return;}if(roles.get(c.role)===c)roles.delete(c.role);for(const [port,l]of listeners)if(l.c===c)listeners.delete(port);
  for(const [id,l]of c.links){
   if(experimental){
    const reverse=l.other.links.get(l.otherId);
    if(l.otherClosed||reverse?.other!==c||reverse.otherId!==id)continue;
   }
   l.other.links.delete(l.otherId);output(l.other,pack(OP.RESET,l.otherId,10054));
  }c.links.clear();log('[net1-relay] disconnected '+(c.role||'unregistered'));}
 const ipOf=c=>c.address;
 const endpoint=(ip,port)=>ip+':'+port;
 function message(c,p){const m=unpack(p);if(m.op!==OP.DATA&&m.op!==OP.CONNECT&&m.data.length)throw Error('Unexpected payload');
  if(!c.registered){if(m.op!==OP.HELLO||![0,1,2].includes(m.a)||m.id)throw Error('Expected registration');if(roleTaken(m.a,c)){fail(c,0,10048);c.socket.end();return;}
   c.registered=true;c.automatic=m.a===0;c.role=m.a;
   // Neutral addresses identify endpoints, not HOST/CLIENT or opening order.
   const neutral=multipeer?[0x0300000a,0x0400000a,0x0500000a]:[0x0300000a,0x0400000a];
   const pool=experimentalAddresses||neutral;
   const addresses=m.a===1?[0x0100000a]:m.a===2?(multipleClients?[0x0200000a,...pool]:[0x0200000a]):pool;
   c.address=addresses.find(ip=>![...clients].some(p=>p!==c&&p.address===ip));
   if(!c.address)throw Error('No endpoint address');trackRole(c);
   output(c,pack(OP.READY,0,c.address));log('[net1-relay] ready '+c.role);return;}
  if(m.op===OP.ROLE){
   if(!c.automatic||m.id||m.a>2||!m.b)throw Error('Invalid role claim');
   const error=(c.role!==m.a&&c.links.size)?10056:roleTaken(m.a,c)?10048:0;
   if(error){output(c,pack(OP.FAILURE,0,error,m.b));return;}
   if(roles.get(c.role)===c)roles.delete(c.role);c.role=m.a;trackRole(c);
   output(c,pack(OP.ROLE_READY,0,c.role,m.b));log('[net3-relay] role '+c.role);return;
  }
  if(experimental&&m.op===OP.HELLO)throw Error('Duplicate endpoint registration');
  if(m.op===OP.LISTEN){const key=endpoint(ipOf(c),m.a);if(!m.id||!m.a||m.a>65535||listeners.has(key)||c.links.has(m.id)||(experimental&&listenerOwnsId(c,m.id))){fail(c,m.id,10048);return;}listeners.set(key,{c,id:m.id});output(c,pack(OP.LISTENING,m.id));return;}
  if(m.op===OP.CONNECT){if(m.data.length!==0&&m.data.length!==2)throw Error('Invalid connect source endpoint');
   const destination=m.b===0x0100000a?(roles.get(1)?.address||m.b):m.b;
   const l=listeners.get(endpoint(destination,m.a));if(!m.id||c.links.has(m.id)||!l||l.c===c|| (c.automatic&&(c.role!==2||l.c.role!==1))){fail(c,m.id,10061);return;}
   if(experimental&&(l.c.socket.destroyed||l.c.socket.writableEnded)){fail(c,m.id,10061);return;}
   if(experimental&&listenerOwnsId(c,m.id)){fail(c,m.id,10048);return;}
   if(c.links.size>=7||l.c.links.size>=7){fail(c,m.id,10055);return;}
   // A bound client must retain its assigned port. Empty payload remains
   // compatible with preserved NET-1B previews, whose relay chose that port.
   const sourcePort=m.data.length?m.data.readUInt16LE(0):40000+(m.id%20000);
   if(!sourcePort){fail(c,m.id,10049);return;}
   for(const link of c.links.values())if(link.sourcePort===sourcePort&&link.remoteIP===m.b&&link.remotePort===m.a){fail(c,m.id,10048);return;}
   if(experimental){
    while(l.c.links.has(nextAccepted)||listenerOwnsId(l.c,nextAccepted))++nextAccepted;
    if(nextAccepted>0xffffffff){fail(c,m.id,10055);return;}
   }
   const peer=nextAccepted++,source=Buffer.alloc(2);source.writeUInt16LE(sourcePort);
   c.links.set(m.id,{other:l.c,otherId:peer,outstanding:0,fin:false,sourcePort,remoteIP:m.b,remotePort:m.a});l.c.links.set(peer,{other:c,otherId:m.id,outstanding:0,fin:false});
   output(l.c,pack(OP.ACCEPTED,l.id,peer,ipOf(c),source));output(c,pack(OP.CONNECTED,m.id,sourcePort));log('[net1-relay] connected virtual stream '+m.id+' / '+peer);return;}
  const l=c.links.get(m.id);if(!l){if(m.op===OP.CLOSE){for(const [port,v]of listeners)if(v.c===c&&v.id===m.id)listeners.delete(port);return;}fail(c,m.id,10038);return;}
  if(experimental&&l.otherClosed){
   // The peer may have reused its local ID after sending CLOSE. Keep the
   // closed half local until our consumer closes it, without touching that ID.
   if(m.op===OP.CLOSE)c.links.delete(m.id);
   else if(m.op!==OP.CREDIT)fail(c,m.id,10057);
   return;
  }
  if(m.op===OP.DATA){if(l.fin||m.data.length===0||l.outstanding+m.data.length>WINDOW)throw Error('Flow control violation');l.outstanding+=m.data.length;output(l.other,pack(OP.DATA,l.otherId,0,0,m.data));return;}
  if(m.op===OP.CREDIT){if(l.otherClosed)return;const reverse=l.other.links.get(l.otherId);if(!reverse||!m.a||m.a>reverse.outstanding)throw Error('Credit violation');reverse.outstanding-=m.a;output(l.other,pack(OP.CREDIT,l.otherId,m.a));return;}
  if(m.op===OP.FIN){l.fin=true;output(l.other,pack(OP.FIN,l.otherId));return;}
  if(m.op===OP.CLOSE){output(l.other,pack(OP.CLOSE,l.otherId));const reverse=l.other.links.get(l.otherId);if(reverse)reverse.otherClosed=true;c.links.delete(m.id);return;}
  throw Error('Unsupported operation');
 }
 server.on('upgrade',(req,socket,head)=>{
  const endpoint=ipx?.path||'/net1';
  const requestPath=vehicleData ? req.url.split('?',1)[0] : req.url;
  const requestedProtocol=req.headers['sec-websocket-protocol'];
  const chat=Boolean(packaged&&onlineChat&&requestedProtocol==='nfs-chat-v1');
  const lobbyUi=Boolean(packaged&&requestedProtocol==='nfs-ipx-ui-v1');
  if(requestPath!==endpoint||!origins.includes(req.headers.origin)||req.headers['sec-websocket-version']!=='13'||! /^[A-Za-z0-9+/]{22}==$/.test(req.headers['sec-websocket-key']||'')){socket.end('HTTP/1.1 403 Forbidden\r\nConnection: close\r\n\r\n');return;}
  if(chat&&(!req.headers.origin||req.url!==endpoint)){socket.end('HTTP/1.1 403 Forbidden\r\nConnection: close\r\n\r\n');return;}
  if(!chat&&vehicleData && req.url!==endpoint+'?vehicleData='+vehicleData){
   log('Vehicle or track data mismatch at IPX admission');
   socket.end('HTTP/1.1 409 Conflict\r\nConnection: close\r\n\r\n');return;
  }
  if(chat ? chatClients.size>=onlineChat.limit : clients.size>=maxEndpoints){socket.end('HTTP/1.1 503 Service Unavailable\r\nConnection: close\r\n\r\n');return;}
  const accept=crypto.createHash('sha1').update(req.headers['sec-websocket-key']+'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  const protocol=chat||lobbyUi?'Sec-WebSocket-Protocol: '+requestedProtocol+'\r\n':'';
  socket.write('HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: '+accept+'\r\n'+protocol+'\r\n');
  const c={socket,role:0,links:new Map(),buffer:Buffer.alloc(0),parts:[],partBytes:0,lobbyUi};
  if(chat||lobbyUi){
   let pending=null,rtt=null,measuredAt=0;
   c.probe=()=>{
    if(socket.destroyed||socket.writableEnded||socket.writableLength>0)return;
    const at=performance.now();
    if(pending&&at-pending.at<5000)return;
    pending={at,nonce:crypto.randomBytes(8)};
    socket.write(frame(pending.nonce,9));
   };
   c.pong=payload=>{
    if(!pending||!payload.equals(pending.nonce))return;
    const now=performance.now(),sample=now-pending.at;
    pending=null;
    if(sample>5000)return;
    rtt=rtt===null||now-measuredAt>20000?sample:rtt*.7+sample*.3;
    measuredAt=now;
   };
   c.latency=()=>rtt!==null&&performance.now()-measuredAt<20000?Math.max(1,Math.round(rtt)):null;
  }
  function disconnect(){
   if(!chat){detach(c);return;}
   if(chatClients.delete(c))onlineChat.close(c);
  }
  if(chat){chatClients.add(c);onlineChat.open(c,bytes=>output(c,bytes));}
  else{clients.add(c);if(ipx)ipx.open(c);}
  const consume=data=>{try{c.buffer=Buffer.concat([c.buffer,data]);if(c.buffer.length>4*WINDOW)throw Error('Frame buffer bound');
   for(;;){let b=c.buffer;if(b.length<2)break;const fin=!!(b[0]&128),op=b[0]&15;if((b[0]&112)||!(b[1]&128))throw Error('Masked client frames required');let n=b[1]&127,h=2;if(n===127)throw Error('Frame too large');if(n===126){if(b.length<4)break;n=b.readUInt16BE(2);h=4;}
    if(n>CHUNK+24||(op>=8&&(!fin||n>125)))throw Error('Invalid frame');if(b.length<h+4+n)break;const mask=b.subarray(h,h+4),payload=Buffer.from(b.subarray(h+4,h+4+n));for(let i=0;i<n;i++)payload[i]^=mask[i%4];c.buffer=b.subarray(h+4+n);
    if(op===8){socket.end(frame(payload,8));disconnect();break;}if(op===9){socket.write(frame(payload,10));continue;}if(op===10){c.pong?.(payload);continue;}
    if(op===2){if(c.parts.length)throw Error('Nested fragments');}else if(op!==0||!c.parts.length)throw Error('Binary messages only');
    c.parts.push(payload);c.partBytes+=payload.length;if(c.partBytes>(chat?1024:CHUNK+24))throw Error('Message bound');if(fin){
     const bytes=Buffer.concat(c.parts);c.parts=[];c.partBytes=0;
     if(chat){if(!onlineChat.receive(c,bytes)){socket.destroy();return;}}
     else (ipx?ipx.message:message)(c,bytes);
    }
   }
  }catch(e){if(!chat)log('[net1-relay-error] '+e.message);socket.destroy();}};
  socket.on('data',consume);socket.on('end',()=>{disconnect();socket.end();});socket.on('close',disconnect);socket.on('error',disconnect);if(head.length)consume(head);
 });
 return {server,listen:()=>new Promise((resolve,reject)=>{server.once('error',reject);server.listen(port,'127.0.0.1',()=>resolve(server.address().port));}),close:()=>new Promise(resolve=>{for(const c of clients)c.socket.destroy();for(const c of chatClients)c.socket.destroy();server.close(resolve);})};
}
module.exports={createRelay,pack,unpack,OP,WINDOW,CHUNK};
if(require.main===module)createRelay().listen().then(p=>console.log('[net1-relay] ws://127.0.0.1:'+p+'/net1; isolated two-client experiment')).catch(e=>{console.error(e);process.exitCode=1;});
