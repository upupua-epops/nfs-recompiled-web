   if(loading.startsWith('summary33')||loading.startsWith('earlyquit32')){
    assert(n>=2&&n<=8);
    const summary=loading.startsWith('summary33'),old=loading.endsWith('-old'),phase=summary?33:32;
    const prior=process.env.NET4G5C_EXPECT_PRIOR==='1';
    if(old)assert.equal(n,3);
    if(prior)assert(n>=4&&!old);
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
    const machineOf=p=>prepared[peers.indexOf(p)].state.localMachine;
    const ordered=arrival==='client-first'?clients.slice().reverse():clients.slice();
    if(process.env.NET4G5C_REPLY_ORDER){
     const order=process.env.NET4G5C_REPLY_ORDER.split(',').map(Number);
     assert.deepEqual(order.slice().sort((a,b)=>a-b),clients.map(machineOf).sort((a,b)=>a-b));
     ordered.splice(0,ordered.length,...order.map(machine=>clients.find(p=>machineOf(p)===machine)));
    }
    for(const c of ordered){
     loadingCalls.push(loadOne(c));
     if(summary)await loadingCalls.at(-1);
     else await observe(c,s=>s.diagnosis.phases[7].calls===1,'CLIENT original action4 return then teardown7');
    }
    await Promise.race([Promise.all(loadingCalls),delay(1800)]);
    const last=await Promise.all(peers.map(p=>p.snapshot()));
    result.loading={kind:loading,arrival,replyOrder:ordered.map(machineOf),coverage:'Original HOST44e4c0/CLIENT33 fragment, or whole4c5720 action4/request32 then explicit native4c5560; no world or menu replay',results:loadResults,errors:loadErrors,before,snapshots:last};
    const h=last[0].diagnosis.phases[phase];assert.equal(h.calls,1);
    for(const row of last.slice(1)){const c=row.diagnosis.phases[phase];for(const k of ['calls','returns','callbacks','requests','replies'])assert.equal(c[k],1);}
    if(old||prior){
     assert.equal(h.returns,0);assert.equal(h.callbacks,0);
     const scope=last[0].barriers.net4s2.operations.find(s=>s.phase===phase);
     assert.equal(scope.handoffs,0);
     if(prior)assert.equal(scope.calls,0);
     for(let peer=1;peer<n;peer++){assert.equal(h.published[peer],0);assert.equal(h.consumed[peer],0);}
     assert.equal(last[0].transition.transport.streams.filter(s=>s.state===5&&s.queued===6).length,n-1);
     const wait=last[0].transition.threads.find(t=>t.latest.pc===0x4a6ab0&&t.latest.expectedBarrier===phase)?.latest;
     assert(wait&&wait.host===wait.vm.owner&&wait.entry===wait.vm.entry&&wait.vm.depth===1&&wait.vm.waiting>0);
     const receiver=last[0].transition.transport.waits.find(t=>t.entry===0x4df730);
     assert(receiver&&receiver.stage===3&&receiver.transportWake===receiver.vmReacquired+1);
     if(!summary){assert.equal(last[0].diagnosis.phases[7].calls,0);for(const row of last.slice(1)){assert.equal(row.diagnosis.phases[7].calls,1);assert.equal(row.diagnosis.phases[7].returns,0);}}
     result.loading.outcome='Prior-policy original HOST retention; each real reply queued; no HOST return';
    }else{
     await Promise.all(loadingCalls);assert.equal(Object.keys(loadResults).length,n);assert.equal(h.returns,1);
     const s=last[0].barriers.net4s2.operations.find(s=>s.phase===phase);assert(s);
     assert.equal(s.calls,n>2?1:0);assert.equal(s.scopeExits,n>2?1:0);assert.equal(s.nativeReturns,n>2?1:0);
     if(n===2)assert.equal(s.handoffs,0);
     for(let peer=1;peer<n;peer++){
      assert.equal(h.published[peer],1);assert.equal(h.consumed[peer],1);
      if(n>2){assert.equal(s.callbacks[peer],1);assert.equal(s.published[peer],1);assert.equal(s.consumed[peer],1);const events=last[0].barriers.net4s2.recent;const pub=events.find(e=>e.event==='ACK-published'&&e.peer===peer),cons=events.find(e=>e.event==='ACK-consumed'&&e.peer===peer);assert(pub&&cons&&pub.sequence<cons.sequence);assert(!events.some(e=>e.event==='release-request'&&e.peer===peer&&e.sequence>pub.sequence&&e.sequence<cons.sequence),'No unnecessary handoff between real ACK publication and native consumption');}
     }
     for(const row of last)for(const k of ['timeoutBranches','inactivePeerBranches','cancelBranches'])assert.equal(row.barriers.waitOutcomes[k],0);
     for(const row of last.slice(1))assert(row.barriers.net4s2.operations.every(s=>s.calls===0&&s.handoffs===0),'No CLIENT permission');
     const seven=last[0].diagnosis.phases[7];assert.equal(seven.returns,1);
     for(let peer=1;peer<n;peer++){assert.equal(seven.published[peer],1);assert.equal(seven.consumed[peer],1);}
     for(const row of last.slice(1)){assert.equal(row.diagnosis.phases[7].returns,1);assert.equal(row.diagnosis.phases[7].replies,1);}
     result.loading.outcome='Original callbacks, unique per-peer ACK consumption and caller return; original teardown completed; no whole UI/world claim';
    }
   }
