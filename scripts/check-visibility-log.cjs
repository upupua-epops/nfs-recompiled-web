// Controlled log/DOM-free export tests; no browser or game.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const context=vm.createContext({Date,JSON});
vm.runInContext(fs.readFileSync(require('node:path').join(__dirname,'../web/visibility-log.js'),'utf8'),context);
const log=context.createNfsVisibilityLog();
for(let i=0;i<500;i++)assert.equal(log.accept(String(i).padStart(4,'0')+' [visibility] sample','[visibility] sample'),true);
assert.equal(log.info().lines,128);assert.equal(log.info().dropped,372);
assert.equal(log.accept('fatal','Assertion failed: complete error'),false);
const all=log.merge(['0001 Assertion failed: complete error']);assert.equal(all[0],'0001 Assertion failed: complete error');
assert.ok(all.at(-1).includes('dropped=372'));
for(let i=0;i<10;i++)log.accept('x'.repeat(65536),'[visibility recent]');
assert.ok(log.info().characters<=262144 && log.info().lines<=128);
let calls=0;const recorded=[];
const Module={_nfs_web_visibility_snapshot:()=>{calls++;return 1;},UTF8ToString:()=>'{"status":"ready","snapshot":{"windows":[{"endMs":900000}]}}'};
log.capture(Module,message=>recorded.push(message));assert.equal(calls,1);assert.ok(recorded[0].includes('900000'));
Module.UTF8ToString=()=>'{partial';log.capture(Module,message=>recorded.push(message));assert.ok(recorded[1].startsWith('[visibility snapshot error]'));
Module.UTF8ToString=()=>'{"status":"busy"}';log.capture(Module,message=>recorded.push(message));assert.ok(recorded[2].includes('busy'));assert.equal(calls,3);
if(process.argv[2]) {
  const native=fs.readFileSync(process.argv[2],'utf8');
  const read=label=>{
    const row=native.split('\n').find(row=>row.startsWith(label));assert.ok(row,'Native publication missing: '+label);
    const data=JSON.parse(row.slice(label.length));assert.equal(data.status,'ready');return data.snapshot;
  };
  const long=read('VISIBILITY-LONG-JSON:');assert.equal(long.windows.length,6);assert.equal(long.windows.at(-1).endMs,900000);
  assert.ok(long.windows.every(window=>window.views[0].viewLevel===0 && window.views[0].cutoff===500));
  assert.ok(long.events.length<=32);
  const epochs=read('VISIBILITY-EPOCH-JSON:');assert.deepEqual(epochs.windows.map(window=>window.views[0].viewLevel),[2,2,0]);
  assert.deepEqual(epochs.windows.map(window=>window.views[0].cutoff),[275,275,500]);
  assert.deepEqual(epochs.windows.map(window=>window.views[0].passes),[1,1,1]);
  console.log('NATIVE-VISIBILITY-JSON-PASS: actual exported publications parse, retain bounded long-session windows, and separate pre/post-change counters and native settings.');
}
console.log('VISIBILITY-LOG-PASS: long-session bounded history/bytes, errors retained separately, chronological download merge, one nonblocking snapshot read, busy/malformed states explicit. No browser/game.');
