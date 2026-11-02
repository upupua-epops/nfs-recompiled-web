// No game/WASM. Real Blob serialization; explicit activity and user activation.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const context={};vm.createContext(context);vm.runInContext(fs.readFileSync('experiments/modern-glide3/log_download.js','utf8'),context);
async function run({summaryError=false,large=false,empty=false,captureError=false}={}){
 let clock=0,gesture=false,clicked=0,blob,appended=0;const timers=[],lines=[],statuses=[];
 const evidence={};evidence.self=evidence;
 const environment={Blob,URL:{createObjectURL(value){blob=value;return 'blob:controlled';},revokeObjectURL(){}},
  setTimeout(fn,ms){timers.push([fn,ms]);},document:{body:{appendChild(){++appended;}},createElement(){return {click(){assert.equal(gesture,true,'Download escaped user click');++clicked;},remove(){}};}}};
 // Any attempted guest access would synchronously fail. The module has none.
 Object.defineProperty(environment,'Module',{get(){throw Error('Guest is busy: no guest access allowed');}});
 const record=(...args)=>lines.push(new Date(clock).toISOString()+' '+args.join(' '));
 const d=context.NfsGlide3LogDownload.create({build:'controlled',record,environment,now:()=>clock,lines:()=>lines,
  evidence:()=>captureError?[evidence]:[],status:x=>statuses.push(x)});
 const validSummary=JSON.stringify({total:{simulationPerReal:1},configurationTotal:{validRealSeconds:45}});
 if(!empty){d.summary(validSummary);clock=1000;d.summary(validSummary);}
 if(summaryError){assert.throws(()=>d.summary('{broken'));d.failure('race-clock',Error('controlled summary failure'));}
 // A saturated raw ring must not erase the independent 120-window history.
 for(let i=0;i<140;++i)d.remember(['history-window-'+i]);
 if(large)for(let i=0;i<10000;++i)record('large',i,'á😀'.repeat(128));
 record('[zzz-first-original-error]');record('[aaa-second-followup-error]');
 clock=7000;gesture=true;assert.equal(d.save(),true);gesture=false;
 assert.equal(clicked,1);assert.equal(appended,1);assert.equal(timers.length,1);assert.equal(timers[0][1],60000);
 const text=await blob.text();assert.ok(text.includes('[log-download]'));assert.ok(text.indexOf('[zzz-first-original-error]')<text.indexOf('[aaa-second-followup-error]'));assert.ok(text.includes('history-window-139\n'));
 assert.ok(!text.includes('history-window-19\n'));assert.ok(text.includes('history-window-20\n'));
 assert.ok(text.includes('"retainedDiagnosticWindows":120'));
 if(empty){assert.ok(text.includes('"summary":"missing"'));assert.ok(!text.includes('[race-clock-final]'));}
 else{assert.ok(text.includes('fresh=false'));assert.ok(text.includes('"cachedForMs":7000'));}
 if(summaryError)assert.ok(text.includes('controlled summary failure'));
 if(captureError)assert.ok(text.includes('[log-download-evidence-error]'));
 if(large){assert.ok(blob.size>6000000);assert.ok(text.includes('large 9999'));assert.ok(text.includes('á😀'));}
 assert.equal(statuses.length,1);timers[0][0]();
 if(!empty&&!summaryError&&!large){
  clock=8000;gesture=true;assert.equal(d.save(),true);gesture=false;
  const again=await blob.text();assert.ok(again.includes('history-window-20\n'));
  assert.ok(again.includes('"retainedDiagnosticWindows":120'));assert.ok(again.includes('"cachedForMs":8000'));
 }
}
(async()=>{await run();await run({large:true});await run({summaryError:true,captureError:true});await run({empty:true});
 console.log('LOG-DOWNLOAD-PASS: active guest inaccessible, synchronous activated anchor, >6MB Unicode log, independent bounded history, missing/failed summaries, cyclic evidence, delayed URL retirement; no game');
})().catch(e=>{console.error(e);process.exitCode=1;});
