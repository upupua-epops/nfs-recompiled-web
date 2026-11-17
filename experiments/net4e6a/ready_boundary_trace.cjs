'use strict';
// Audit-only preload for one pinned legacy Node/WASM executable. No SDK,
// production source or artifact is written. No event/handler is replaced,
// replayed or invoked by the observer. See docs/net4e6a-ready-bootstrap-audit.md.
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const Module=require('node:module'),assert=require('node:assert/strict');
const root=path.resolve(__dirname,'../..');
const executable=path.join(root,'build/net4d2b-harness-v3/net4d2b_race.js');
const pins={
 js:'6c0120fb8bfd147806be534043a9f52e67e99ce121a87ebfa4c6df9d4d6332d1',
 wasm:'0ebc18ca9fb84afc0fdd09b6153de4064c12d2daaf1094bcb2013d0a1a81af05'
};
const hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
function instrument(source){
 assert.equal(crypto.createHash('sha256').update(source).digest('hex'),pins.js);
 function edit(name,fn){
  const start=source.indexOf('function '+name+'(');assert(start>=0,name);
  const end=source.indexOf('\n}',start)+2;assert(end>start,name);
  const original=source.slice(start,end),changed=fn(original);
  assert.notEqual(changed,original,name);source=source.slice(0,start)+changed+source.slice(end);
 }
 function once(s,from,to){assert.equal(s.split(from).length,2,from);return s.replace(from,to);}
 // These are WASM *host linear-memory* offsets, verified in the pinned WAT,
 // never guest addresses. Only websocket is atomic. Transport observations
 // are approximate, unlocked samples, not a coherent mutex-owned snapshot.
 const state='({currentSocket:Atomics.load(HEAPU32,205652>>>2),ready:HEAPU8[203376],dead:HEAPU8[203377],revisionLow:HEAPU32[203368>>>2],revisionHigh:HEAPU32[(203368+4)>>>2]})';
 const mark=(event,extra='{}')=>`globalThis.__net4e6aReadyMark?.(${JSON.stringify(event)},socketId,${state},${extra});`;
 edit('_emscripten_websocket_new',s=>once(s,'return socketId;',mark('allocated')+'\n  return socketId;'));
 for(const type of ['open','message','close','error']){
  edit('_emscripten_websocket_set_on'+type+'_callback_on_thread',s=>{
   s=once(s,`socket.on${type} = e => {`,mark('install-begin',`({type:'${type}',callbackFunc,thread})`)+`\n  socket.on${type} = e => {\n    `+mark('sdk-'+type));
   s=once(s,'return 0;',mark('install-end',`({type:'${type}',callbackFunc,thread})`)+'\n  return 0;');
   const call='getWasmTableEntry(callbackFunc)(0, eventPtr, userData);';
   const enter=mark('wasm-enter',`({type:'${type}',callbackFunc,eventSocket:HEAPU32[eventPtr>>>2]})`).slice(0,-1);
   s=once(s,call,'('+enter+', '+call.slice(0,-1)+');\n    '+mark('wasm-return',`({type:'${type}',callbackFunc})`));
   if(type==='message')s=once(s,'var buf = _malloc(len);',mark('allocate-message', '({len})')+'\n      var buf = _malloc(len);\n      '+mark('allocated-message','({len,buf})'));
   return s;
  });
 }
 edit('_emscripten_websocket_delete',s=>once(s,'socket.onopen = socket.onerror = socket.onclose = socket.onmessage = null;',mark('delete')+'\n  socket.onopen = socket.onerror = socket.onclose = socket.onmessage = null;'));
 return source;
}
module.exports={instrument,pins};
if(process.env.NFS_READY_BOUNDARY_TRACE){
 const out=path.resolve(process.env.NFS_READY_BOUNDARY_TRACE);
 assert(out.startsWith(path.join(root,'local')+path.sep));assert(fs.statSync(out).isDirectory());
 assert.equal(hash(executable.replace(/\.js$/,'.wasm')),pins.wasm);
 const records=[],began=process.hrtime.bigint();let seen=0,flushed=false;
 globalThis.__net4e6aReadyMark=(event,socket,state,extra)=>{
  if(++seen<=256)records.push({pid:process.pid,sequence:seen,ms:Number(process.hrtime.bigint()-began)/1e6,event,socket,...state,...extra});
 };
 const original=Module._extensions['.js'];
 Module._extensions['.js']=function(mod,filename){
  if(filename!==executable)return original(mod,filename);
  mod._compile(instrument(fs.readFileSync(filename,'utf8')),filename);
 };
 const flush=()=>{
  if(flushed)return;flushed=true;
  fs.writeFileSync(path.join(out,'boundary-'+process.pid+'.json'),JSON.stringify({pins,pid:process.pid,clock:'process.hrtime.bigint elapsed ms; process-local origin',sample:'transport fields approximate/unlocked; websocket atomic',seen,dropped:Math.max(0,seen-256),records},null,2)+'\n');
 };
 process.on('exit',flush);
 process.on('SIGTERM',()=>{flush();process.exit(143);}); // Owned child only.
}
