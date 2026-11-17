'use strict';
// Test-process preload only. Observes real WebSocket setters/events; no replay or injected messages.
const fs=require('node:fs'),path=require('node:path');
if(process.env.NFS_READY_TRACE){
 const Base=global.WebSocket,started=process.hrtime.bigint();let serial=0,count=0;
 const file=path.join(process.env.NFS_READY_TRACE,'trace-'+process.pid+'.jsonl');
 const events=[];function log(row){if(count++<160)events.push({ms:Number(process.hrtime.bigint()-started)/1e6,...row});}
 let flushed=false;function flush(){if(!flushed&&events.length){flushed=true;fs.writeFileSync(file,events.map(e=>JSON.stringify(e)).join('\n')+'\n');}}
 process.on('exit',flush);process.on('SIGTERM',()=>{flush();process.exit(143);});
 const descriptors=Object.fromEntries(['open','message','close','error'].map(type=>[type,Object.getOwnPropertyDescriptor(Base.prototype,'on'+type)]));
 global.WebSocket=class extends Base{
  constructor(...args){super(...args);const id=++serial;log({event:'created',id});
   for(const type of ['open','message','close','error']){
    const d=descriptors[type];Object.defineProperty(this,'on'+type,{configurable:true,get(){return d.get.call(this);},set(handler){log({event:'install',id,type,handler:typeof handler});d.set.call(this,handler);}});
    this.addEventListener(type,e=>{let op;if(type==='message'&&typeof e.data!=='string'){const b=Buffer.from(e.data);if(b.length>=24)op=b.readUInt32LE(4);}log({event:'event',id,type,op,handler:typeof this['on'+type]});});
   }
  }
 };
}
