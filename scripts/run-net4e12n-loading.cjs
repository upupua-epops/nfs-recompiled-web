'use strict';
// Reuse the original runner/bootstrap/transport/criteria for unchanged components.
// New direct barrier components are explicitly NOT menu/world reproductions.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
let source=fs.readFileSync(path.join(__dirname,'run-net4d5b-loading.cjs'),'utf8');
function one(a,b){assert.equal(source.split(a).length,2,a);source=source.replace(a,b);}
one('net4d5b_loading.js','net4e12n_loading.js');
one('assert([2,3,4,8].includes(n));',"assert([2,3,4,8].includes(n)||(/^host(?:10|11)(?:-old)?$/.test(process.argv[9])&&n>=5&&n<=7));");
// Children receive --child arguments, not the controller's scenario. Apply the
// same controller-source changes in every process; branch variables stay local.
one("['whole','source','redistribute','done','scene','config','input'].includes(loading)","['whole','source','redistribute','done','scene','config','input','host11','host10','host11-old','host10-old'].includes(loading)");
one("assert.equal((await host.call(1)).result,1);","if(loading.startsWith('host'))for(const p of peers)assert((await p.call(18)).result>1,'Original TCP menu callback must select network mode');\n   assert.equal((await host.call(1)).result,1);");
const begin=source.indexOf('   const loadResults={},loadErrors={};'),end=source.indexOf('   result.pass=true;',begin);assert(begin>0&&end>begin);
const original=source.slice(begin,end);
source=source.slice(0,begin)+`   const loadResults={},loadErrors={};let loadingCalls=[];
   if(loading.startsWith('host')){
    assert(n>=3&&n<=8);const old=loading.endsWith('-old'),baseline=process.env.NET4_MENU_EXPECT_BASELINE==='1',phase=loading.startsWith('host11')?11:10;
    const op=(phase===11?23:24)+(old?2:0);
    const loadOne=async p=>{try{loadResults[p.name]=await p.call(op);}catch(e){loadErrors[p.name]=e.message;}};
    loadingCalls.push(loadOne(host));
    // Both arrival permutations are request-first: CLIENT10/11 policy is NOT
    // changed and no missing request is manufactured. Only callback observation
    // decides when an original client function may be entered.
    for(const c of clients){let published=false;for(let tries=0;tries<200;tries++){
     const s=await c.snapshot();const p=s.diagnosis.phases[phase];
     if(p&&p.callbacks===1){published=true;break;}await delay(5);
    }assert(published,'Original CLIENT callback required');}
    const ordered=arrival==='client-first'?clients.slice().reverse():clients;
    for(const c of ordered){loadingCalls.push(loadOne(c));await loadingCalls.at(-1);assert(c.latest,'Original CLIENT return');}
    await Promise.race([Promise.all(loadingCalls),delay(1500)]);
    const last=await Promise.all(peers.map(p=>p.snapshot()));
    result.loading={kind:loading,arrival,coverage:'Direct whole original barrier with explicit audited caller/action argument fixture; NOT native menu, coordinator, world, Race Results or Restart',results:loadResults,errors:loadErrors,snapshots:last};
    for(const c of last.slice(1)){const p=c.diagnosis.phases[phase];assert.equal(p.calls,1);assert.equal(p.returns,1);assert.equal(p.callbacks,1);assert.equal(p.requests,1);assert.equal(p.replies,1);}
    const h=last[0].diagnosis.phases[phase];
    if(old||baseline){assert.equal(Object.keys(loadResults).length,n-1);assert.equal(h.calls,1);assert.equal(h.returns,0);
     for(let peer=1;peer<n;peer++){assert.equal(h.published[peer],0);assert.equal(h.consumed[peer],0);}
     const pending=last[0].transition.transport.streams.filter(s=>s.state===5&&s.queued===6);assert.equal(pending.length,n-1);
     const wait=last[0].transition.threads.find(t=>t.latest.pc===0x4a6ab0&&t.latest.expectedBarrier===phase);
     assert(wait&&wait.latest.vm.depth===1&&wait.latest.vm.waiting>0);
     const menu=last[0].barriers.net4e12n.operations.find(x=>x.phase===phase);
     assert.equal(menu.calls,0);assert.equal(menu.handoffs,0);
     result.loading.outcome='Controlled original blocked HOST; six real reply bytes queued per connection, no callback/ACK consumption';
    }else{await Promise.all(loadingCalls);assert.equal(Object.keys(loadResults).length,n);assert.equal(h.calls,1);assert.equal(h.returns,1);
     const s=last[0].barriers.net4e12n.operations.find(x=>x.phase===phase);assert(s);assert.equal(s.calls,1);assert.equal(s.scopeExits,1);assert.equal(s.nativeReturns,1);assert(s.handoffs>0);
     for(let peer=1;peer<n;peer++){assert.equal(h.published[peer],1);assert.equal(h.consumed[peer],1);assert.equal(s.callbacks[peer],1);assert.equal(s.published[peer],1);assert.equal(s.consumed[peer],1);}
     for(const row of last)for(const key of ['timeoutBranches','inactivePeerBranches','cancelBranches'])assert.equal(row.barriers.waitOutcomes[key],0);
     result.loading.outcome='Original CLIENT replies and HOST callback publications/consumptions exactly once; whole original barrier returned';
    }
   }else{
`+original.replace('   const loadResults={},loadErrors={};\n','').replace('   const loadingCalls=[];','   loadingCalls=[];')+'   }\n'+source.slice(end);
module._compile(source,__filename);
