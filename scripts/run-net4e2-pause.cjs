"use strict";
// Reuse the existing isolated driver without changing NET-4E1 or production.
const fs=require("node:fs"),path=require("node:path"),assert=require("node:assert/strict");
let source=fs.readFileSync(path.join(__dirname,"run-net4e1-pause.cjs"),"utf8");
function replace(before,after){assert.equal(source.split(before).length,2);source=source.replace(before,after);}
replace("net4e1_loading.js","net4e2_loading.js");
replace("assert.equal((await host.call(1)).result,1);",
 "for(const p of peers)assert.equal((await p.call(18)).result,4,'Native TCP menu preparation');\n   assert.equal((await host.call(1)).result,1);");
replace("result.pass=true;",`result.preparationPassed=true;
   result.runtime8Acceptance=loading==='runtime'&&result.loading.runtime8.every(p=>p.calls===1&&p.returns===1)&&result.loading.nativeStateLogs.every(p=>p.state.some(s=>s.includes('paused=1')));
   result.pass=result.runtime8Acceptance;
   if(!result.pass){result.blocker='Runtime8 and native pause activation have not both been reached; no admission integration is authorized by this result';process.exitCode=2;}`);
module._compile(source,__filename);
