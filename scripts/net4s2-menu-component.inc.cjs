   if(loading.startsWith('summary33')||loading.startsWith('earlyquit32')){
    assert([2,3].includes(n));const summary=loading.startsWith('summary33'),old=loading.endsWith('-old'),phase=summary?33:32;
    if(old)assert.equal(n,3);
    await Promise.all(peers.map(p=>p.call(16)));
    // Summary is after teardown; EarlyQuit precedes it. Both use real R teardown.
    if(summary)await Promise.all(peers.map(p=>p.call(27)));
    const before=await Promise.all(peers.map(p=>p.snapshot()));
    const op=(summary?31:32)+(old?2:0);
    const loadOne=async p=>{try{loadResults[p.name]=await p.call(op);}catch(e){loadErrors[p.name]=e.message;}};
    const observe=async(p,test,label)=>{for(let tries=0;tries<300;tries++){
     const s=await p.snapshot();if(test(s))return s;await delay(5);
    }throw Error('Original '+label+' not observed '+p.name);};
    loadingCalls.push(loadOne(host));
    for(const c of clients)await observe(c,s=>s.diagnosis.phases[phase].callbacks===1,'CLIENT callback'+phase);
    const ordered=arrival==='client-first'?clients.slice().reverse():clients;
    for(const c of ordered){
     loadingCalls.push(loadOne(c));
     if(summary)await loadingCalls.at(-1);
     else await observe(c,s=>s.diagnosis.phases[7].calls===1,'CLIENT original action4 return then teardown7');
    }
    await Promise.race([Promise.all(loadingCalls),delay(1800)]);
    const last=await Promise.all(peers.map(p=>p.snapshot()));
    result.loading={kind:loading,arrival,coverage:'Original HOST44e4c0/CLIENT33 fragment, or whole4c5720 action4/request32 then explicit native4c5560; no world or menu replay',results:loadResults,errors:loadErrors,before,snapshots:last};
    const h=last[0].diagnosis.phases[phase];assert.equal(h.calls,1);
    for(const row of last.slice(1)){const c=row.diagnosis.phases[phase];for(const k of ['calls','returns','callbacks','requests','replies'])assert.equal(c[k],1);}
    if(old){
     assert.equal(h.returns,0);assert.equal(last[0].barriers.net4s2.operations.find(s=>s.phase===phase).handoffs,0);
     for(let peer=1;peer<n;peer++){assert.equal(h.published[peer],0);assert.equal(h.consumed[peer],0);}
     assert.equal(last[0].transition.transport.streams.filter(s=>s.state===5&&s.queued===6).length,2);
     assert(last[0].transition.threads.some(t=>t.latest.pc===0x4a6ab0&&t.latest.expectedBarrier===phase&&t.latest.vm.depth===1&&t.latest.vm.waiting>0));
     if(!summary){assert.equal(last[0].diagnosis.phases[7].calls,0);for(const row of last.slice(1)){assert.equal(row.diagnosis.phases[7].calls,1);assert.equal(row.diagnosis.phases[7].returns,0);}}
     result.loading.outcome='Prior-policy original HOST retention; both real replies queued; NOT a successful transition';
    }else{
     await Promise.all(loadingCalls);assert.equal(Object.keys(loadResults).length,n);assert.equal(h.returns,1);
     const s=last[0].barriers.net4s2.operations.find(s=>s.phase===phase);assert(s);
     assert.equal(s.calls,n===3?1:0);assert.equal(s.scopeExits,n===3?1:0);assert.equal(s.nativeReturns,n===3?1:0);
     if(n===2)assert.equal(s.handoffs,0);
     for(let peer=1;peer<n;peer++){
      assert.equal(h.published[peer],1);assert.equal(h.consumed[peer],1);
      if(n===3){assert.equal(s.callbacks[peer],1);assert.equal(s.published[peer],1);assert.equal(s.consumed[peer],1);const events=last[0].barriers.net4s2.recent;const pub=events.find(e=>e.event==='ACK-published'&&e.peer===peer),cons=events.find(e=>e.event==='ACK-consumed'&&e.peer===peer);assert(pub&&cons&&pub.sequence<cons.sequence);assert(!events.some(e=>e.event==='release-request'&&e.peer===peer&&e.sequence>pub.sequence&&e.sequence<cons.sequence),'No unnecessary handoff between real ACK publication and native consumption');}
     }
     for(const row of last)for(const k of ['timeoutBranches','inactivePeerBranches','cancelBranches'])assert.equal(row.barriers.waitOutcomes[k],0);
     for(const row of last.slice(1))assert(row.barriers.net4s2.operations.every(s=>s.calls===0&&s.handoffs===0),'No CLIENT permission');
     const seven=last[0].diagnosis.phases[7];assert.equal(seven.returns,1);
     for(let peer=1;peer<n;peer++){assert.equal(seven.published[peer],1);assert.equal(seven.consumed[peer],1);}
     for(const row of last.slice(1)){assert.equal(row.diagnosis.phases[7].returns,1);assert.equal(row.diagnosis.phases[7].replies,1);}
     result.loading.outcome='Original callbacks, unique per-peer ACK consumption and caller return; original teardown completed; no whole UI/world claim';
    }
   }
