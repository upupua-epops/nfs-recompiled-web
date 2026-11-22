   if(loading.startsWith('finish7')){
    assert(n>=2&&n<=8);if(n===2)assert.equal(loading,'finish7');
    // Real input5/6 creates the critical resource that original teardown deletes.
    await Promise.all(peers.map(p=>p.call(16)));
    const op=loading==='finish7'?27:loading==='finish7-old'?28:loading==='finish7-client-only'?29:30;
    const loadOne=async p=>{try{loadResults[p.name]=await p.call(op);}catch(e){loadErrors[p.name]=e.message;}};
    const ordered=arrival==='simultaneous'||process.env.NET4G3_REVERSE_REPLIES==='1'?clients.slice().reverse():clients;
    const pending=async p=>{for(let tries=0;tries<300;tries++){
     const s=await p.snapshot();if(s.diagnosis.phases[7].calls===1)return s;await delay(5);
    }throw Error('Original Finish7 entry not observed '+p.name);};
    if(arrival==='request-first'){
     loadingCalls.push(loadOne(host));await pending(host);
     for(const c of ordered){for(let tries=0;tries<300;tries++){
      const s=await c.snapshot();if(s.diagnosis.phases[7].callbacks===1)break;
      assert(tries<299,'Original request7 callback required');await delay(5);
     }loadingCalls.push(loadOne(c));await loadingCalls.at(-1);}
    }else{
     for(const c of ordered){loadingCalls.push(loadOne(c));await pending(c);}
     loadingCalls.push(loadOne(host));await pending(host);
    }
    await Promise.race([Promise.all(loadingCalls),delay(1800)]);
    const last=await Promise.all(peers.map(p=>p.snapshot()));
    result.loading={kind:loading,arrival,coverage:'Whole original teardown4c5560 and native input5/6; no world or results UI',results:loadResults,errors:loadErrors,snapshots:last};
    if(loading==='finish7'){
     await Promise.all(loadingCalls);assert.equal(Object.keys(loadResults).length,n);
     for(const row of last){const d=row.diagnosis.phases[7];assert.equal(d.calls,1);assert.equal(d.returns,1);
      const s=row.barriers.net4e12r;assert.equal(s.calls,n>2?1:0);assert.equal(s.scopeExits,n>2?1:0);assert.equal(s.nativeReturns,n>2?1:0);if(n===2)assert.equal(s.handoffs,0);
      for(const key of ['timeoutBranches','inactivePeerBranches','cancelBranches'])assert.equal(row.barriers.waitOutcomes[key],0);
     }
     for(let peer=1;peer<n;peer++){const d=last[0].diagnosis.phases[7];assert.equal(d.published[peer],1);assert.equal(d.consumed[peer],1);
      const r=last[0].barriers.net4e12r;if(n>2){assert.equal(r.callbacks[peer],1);assert.equal(r.published[peer],1);assert.equal(r.consumed[peer],1);}
      const c=last[peer].diagnosis.phases[7];for(const key of ['callbacks','requests','replies'])assert.equal(c[key],1);
     }
     result.loading.outcome='All original teardown7 calls returned with original callbacks/ACK exactly once; not Race Results UI';
    }else{
     const h=last[0].diagnosis.phases[7];assert.equal(h.returns,0);
     if(loading==='finish7-client-only'){
      assert.equal(Object.keys(loadResults).length,n-1);
      for(const c of last.slice(1)){assert.equal(c.diagnosis.phases[7].returns,1);assert.equal(c.diagnosis.phases[7].replies,1);}
      assert.equal(last[0].transition.transport.streams.filter(s=>s.state===5&&s.queued===6).length,n-1);
     }else{
      assert.equal(Object.keys(loadResults).length,0);
      for(const c of last.slice(1)){assert.equal(c.diagnosis.phases[7].callbacks,0);assert.equal(c.diagnosis.phases[7].replies,0);assert.equal(c.transition.transport.streams.filter(s=>s.state===5&&s.queued===6).length,1);}
     }
     result.loading.outcome='Controlled original Finish7 VM retention, not a successful transition';
    }
   }
