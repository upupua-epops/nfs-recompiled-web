'use strict';
// Isolated original-component diagnostics; no admission or EA state overrides.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const variant=process.env.NET4E2A_BOOTSTRAP||'none';assert(['none','worker','loading'].includes(variant));
let source=fs.readFileSync(path.join(__dirname,'run-net4e1-pause.cjs'),'utf8');
function replace(before,after){assert.equal(source.split(before).length,2);source=source.replace(before,after);}
replace('net4e1_loading.js','net4e2a_loading.js');
replace('assert.equal((await host.call(1)).result,1);',"for(const p of peers)assert.equal((await p.call(18)).result,4,'Original TCP selection');\n   assert.equal((await host.call(1)).result,1);");
replace('const commands={whole:10,source:11,redistribute:12,done:13,scene:14,config:15,input:16,runtime:17};',`const inputBefore=await Promise.all(peers.map(p=>p.call(21)));
   if(${JSON.stringify(variant)}==='loading')await Promise.all(peers.map(p=>p.call(22)));
   if(${JSON.stringify(variant)}==='worker'){
    for(const p of peers)assert.equal((await p.call(19)).result,1,'Original input-worker creation');
    await delay(50);await Promise.all(peers.map(p=>p.call(21)));
   }
   const commands={whole:10,source:11,redistribute:12,done:13,scene:14,config:15,input:16,runtime:17};`);
replace('const first=await Promise.all(peers.map(p=>p.snapshot()));await delay(250);',`await Promise.all(loadingCalls);await delay(350);await Promise.all(peers.map(p=>p.call(21)));
    const first=await Promise.all(peers.map(p=>p.snapshot()));await delay(250);`);
replace('result.pass=true;',`result.preparationComponentPassed=true;
   result.bootstrapVariant=${JSON.stringify(variant)};
   result.nativeRuntime8Reached=result.loading.runtime8?.every(p=>p.calls===1)||false;
   result.nativeInputSamples=peers.map(p=>({name:p.name,states:p.text.split('\\n').filter(s=>s.startsWith('NET4D1B-E2A ')).map(s=>JSON.parse(s.slice('NET4D1B-E2A '.length)))}));
   result.pass=result.nativeRuntime8Reached;
   if(!result.pass){result.limit='Original Runtime8 callsite not reached; setup coverage only';process.exitCode=2;}`);
module._compile(source,__filename);
