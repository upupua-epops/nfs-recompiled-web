'use strict';
// Existing complete original frontend bootstrap; stop before Create/Join/Start.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {fork}=require('node:child_process');
const {createRelay}=require('../experiments/net4d1/relay.cjs');
const root=path.resolve(__dirname,'..'),out=path.resolve(process.argv[2]),trials=Number(process.argv[3]||12);
assert(out.startsWith(root+'/local/'));assert(trials>0&&trials<=40);fs.mkdirSync(out,{recursive:false});
(async()=>{const results=[];
 for(let trial=0;trial<trials;trial++){
  const dir=path.join(out,'trial-'+trial);fs.mkdirSync(dir);const relayEvents=[];
  const relay=createRelay({port:0,maxEndpoints:3,origins:[undefined],log:text=>relayEvents.push(text)});const port=await relay.listen();const peers=[];let failure;
  try{for(let index=0;index<3;index++){
   const p=await new Promise(resolve=>{
    const child=fork(path.join(root,'scripts/run-net4d3-race.cjs'),['--child',path.join(root,'build/net4d3-harness-v1/net4d3_race.js'),path.join(root,'build/net4d3-fixture-v1'),path.join(root,'local/web-data-glide3-five-fog-v1'),index?'client':'host','RdyProbe'+index,String(port),'C'],{execArgv:['--require',path.join(root,'experiments/net4d5b/ready_trace.cjs')],env:{...process.env,NFS_READY_TRACE:dir},stdio:['ignore','pipe','pipe','ipc']});
    const item={pid:child.pid,child,index,ready:false,log:''};peers.push(item);let done=false;
    const complete=()=>{if(done)return;done=true;clearTimeout(timer);resolve(item);};const timer=setTimeout(()=>{failure='bootstrap timeout';complete();},22000);
    child.stdout.on('data',b=>{item.log+=b.toString();if(item.log.includes('NET4D1-READY')){item.ready=true;complete();}});
    child.stderr.on('data',b=>{const s=b.toString().split('\n').filter(l=>!l.includes('unsupported syscall: __syscall_mprotect')).join('\n');item.log+=s;});
    child.on('exit',code=>{if(!done){failure='premature exit '+code;complete();}});
   });if(!p.ready)break;
  }}finally{for(const p of peers){p.child.kill();fs.writeFileSync(path.join(dir,'guest-'+p.index+'.log'),p.log);}await relay.close();}
  const row={trial,pass:peers.length===3&&peers.every(p=>p.ready),failure,peers:peers.map(({pid,index,ready})=>({pid,index,ready})),relayEvents};results.push(row);fs.writeFileSync(path.join(out,'results.json'),JSON.stringify(results,null,2)+'\n');console.log('Ready bootstrap',trial,row.pass);
 }
 if(!results.every(r=>r.pass))process.exitCode=1;
})().catch(e=>{console.error(e);process.exitCode=1;});
