// Local-only user files. Shared by the launcher and isolated browser probes.
// IDBFS owns the storage format; this module validates a small snapshot manifest.
globalThis.createNfsUserStorage = function(Module, options = {}) {
  const FS = Module.FS, idbfs = Module.IDBFS;
  const root = options.root || '/nfs3-user';
  if (root !== '/nfs3-user' && root !== '/nfs3-glide3-user' && !/^\/nfs3-storage-test-[a-z0-9-]+$/.test(root)) throw Error('Invalid storage namespace');
  const schema = 2, compatibility = 'nfs3-modern-240a083a-config20f0';
  const fogLevels = ['off','original','medium','high','extreme'];
  let fogLevel='original', committedFogLevel=null, preferencePending=false, lastSavedPreference=false;
  const log = options.log || (() => {}), changed = options.changed || (() => {});
  let state = 'restoring', detail = 'Restoring local saves…', persisted = null;
  let pending = new Map(), committed = new Map(), running = null, timer = null;
  // Opt-in informational watchdog. It never settles/cancels the underlying save.
  const saveWatchdogMs=options.saveWatchdogMs ?? 0;
  if(!Number.isFinite(saveWatchdogMs) || saveWatchdogMs<0)throw Error('Invalid save watchdog');
  let operationPending=false, outcomeUnconfirmed=false, inFlight=0;
  const seeds = new Map();
  const failedFiles = new Set();
  let revision = 0, savedRevision = 0, stamp = Date.now(), releaseLock, lockTask;
  let started = false, disposed = false, failures = 0, lastSavedPaths = [], configRequested = false;
  const info = () => ({state, detail, persisted, revision, savedRevision, pending: pending.size+Number(preferencePending), fogLevel, committedFogLevel, preferencePending, configRequested, failedFiles:[...failedFiles], lastSavedPaths, root, operationPending, outcomeUnconfirmed, inFlight,
    hasUnconfirmedChanges:!!(configRequested || pending.size || preferencePending || operationPending || failedFiles.size)});
  function emit(message) { detail = message; changed(info()); }
  function savedKinds() {
    return [...new Set([...lastSavedPaths.map(path=>path==='fedata/config/config.dat' ? 'settings and player data' :
      path.startsWith('fedata/save/') ? 'game saves' : 'player statistics'),...(lastSavedPreference ? ['web fog preference'] : [])])].join(', ');
  }
  function allowed(path) {
    return path === 'fedata/config/config.dat' || path === 'fedata/stats/records.dat' ||
      path === 'fedata/save/addon-unlocks.txt' || path === 'fedata/save/addon-career.txt' ||
      /^fedata\/stats\/carspecs\/player[12]\.spc$/.test(path) ||
      /^fedata\/save\/[a-z0-9 _-]{1,32}\.(kot|trn|gst|rp3)$/.test(path);
  }
  function key(path) {
    const normalized = String(path).replaceAll('\\', '/').toLowerCase();
    return normalized.startsWith('/game/') && allowed(normalized.slice(6)) ? normalized.slice(6) : null;
  }
  const exists = path => FS.analyzePath(path).exists;
  function validateBytes(path, bytes) {
    if (!(bytes instanceof Uint8Array) || !bytes.length || bytes.length > 16*1024*1024) throw Error('Invalid saved file size: '+path);
    const word = bytes.length >= 4 ? new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength).getUint32(0, true) : 0;
    if ((path === 'fedata/config/config.dat' || /\.(kot|trn)$/.test(path)) && (bytes.length !== 0x20f0 || word !== 0x20f0))
      throw Error('Incompatible configuration block: '+path);
    if (path === 'fedata/stats/records.dat' && (bytes.length !== 0x4197c || word !== 0x10))
      throw Error('Incompatible record table: '+path);
    // The first SPC word is not a version: the real writer also emits zeroed
    // per-player blocks. Only its proven fixed size is checked here.
    if (/\.spc$/.test(path) && bytes.length !== 0x960) throw Error('Incompatible car specifications: '+path);
    if (path === 'fedata/save/addon-career.txt') {
      if (bytes.length > 65536) throw Error('Invalid addon career size');
      const lines = new TextDecoder('utf-8', {fatal:true}).decode(bytes).split('\n');
      if (lines.shift() !== 'NFS3-CAREER-1' || lines.pop() !== '') throw Error('Invalid addon career header');
      const masks = lines.shift()?.split(' ');
      if (masks?.length !== 3 || masks.some((m,i)=>! /^(0|[1-9][0-9]{0,2})$/.test(m) || Number(m) > (i===0 ? 31 : 511)))
        throw Error('Invalid imported career marks');
      const grants = new Set(), results = new Set();
      for (const line of lines) {
        if (/^U [a-z0-9]{4}$/.test(line)) {
          if (grants.has(line) || grants.size >= 4096) throw Error('Invalid career grant');
          grants.add(line);
          continue;
        }
        const match = /^([FKQET]) ([0-3]) ([0-8]) ([01]) ([0-3]) ([1-9]|1[0-6])$/.exec(line);
        if (!match) throw Error('Invalid career result');
        const [,event,mode,track,skill,variant,value] = match;
        const valid = event === 'F' ? +mode <= 2 : value === '1' &&
          (event === 'K' ? mode === '2' : event === 'T' ?
            mode === '0' && +track <= 4 && skill === '0' && variant === '0' : mode === '3');
        const key = match.slice(1,6).join(' ');
        if (!valid || results.has(key)) throw Error('Invalid career result');
        results.add(key);
      }
    }
    if (path === 'fedata/save/addon-unlocks.txt') {
      const rows = new TextDecoder('utf-8', {fatal:true}).decode(bytes).split('\n');
      const header = rows.shift(), end = rows.pop();
      if (header !== 'NFS3-ADDON-1' || end !== '' || rows.length > 4096 ||
          new Set(rows).size !== rows.length || rows.some(id => !/^[a-z0-9]{4}$/.test(id)))
        throw Error('Invalid optional car unlocks');
    }
  }
  function logViewDistance(stage,path,bytes) {
    if(path!=='fedata/config/config.dat' || !bytes)return;
    const index=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength).getUint32(0xe8,true);
    const name=['Full','Far','Medium','Close'][index] || 'Unknown';
    log('[visibility storage] stage='+stage+' ViewDistance='+name+'('+index+'); validated native config bytes; not an applied renderer claim');
  }
  async function digest(bytes) {
    return [...new Uint8Array(await crypto.subtle.digest('SHA-256', bytes))].map(b=>b.toString(16).padStart(2,'0')).join('');
  }
  function assertExclusiveMount() {
    const foreign=mount=>!!mount && ((mount.type===idbfs && mount.mountpoint!==root) || (mount.mounts||[]).some(foreign));
    if(foreign(FS.root?.mount))throw Error('Foreign persistent mount; refusing cross-profile synchronization');
  }
  const plainSync = populate => new Promise((resolve,reject) => FS.syncfs(populate, error=>error ? reject(error) : resolve()));
  async function sync(populate) {
    assertExclusiveMount();
    if(populate || !options.strictTransactions)return plainSync(populate);
    // Installed IDBFS suppresses request-error default aborts. Keep its format,
    // reconciliation and callbacks, but abort the selected DB's actual write
    // transaction on error. Do not settle the save until complete/abort fires.
    const db=await getDB(),original=db.transaction,descriptor=Object.getOwnPropertyDescriptor(db,'transaction');
    return new Promise((resolve,reject)=>{
      const active=new Set();let callbackDone=false,failure=null,finished=false;
      const finish=()=>{
        if(finished || !callbackDone || active.size)return;
        finished=true;if(descriptor)Object.defineProperty(db,'transaction',descriptor);else delete db.transaction;
        if(failure)reject(failure);else resolve();
      };
      const fail=error=>{
        failure ||= error || Error('Local save transaction failed');
        for(const tx of active)try{tx.abort();}catch(_){} // Already terminal: still await its event.
      };
      db.transaction=function(...args){
        const tx=original.apply(this,args);
        if(args[1]==='readwrite') {
          active.add(tx);
          tx.addEventListener('error',event=>fail(event.target.error));
          tx.addEventListener('abort',()=>{failure ||= tx.error || Error('Local save transaction aborted');active.delete(tx);finish();});
          tx.addEventListener('complete',()=>{active.delete(tx);finish();});
        }
        return tx;
      };
      try {FS.syncfs(false,error=>{if(finished)return;callbackDone=true;if(error)fail(error);finish();});}
      catch(error){callbackDone=true;fail(error);finish();}
    });
  }
  const getDB = () => new Promise((resolve,reject) => idbfs.getDB(root, (error,db)=>error ? reject(error) : resolve(db)));
  async function remoteEntries() {
    const db = await getDB();
    return new Promise((resolve,reject) => {
      const result = new Map(), tx = db.transaction([idbfs.DB_STORE_NAME], 'readonly');
      tx.onerror = tx.onabort = () => reject(tx.error || Error('Local save read failed'));
      tx.oncomplete = () => resolve(result);
      const request = tx.objectStore(idbfs.DB_STORE_NAME).openCursor();
      request.onsuccess = () => { const c=request.result; if(c) {result.set(c.key,c.value);c.continue();} };
    });
  }
  // Preflight remote records before IDBFS populates paths: corrupt keys or links
  // must not write outside the isolated mount, even temporarily during restore.
  async function validateRemote(entries) {
    if (!entries.size) return {files:[],fogLevel:null,migrate:false};
    const manifest = entries.get(root+'/manifest.json');
    if (!manifest || !FS.isFile(manifest.mode) || !(manifest.contents instanceof Uint8Array) || manifest.contents.length > 65536)
      throw Error('Missing or invalid local save manifest');
    const data = JSON.parse(new TextDecoder('utf-8', {fatal:true}).decode(manifest.contents));
    if (![1,schema].includes(data.schema) || data.compatibility !== compatibility || !Array.isArray(data.files) || data.files.length > 128)
      throw Error('Incompatible local save schema; existing data preserved');
    const retiredFog=data.schema===schema && data.preferences?.fogLevel==='castillayleon';
    if (data.schema===schema && (!data.preferences || Array.isArray(data.preferences) ||
        Object.keys(data.preferences).length!==1 || (!fogLevels.includes(data.preferences.fogLevel) && !retiredFog)))
      throw Error('Invalid web fog preference; existing data preserved');
    const expected = new Set([root+'/manifest.json']), seen = new Set();
    let total = 0;
    for (const file of data.files) {
      if (!file || !allowed(file.path) || seen.has(file.path)) throw Error('Unexpected/duplicate saved path');
      seen.add(file.path);
      if (file.deleted === true) continue;
      const name = root+'/files/'+file.path, entry = entries.get(name);
      if (!entry || !FS.isFile(entry.mode) || !(entry.contents instanceof Uint8Array)) throw Error('Missing saved payload: '+file.path);
      validateBytes(file.path, entry.contents);
      total += entry.contents.length;
      if (total > 32*1024*1024 || file.size !== entry.contents.length || file.sha256 !== await digest(entry.contents))
        throw Error('Saved payload integrity failure: '+file.path);
      expected.add(name);
      for (let parent=name.slice(0,name.lastIndexOf('/'));parent.length>root.length;parent=parent.slice(0,parent.lastIndexOf('/'))) expected.add(parent);
    }
    // Empty known parent directories can remain after a saved-file deletion.
    for (const dir of ['/files','/files/fedata','/files/fedata/config','/files/fedata/stats','/files/fedata/stats/carspecs','/files/fedata/save']) expected.add(root+dir);
    for (const [name,entry] of entries) {
      if (typeof name !== 'string' || !expected.has(name) || (!FS.isFile(entry.mode) && !FS.isDir(entry.mode))) throw Error('Unexpected local save entry');
      if (name !== root+'/manifest.json' && FS.isFile(entry.mode) && !seen.has(name.slice((root+'/files/').length))) throw Error('Orphan saved payload');
    }
    return {files:data.files,fogLevel:retiredFog ? 'original' : data.schema===schema ? data.preferences.fogLevel : null,
      committedFogLevel:data.schema===schema ? data.preferences.fogLevel : null,retiredFog,migrate:data.schema===1};
  }
  async function acquire() {
    let resolveAcquired, rejectAcquired;
    const acquired = new Promise((resolve,reject)=>{resolveAcquired=resolve;rejectAcquired=reject;});
    lockTask = navigator.locks.request('nfs3-storage:'+root, {ifAvailable:true}, async lock => {
      if (!lock) {rejectAcquired(Error('Another tab owns these saves; close it and reload'));return;}
      const held = new Promise(resolve=>{releaseLock=resolve;}); resolveAcquired(); await held;
    }).catch(rejectAcquired);
    await acquired;
  }
  async function initialize() {
    try {
      if (!globalThis.indexedDB || !idbfs || !globalThis.crypto?.subtle || !navigator.locks?.request)
        throw Error('Required local storage capabilities unavailable');
      // FS.syncfs reconciles every mounted IDBFS. Reject foreign mounts before
      // opening a DB so a separate namespace cannot accidentally sync Glide2.
      assertExclusiveMount();
      await acquire();
      for (const path of ['fedata/stats/records.dat','fedata/stats/carspecs/player1.spc','fedata/stats/carspecs/player2.spc'])
        if(exists('/game/'+path)) seeds.set(path,FS.readFile('/game/'+path).slice());
      FS.mkdirTree(root); FS.mount(idbfs, {autoPersist:false}, root);
      // IDBFS opens can be blocked by browser policy. A timeout must never be
      // interpreted as a first run; any late restore affects only this mount.
      let timeout;
      const restore = (async()=>{const entries=await remoteEntries();const files=await validateRemote(entries);
        for(const entry of entries.values()) {const time=entry.timestamp?.getTime();if(!Number.isFinite(time))throw Error('Invalid saved timestamp');stamp=Math.max(stamp,time+1);}
        await sync(true);return files;})();
      let snapshot;
      try { snapshot=await Promise.race([restore,new Promise((_,reject)=>{timeout=setTimeout(()=>reject(Error('Local save restoration timed out')),20000);})]); }
      finally {clearTimeout(timeout);}
      const files=snapshot.files;
      if (disposed) throw Error('Storage disposed');
      // Validate the entire snapshot before changing any of the game's files.
      const restored = files.map(file=>({file,bytes:file.deleted ? null : FS.readFile(root+'/files/'+file.path)}));
      for (const {file,bytes} of restored) {
        const destination='/game/'+file.path;
        FS.mkdirTree(destination.slice(0,destination.lastIndexOf('/')));
        if (bytes) FS.writeFile(destination,bytes);
        else if (exists(destination)) FS.unlink(destination);
        log('[storage] restored '+file.path+(bytes ? ' bytes='+bytes.length+' sha256='+file.sha256 : ' deleted'));
        logViewDistance('restored',file.path,bytes);
      }
      committed=new Map(files.map(f=>[f.path,f]));
      fogLevel=snapshot.fogLevel || 'original';committedFogLevel=snapshot.committedFogLevel ?? snapshot.fogLevel;
      if(snapshot.migrate) {
        // Only a validated, committed native config proves a saved Fog Off.
        const config=restored.find(r=>r.file.path==='fedata/config/config.dat' && r.bytes);
        if(config && new DataView(config.bytes.buffer,config.bytes.byteOffset,config.bytes.byteLength).getUint32(0x1694,true)===0)
          fogLevel='off';
        preferencePending=true;revision++;
        log('[storage] schema 1 -> 2 migration; fog='+fogLevel+'; native payloads preserved; IndexedDB pending');
      }
      if(snapshot.retiredFog) {
        preferencePending=true;revision++;
        log('[storage] retired fog preference -> original; native payloads preserved; IndexedDB pending');
      }
      try {persisted=typeof navigator.storage?.persisted === 'function' ? await navigator.storage.persisted() : null;}
      catch(error) {log('[storage] persisted() unavailable: '+String(error));}
      state='ready';emit(files.length ? 'Local saves restored. Ready.' : 'First run: game defaults retained; waiting for a game save.');
      log('[storage] restore complete; files='+files.length+'; persisted='+persisted+'; root='+root);
      if(preferencePending) await flush();
      return true;
    } catch(error) {
      state='blocked';log('[storage] restore failed; existing IndexedDB untouched: '+String(error));
      emit('Could not restore local saves. Existing data preserved. Reload to retry, or continue without saving.');return false;
    }
  }
  function failure(error) {
    failures++;
    state='save-error';log('[storage] NOT SAVED: '+String(error));
    emit('Not saved locally: '+String(error)+'. Keep this page open; retry saving or download the log.');
  }
  function fileClosed(path, removed=false) {
    const relative=key(path);if (!relative || state==='temporary' || state==='blocked' || disposed) return;
    if (!['ready','saving','save-uncertain','save-error'].includes(state)) {failure(Error('Game write before restore completed'));return;}
    try {
      const bytes=removed ? null : FS.readFile('/game/'+relative).slice();
      if (bytes) validateBytes(relative,bytes);
      failedFiles.delete(relative);
      const seed=seeds.get(relative);
      if (bytes && seed && bytes.length===seed.length && seed.every((v,i)=>v===bytes[i]) && !committed.has(relative) && !pending.has(relative)) {
        if(state==='save-error' && !failedFiles.size && !pending.size && !preferencePending && !running) {
          state='ready';emit('Game file write recovered; unchanged packaged data retained. No changes pending.');
        }
        log('[storage] unchanged packaged baseline not copied to IndexedDB: '+relative);return;
      }
      pending.set(relative,bytes); revision++;
      if(relative==='fedata/config/config.dat') configRequested=false;
      log('[storage] MEMFS confirmed close '+relative+(bytes ? ' bytes='+bytes.length : ' deleted')+'; revision='+revision+'; IndexedDB pending');
      logViewDistance('MEMFS-close',relative,bytes);
      if (state==='save-error') {emit('New game changes remain unsaved. Retry saving when storage is available.');return;}
      if(outcomeUnconfirmed) {emit('Save outcome unconfirmed; newer changes retained in memory. Keep this page open.');return;}
      emit('Game changes in memory; saving locally…');
      if (!timer) timer=setTimeout(()=>{timer=null;flush();},150);
    } catch(error) {failedFiles.add(relative);failure(error);}
  }
  async function flush() {
    if (running) return running;
    if (state==='save-error' || state==='blocked' || state==='temporary' || disposed || (!pending.size && !preferencePending)) return false;
    if (timer) {clearTimeout(timer);timer=null;}
    running=(async()=>{
      while ((pending.size || preferencePending) && state!=='save-error') {
        const batch=pending;pending=new Map();const targetRevision=revision, initialFailures=failures;
        const targetFog=fogLevel, batchPreference=preferencePending;preferencePending=false;
        const next=new Map(committed);state='saving';operationPending=true;inFlight=batch.size+Number(batchPreference);
        emit('Saving game changes to this browser…');
        let watchdog;
        const settled=()=>{if(watchdog)clearTimeout(watchdog);operationPending=false;outcomeUnconfirmed=false;inFlight=0;};
        if(saveWatchdogMs)watchdog=setTimeout(()=>{
          outcomeUnconfirmed=true;if(state!=='save-error')state='save-uncertain';
          log('[storage] outcome unconfirmed; operation still pending; no cancellation or overlapping retry');
          emit('Save outcome unconfirmed. The operation is still pending; keep this page open. Retrying is disabled until it settles.');
        },saveWatchdogMs);
        try {
          for (const [path,bytes] of batch) {
            const destination=root+'/files/'+path;
            if (bytes) {
              const sha256=await digest(bytes);FS.mkdirTree(destination.slice(0,destination.lastIndexOf('/')));
              FS.writeFile(destination,bytes);FS.utime(destination,++stamp,stamp);
              next.set(path,{path,size:bytes.length,sha256});
            } else {
              if (exists(destination)) FS.unlink(destination);next.set(path,{path,deleted:true});
            }
          }
          if(next.size>128 || [...next.values()].reduce((sum,f)=>sum+(f.deleted?0:f.size),0)>32*1024*1024)
            throw Error('Local save snapshot exceeds the supported file/size limit');
          const manifest=root+'/manifest.json';
          FS.writeFile(manifest,JSON.stringify({schema,compatibility,preferences:{fogLevel:targetFog},files:[...next.values()].sort((a,b)=>a.path.localeCompare(b.path))}));
          FS.utime(manifest,++stamp,stamp);
          await sync(false); // IDBFS callback follows transaction completion.
          settled();
          committed=next;savedRevision=targetRevision;lastSavedPaths=[...batch.keys()];
          committedFogLevel=targetFog;lastSavedPreference=batchPreference;
          if(batchPreference) log('[storage] web fog IndexedDB committed='+targetFog+'; revision='+savedRevision);
          log('[storage] IndexedDB committed revision='+savedRevision+'; pending='+(pending.size+Number(preferencePending)));
          for(const path of lastSavedPaths) {
            const file=committed.get(path);
            log('[storage] committed '+path+(file.deleted ? ' deleted' : ' bytes='+file.size+' sha256='+file.sha256));
            logViewDistance('IndexedDB-committed',path,batch.get(path));
          }
          if(failures===initialFailures) {
            state='ready';
            emit(configRequested ? 'Earlier changes saved; confirmed settings still waiting for the game writer…' :
              pending.size || preferencePending ? 'Earlier changes saved; newer changes still pending…' :
              'Saved locally: '+savedKinds()+' (revision '+savedRevision+'). '+
              (persisted===true ? 'Persistent storage granted.' : 'Best effort: the browser may clear site data.'));
          }
        } catch(error) {
          settled();
          pending=new Map([...batch,...pending]);preferencePending=preferencePending || batchPreference;failure(error);return false;
        }
      }
      return state!=='save-error';
    })();
    try {return await running;} finally {running=null;}
  }
  return {
    initialize, fileClosed, flush, info,
    setFogLevel(value) {
      if(!fogLevels.includes(value) || !['ready','saving','save-uncertain','save-error','temporary'].includes(state) || disposed) return false;
      if(value===fogLevel) return true;
      fogLevel=value;
      if(state==='temporary') {emit('TEMPORARY SESSION: web fog preference will not be saved.');return true;}
      preferencePending=true;revision++;
      log('[storage] web fog preference='+value+'; revision='+revision+'; IndexedDB pending');
      emit(state==='save-error' ? 'Web fog preference is not saved. Retry saving.' : 'Web fog preference in memory; saving locally…');
      if(outcomeUnconfirmed) {emit('Save outcome unconfirmed; updated fog preference retained in memory.');return true;}
      if(!timer && state!=='save-error') timer=setTimeout(()=>{timer=null;flush();},150);
      return true;
    },
    configSaveRequested(reason) {
      if(state==='temporary' || state==='blocked' || disposed) return;
      if(configRequested) {failure(Error('Overlapping game configuration writers'));return;}
      configRequested=true;log('[storage] confirmed settings ('+reason+'); game writer pending');
      emit('Settings confirmed in the game; local save pending…');
    },
    configSaveFinished() {
      if(!configRequested) return;
      configRequested=false;failedFiles.add('fedata/config/config.dat');
      failure(Error('Game configuration writer returned without a valid config.dat close'));
    },
    fileError(path) {const relative=key(path);if(relative && state!=='temporary' && state!=='blocked') {failedFiles.add(relative);failure(Error('Game file write/close failed: '+path));}},
    canStart() {return ['ready','saving','save-uncertain','save-error','temporary'].includes(state);},
    markStarted() {started=true;},
    temporary() {if (state!=='blocked' || started) return false;state='temporary';emit('TEMPORARY SESSION: changes will be lost on reload; existing local saves will not be overwritten.');return true;},
    async retry() {if(operationPending || running || state!=='save-error' || failedFiles.size || (!pending.size && !preferencePending)) return false;state='ready';return flush();},
    async requestPersistence() {
      try {persisted=typeof navigator.storage?.persist === 'function' ? await navigator.storage.persist() : null;log('[storage] persist() result='+persisted);}
      catch(error) {log('[storage] persist() failed: '+String(error));}
      if(state==='ready' && (configRequested || pending.size || preferencePending)) emit('Changes still pending; local save has not completed.');
      else if(state==='ready') emit((savedRevision ? 'Saved locally: '+savedKinds()+' (revision '+savedRevision+').' : 'Local saves ready.')+
        (persisted===true ? ' Persistent storage granted.' : ' Best effort: the browser may clear site data.'));
      else changed(info());return persisted;
    },
    async dispose() {if(timer)clearTimeout(timer);if(running)await running;disposed=true;if(releaseLock)releaseLock();if(lockTask)await lockTask;}
  };
};
