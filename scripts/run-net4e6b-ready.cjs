'use strict';
// Bounded campaign of the exact N4/C bootstrap stage; no Create/Join/Start.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const crypto=require('node:crypto'),{fork}=require('node:child_process');
const {createRelay}=require('../experiments/net4d1/relay.cjs');
const root=path.resolve(__dirname,'..'),out=path.resolve(process.argv[2]),pairs=Number(process.argv[3]||12);
assert(out.startsWith(root+'/local/'));assert(Number.isInteger(pairs)&&pairs>0&&pairs<=12);fs.mkdirSync(out,{recursive:false});
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
const cases=[['original','build/net4d2b-harness-v3/net4d2b_race.js'],['cpp','build/net4e6b-ready-v1/net4d2b_race.js']];
const fixture=path.join(root,'build/net4d2b-frontend-fixture-v3'),assets=path.join(root,'local/web-data-glide3-five-fog-v1');
const originalManifest=JSON.parse(fs.readFileSync(path.join(root,'build/net4d2b-harness-v3/net4d1-inputs.json')));
assert.equal(sha(path.join(fixture,'net2h_fixture.h')),originalManifest.fixtureSHA256);
assert.equal(sha(path.join(root,'build/web-net4b-fix-v1/libnfs_core.a')),originalManifest.coreSHA256);
const results=[];
fs.writeFileSync(path.join(out,'plan.json'),JSON.stringify({pairs,maxTrials:pairs*2,order:cases,n:4,mode:'C',stopOnFirstFailure:true,bootstrapTimeoutMs:20000,timeout:'unchanged original controller deadline; not a synchronization mechanism',nativeCommands:0,fixtureSHA256:originalManifest.fixtureSHA256},null,2)+'\n');
(async()=>{
 for(let pair=0;pair<pairs;pair++)for(const [variant,file] of cases){
  const dir=path.join(out,String(results.length+1).padStart(2,'0')+'-'+variant);fs.mkdirSync(dir);
  const began=process.hrtime.bigint(),now=()=>Number(process.hrtime.bigint()-began)/1e6,events=[],peers=[];
  const relay=createRelay({port:0,maxEndpoints:4,origins:[undefined],log:text=>events.push({ms:now(),event:'relay',text})});
  let failure=null;const executable=path.join(root,file);
  try{
   const port=await relay.listen();
   for(let index=0;index<4;index++){
    const name='N4D2BH'+index,specPath=path.join(dir,'spec-'+index+'.json');
    const spec={out:dir,variant,pair,index,label:name,machine:null,executable,jsSHA256:sha(executable),wasmSHA256:sha(executable.replace(/\.js$/,'.wasm'))};
    fs.writeFileSync(specPath,JSON.stringify(spec,null,2)+'\n');
    const child=fork(path.join(root,'scripts/run-net4d2b-race.cjs'),['--child',executable,fixture,assets,index?'client':'host',name,String(port),'C'],{
     execArgv:['--require',path.join(root,'experiments/net4d5b/ready_trace.cjs'),'--require',path.join(root,'experiments/net4e6b/capture.cjs')],
     env:{...process.env,NFS_READY_TRACE:dir,NFS_READY_CAPTURE_SPEC:specPath},stdio:['ignore','pipe','pipe','ipc']});
    const p={index,name,pid:child.pid,child,stdout:'',stderr:'',ready:false,markers:[],wire:[],warnings:0};peers.push(p);
    p.exited=new Promise(resolve=>child.on('exit',(code,signal)=>{p.exit={code,signal};events.push({ms:now(),event:'child-exit',name,code,signal});resolve();}));
    await new Promise((resolve,reject)=>{
     const timer=setTimeout(()=>{events.push({ms:now(),event:'bootstrap-timeout',name});reject(Error('Native bootstrap timeout '+name));},20000);
     let complete=false;const end=error=>{if(complete)return;complete=true;clearTimeout(timer);error?reject(error):resolve();};
     let stdoutTail='';child.stdout.on('data',b=>{p.stdout+=b;stdoutTail+=b;for(;;){const i=stdoutTail.indexOf('\n');if(i<0)break;const line=stdoutTail.slice(0,i);stdoutTail=stdoutTail.slice(i+1);if(line==='NET4D1-READY'){p.ready=true;events.push({ms:now(),event:'harness-ready',name});end();}}});
     child.stderr.on('data',b=>{p.stderr+=b;if(b.toString().includes('relay startup timeout'))events.push({ms:now(),event:'runtime-timeout',name});});
     child.on('message',m=>{if(m.readyCapture){p.markers.push(m.readyCapture);events.push({ms:now(),name,...m.readyCapture});}if(m.wire){p.wire.push(m.wire);events.push({ms:now(),name,event:'wire',...m.wire});}});
     child.on('exit',code=>{if(!p.ready)end(Error(name+' exited '+code));});
    });
   }
  }catch(e){failure=e.stack;}
  finally{
   for(const p of peers){if(!p.exit){events.push({ms:now(),event:'owned-stop',name:p.name,signal:'SIGTERM'});p.child.kill();}}
   await Promise.all(peers.map(p=>p.exited));await relay.close();
   for(const p of peers){fs.writeFileSync(path.join(dir,p.name+'.stdout'),p.stdout);fs.writeFileSync(path.join(dir,p.name+'.stderr'),p.stderr);}
  }
  // IPC and stdout have separate delivery order: never gate execution on the
  // relative arrival of passive markers. Check completeness only after exit.
  if(!failure)try{for(const p of peers){assert.deepEqual(p.markers.map(m=>m.event),['preload-armed','runtime-before-bootstrap']);assert.equal(p.markers[1].cppActive,variant==='cpp');}}catch(e){failure='Diagnostic completeness: '+e.stack;}
  const result={pair,variant,pass:!failure&&peers.length===4&&peers.every(p=>p.ready),failure,nativeCommands:0,peers:peers.map(({index,name,pid,ready,markers,wire,exit})=>({index,name,pid,ready,markers,wire,exit}))};
  fs.writeFileSync(path.join(dir,'events.json'),JSON.stringify(events,null,2)+'\n');fs.writeFileSync(path.join(dir,'result.json'),JSON.stringify(result,null,2)+'\n');
  results.push(result);fs.writeFileSync(path.join(out,'results.json'),JSON.stringify(results,null,2)+'\n');console.log('Ready capture',results.length,variant,result.pass);
  if(!result.pass){process.exitCode=1;return;}
 }
})().catch(error=>{fs.writeFileSync(path.join(out,'controller-error.txt'),error.stack+'\n');console.error(error);process.exitCode=1;});
