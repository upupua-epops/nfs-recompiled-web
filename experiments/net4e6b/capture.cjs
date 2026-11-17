'use strict';
// Opt-in, test-process-only observation. No replay, callback wrapper, or wait.
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const Module=require('node:module'),assert=require('node:assert/strict');
const hash=s=>crypto.createHash('sha256').update(s).digest('hex');
function instrument(source){
 const once=(s,a,b)=>{assert.equal(s.split(a).length,2,a);return s.replace(a,b);};
 for(const type of ['open','message','close','error']){
  const name='_emscripten_websocket_set_on'+type+'_callback_on_thread';
  const start=source.indexOf('function '+name+'('),end=source.indexOf('\n}',start)+2;assert(start>=0&&end>start);
  const old=source.slice(start,end);let s=old;
  const mark=(event,extra='{}')=>`globalThis.__net4e6bMark?.('${event}',{socket:socketId,type:'${type}',callbackFunc,...${extra}});`;
  s=once(s,`socket.on${type} = e => {`,mark('install-begin')+`\n  socket.on${type} = e => {\n    `+mark('sdk-entry'));
  s=once(s,'return 0;',mark('install-end')+'\n  return 0;');
  const call='getWasmTableEntry(callbackFunc)(0, eventPtr, userData);';
  const enter=mark('wasm-call', '({eventSocket:HEAPU32[eventPtr>>>2]})').slice(0,-1);
  s=once(s,call,'('+enter+', '+call.slice(0,-1)+');\n    '+mark('wasm-return'));
  source=source.slice(0,start)+s+source.slice(end);
 }
 return once(source,'Module["onRuntimeInitialized"]?.();',
  'globalThis.__net4e6bRuntime?.(Module);\n    Module["onRuntimeInitialized"]?.();');
}
module.exports={instrument};
if(process.env.NFS_READY_CAPTURE_SPEC){
 const spec=JSON.parse(fs.readFileSync(process.env.NFS_READY_CAPTURE_SPEC));
 const root=path.resolve(__dirname,'../..');assert(path.resolve(spec.out).startsWith(root+'/local/'));
 assert.equal(hash(fs.readFileSync(spec.executable)),spec.jsSHA256);
 assert.equal(hash(fs.readFileSync(spec.executable.replace(/\.js$/,'.wasm'))),spec.wasmSHA256);
 const rows=[],start=process.hrtime.bigint();let seen=0,runtime,base,countPointer,armed=false;
 const record=(event,fields={})=>{if(++seen<=256)rows.push({seq:seen,ms:Number(process.hrtime.bigint()-start)/1e6,event,...fields});};
 const cpp=()=>{
  if(!base)return null;const buffer=runtime.HEAPU8.buffer,u=new Uint32Array(buffer),d=new DataView(buffer);
  const allocated=Atomics.load(u,countPointer>>>2),records=[],incomplete=[];
  for(let i=0;i<Math.min(allocated,1024);i++){
   const p=base+i*64,commit=Atomics.load(u,p>>>2);if(commit!==i+1){incomplete.push(i+1);continue;}
   const w=Array.from(u.subarray((p>>>2)+1,(p>>>2)+12));
   records.push({seq:commit,event:w[0],generation:w[1],invocation:w[2],threadLow:w[3],threadHigh:w[4],eventSocket:w[5],currentSocket:w[6],a:w[7],b:w[8],c:w[9],d:w[10],ms:d.getFloat64(p+48,true),machine:u[(p+56)>>>2]===0xffffffff?null:u[(p+56)>>>2]});
  }
  return {allocated,dropped:Math.max(0,allocated-1024),incomplete,records};
 };
 globalThis.__net4e6bMark=(event,fields)=>record(event,fields);
 globalThis.__net4e6bRuntime=m=>{
  runtime=m;
  if(spec.variant==='cpp'){
   assert.equal(typeof m._nfs_net4e6b_trace_base,'function');
   base=m._nfs_net4e6b_trace_base();countPointer=m._nfs_net4e6b_trace_count();assert(base&&countPointer);
  }
  armed=true;record('runtime-before-bootstrap',{cppActive:!!base});
  process.send?.({readyCapture:{event:'runtime-before-bootstrap',cppActive:!!base,pid:process.pid}});
 };
 const loader=Module._extensions['.js'];Module._extensions['.js']=function(mod,name){
  if(name!==spec.executable)return loader(mod,name);
  record('module-instrumented');mod._compile(instrument(fs.readFileSync(name,'utf8')),name);
 };
 let flushed=false;process.on('exit',code=>{
  if(flushed)return;flushed=true;record('exit',{code});
  fs.writeFileSync(path.join(spec.out,'capture-'+process.pid+'.json'),JSON.stringify({spec,pid:process.pid,node:process.version,armed,clock:'JS process.hrtime.bigint, process-local origin; C++ emscripten_get_now per runtime/thread; no global ordering',jsSeen:seen,jsDropped:Math.max(0,seen-256),js:rows,cpp:cpp()},null,2)+'\n');
 });
 process.on('uncaughtExceptionMonitor',error=>record('uncaught-exception',{message:error.message}));
 record('preload-armed');process.send?.({readyCapture:{event:'preload-armed',pid:process.pid}});
}
