'use strict';
// Matrix-only passive overlay. Original WASM binaries/exports/callbacks stay
// unchanged. Publication is observed after the actual native receive returns.
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto'),Module=require('node:module'),assert=require('node:assert/strict');
const {instrument:base}=require('../net4e6b/capture.cjs');
if(process.env.NFS_NET4E6C_TRACE_SPEC){
 const spec=JSON.parse(fs.readFileSync(process.env.NFS_NET4E6C_TRACE_SPEC));
 const hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
 assert.equal(hash(spec.executable),spec.jsSHA256);assert.equal(hash(spec.executable.replace(/\.js$/,'.wasm')),spec.wasmSHA256);
 const rows=[],began=process.hrtime.bigint();let seq=0,runtime,armed=false;
 const log=(event,fields={})=>{if(++seq<=256)rows.push({sequence:seq,ms:Number(process.hrtime.bigint()-began)/1e6,event,...fields});};
 const state=()=>{if(!runtime)return null;const b=runtime.HEAPU8.buffer,u8=new Uint8Array(b),u32=new Uint32Array(b),p=spec.readyAddress;
  return {ready:u8[p],dead:u8[p+1],revisionLow:u32[(p-8)>>>2],revisionHigh:u32[(p-4)>>>2],coherence:'unlocked sample after/before synchronous native call; not a mutex-owned snapshot'};};
 globalThis.__net4e6bMark=(event,fields)=>log(event,{...fields,state:state()});
 globalThis.__net4e6bRuntime=m=>{runtime=m;armed=true;log('before-bootstrap');};
 globalThis.__net4e6cExportMark=(event,fields)=>log(event,{...fields,state:state()});
 const loader=Module._extensions['.js'];Module._extensions['.js']=function(mod,filename){
  if(filename!==spec.executable)return loader(mod,filename);
  let s=base(fs.readFileSync(filename,'utf8'));
  if(spec.family==='paired'){
   const start=s.indexOf('function createExportWrapper('),end=s.indexOf('\n}',start)+2;assert(start>=0&&end>start);
   const old=s.slice(start,end);assert.equal(old.split('return func(...args);').length,2);
   const marked=old.replace('return func(...args);',
    "const observeReady=name==='net2h_receive' && args[1]>=24 && (growMemViews(),HEAPU32)[(args[0]+4)>>>2]===8;\n    if(observeReady)globalThis.__net4e6cExportMark('receive-export-enter',{bytes:args[1]});\n    const result=func(...args);\n    if(observeReady)globalThis.__net4e6cExportMark('receive-export-return',{});\n    return result;");
   s=s.slice(0,start)+marked+s.slice(end);
  }
  log('module-instrumented');mod._compile(s,filename);
 };
 process.on('exit',code=>{
  log('exit',{code});fs.writeFileSync(path.join(spec.traceDirectory,'matrix-'+process.pid+'.json'),JSON.stringify({pid:process.pid,spec,armed,seen:seq,dropped:Math.max(0,seq-256),rows},null,2)+'\n');
 });
 process.on('uncaughtExceptionMonitor',error=>log('uncaught',{message:error.message}));
 log('preload-armed');
}
