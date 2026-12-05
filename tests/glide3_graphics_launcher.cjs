// Exercise the diagnostic aggregate collector with controlled snapshot results.
// No browser, game, WASM or storage database is opened.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const text=fs.readFileSync('experiments/modern-glide3/game_preview.html','utf8');
const first=text.indexOf('function collectDiagnostics(){'),last=text.indexOf('if(diagnostics)setInterval(collectDiagnostics,5000);',first);
assert(first>=0 && last>first);const collector=text.slice(first,last);
let calls=0,state=1,payload={atMonotonicMs:100};const rows=[];
const c={diagnosticsReady:true,diagnosticsStopped:false,diagnosticWindow:null,graphicsAuditEnabled:true,lastGraphicsAt:null,
 cadenceAuditEnabled:false,
 Module:{_nfs_glide3_graphics_snapshot(){++calls;return JSON.stringify(payload);},UTF8ToString:s=>s,_nfs_glide3_graphics_status:()=>state},
 collectChannel:(name,body)=>{if(name==='graphics-audit')body();},record:(...a)=>rows.push(a),
 logDownload:{remember(){}},detail:false,mprotectWindow:0,mprotectTotal:0,logReceived:0,logBytes:0,appendMs:0,domUpdates:0,domMs:0,used:0,diagnosticFailures:new Set()};
vm.createContext(c);vm.runInContext(collector,c);
const run=()=>vm.runInContext('collectDiagnostics()',c),samples=()=>rows.filter(r=>r[0]==='[graphics-validation]');
run();assert.equal(samples().length,0);state=0;run();assert.equal(samples().length,1);
run();run();assert.equal(samples().length,1,'Cached snapshot must not be counted as a new window');
payload={atMonotonicMs:200};run();assert.equal(samples().length,2);
state=2;run();assert.equal(samples().length,2);assert(rows.some(r=>r[0]==='[graphics-validation-status]'));
const before=calls;c.graphicsAuditEnabled=false;run();assert.equal(calls,before,'Disabled collector must not call the snapshot export');
const cadence=()=>rows.filter(r=>r[0]==='[browser-cadence]').map(r=>JSON.parse(r[1]));
assert.deepEqual(cadence(),[],'Cadence requires opt-in');
c.cadenceAuditEnabled=true;
c.browserCadence={intervals:2,over33Ms:1,over66Ms:0,maxMs:45,maxEndMonotonicMs:1005,hist:[1,1],swapsBetweenCallbacks:[0,1,1,0]};
let now=8.5;
c.performance={timeOrigin:1000,now:()=>now+=1.5};
c.document={hidden:false,hasFocus:()=>true};
run();
assert.deepEqual(cadence(),[{intervals:2,over33Ms:1,over66Ms:0,maxMs:45,maxEndMonotonicMs:1005,
 hist:[1,1],swapsBetweenCallbacks:[0,1,1,0],atMonotonicMs:1010,collectionMs:1.5,hidden:false,focused:true}]);
assert(Object.values(c.browserCadence).flat().every(value=>value===0),'Publication clears only the aggregate window');
console.log('GRAPHICS-LAUNCHER-PASS: pending, new/cached publications, nonblocking busy status, disable and retained evidence');
