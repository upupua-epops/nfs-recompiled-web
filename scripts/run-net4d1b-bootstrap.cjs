'use strict';
// Isolated Node/MEMFS native dependency probe, no browser or persistent mounts.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict'),crypto=require('node:crypto');
const {fork}=require('node:child_process');
const stageResources=require('../experiments/net4d1b/resources.cjs');
if(process.argv[2]==='--child'){
 const [js,fixture,assets,stage]=process.argv.slice(3);
 for(const name of ['indexedDB','window','document','WebGL2RenderingContext'])assert.equal(typeof globalThis[name],'undefined');
 const runtime=require(js);
 runtime.onRuntimeInitialized=()=>{
  assert(!runtime.nfsUserStorage);
  runtime.FS.writeFile('/guest-image.bin',fs.readFileSync(path.join(fixture,'guest-image.bin')));
  console.log('NET4D1B-RESOURCES '+JSON.stringify(stageResources(runtime.FS,assets,stage==='menu')));
  runtime.callMain([stage]);
 };
 runtime.onExit=code=>process.exit(code);
}else{
 const [jsArg,fixtureArg,assetsArg,outArg,stage='menu']=process.argv.slice(2);
 assert(['catalog','menu'].includes(stage));
 const js=path.resolve(jsArg),fixture=path.resolve(fixtureArg),assets=path.resolve(assetsArg),out=path.resolve(outArg);
 const root=path.resolve(__dirname,'..');
 assert(out.startsWith(root+path.sep+'local'+path.sep)||out.startsWith(root+path.sep+'build'+path.sep));
 assert.equal(path.basename(js),'net4d1b_bootstrap.js');
 const manifest=JSON.parse(fs.readFileSync(path.join(fixture,'evidence.json')));
 const built=JSON.parse(fs.readFileSync(path.join(path.dirname(js),'net4d1-inputs.json')));
 const digest=file=>crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex');
 assert.equal(built.fixtureSHA256,digest(path.join(fixture,'net2h_fixture.h')));
 assert.equal(manifest.mappedImage.sha256,digest(path.join(fixture,'guest-image.bin')));
 fs.mkdirSync(out,{recursive:false});
 const child=fork(__filename,['--child',js,fixture,assets,stage],{stdio:['ignore','pipe','pipe','ipc']});
 const chunks=[];let length=0,timedOut=false;
 const collect=data=>{length+=data.length;if(length>4*1024*1024)throw Error('Bounded bootstrap log exceeded');chunks.push(data);};
 child.stdout.on('data',collect);child.stderr.on('data',collect);
 const watchdog=setTimeout(()=>{timedOut=true;child.kill();},30000);
 child.on('exit',(code,signal)=>{
  clearTimeout(watchdog);const log=Buffer.concat(chunks).toString();fs.writeFileSync(path.join(out,'bootstrap.log'),log);
  const records=prefix=>log.split('\n').filter(line=>line.startsWith(prefix+' ')).map(line=>JSON.parse(line.slice(prefix.length+1)));
  const result={stage,code,signal,timedOut,resources:records('NET4D1B-RESOURCES'),returns:records('NET4D1B-RETURN'),catalog:records('NET4D1B-CATALOG'),cars:records('NET4D1B-CAR'),menu:records('NET4D1B-MENU'),boundary:records('NET4D1B-BOUNDARY'),
   scope:'Native asset-bootstrap dependency probe; Ready, Start and race synchronization not accepted'};
  fs.writeFileSync(path.join(out,'result.json'),JSON.stringify(result,null,2)+'\n');
  console.log(JSON.stringify({...result,resources:result.resources.map(r=>({filesystem:r.filesystem,files:r.records.length}))},null,2));
  process.exitCode=code===0?0:code===78&&!timedOut?78:1;
 });
}
