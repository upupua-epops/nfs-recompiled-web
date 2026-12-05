// Launcher storage only. No renderer, guest-clock or native-format changes.
globalThis.createGlide3StorageProfile=function({Module,document,window,log,mode,diagnostics=true,testRoot=null,saveWatchdogMs=20000}) {
  const persistent=mode==='isolated-IDBFS-glide3';
  if(!persistent && mode!=='temporary-MEMFS-only')throw Error('Unknown Glide3 storage profile');
  if(testRoot!==null && (!persistent || !/^\/nfs3-storage-test-[a-z0-9-]+$/.test(testRoot)))
    throw Error('Only explicit isolated test namespaces are permitted');
  const root=testRoot || '/nfs3-glide3-user';
  let initialized=false,started=false;
  const node=id=>document.querySelector('#'+id);
  function changed(info) {
    const status=node('storage-status');
    if (diagnostics) status.textContent='['+info.state+'] '+info.detail;
    else {
      const messages={
        blocked:'Could not restore your saves. Reload to retry, or continue without saving.',
        saving:'Saving…', 'save-uncertain':'Saving is taking longer than expected. Keep this page open.',
        'save-error':'Could not save your changes. Keep this page open and retry.',
        temporary:'Temporary session. Changes will not be saved.'
      };
      status.textContent=messages[info.state] || '';
      node('storage-controls').hidden=!status.textContent;
    }
    node('storage-retry').hidden=info.state!=='save-error';
    node('storage-retry').disabled=info.operationPending;
    node('storage-temporary').hidden=info.state!=='blocked';
    node('storage-persist').disabled=!['ready','saving','save-uncertain','save-error'].includes(info.state);
    Module.nfsFogState?.refresh();
    // State transitions only; never a frame/primitive log or guest export.
    log('[storage-state]',JSON.stringify(info));
  }
  return {
    async initialize(info) {
      if(info.storage!==mode || (persistent && info.storageRoot!=='/nfs3-glide3-user'))throw Error('Preview storage manifest mismatch');
      const mounted=m=>!!m && ((Module.IDBFS && m.type===Module.IDBFS)||m.mountpoint?.startsWith('/nfs3-user')||m.mountpoint==='/nfs3-glide3-user'||(m.mounts||[]).some(mounted));
      if(Module.nfsUserStorage || mounted(Module.FS.root?.mount))throw Error('Unexpected persistent controller/mount before initialization');
      for(const directory of ['fedata/config','fedata/stats/carspecs','fedata/save'])Module.FS.mkdirTree('/game/'+directory);
      if(!persistent) {
        if(diagnostics)node('storage-description').textContent='Temporary session: no IndexedDB access. Reload discards changes.';
        log('[temporary-storage] real MEMFS directories prepared; no config.dat fabricated, no IndexedDB mounted');
        Module.nfsFogState={commit:value=>{const ok=Module._nfs_web_set_fog_level(value)===1;if(ok)log('[temporary-fog]',value,'session only; not saved');return ok;}};
        initialized=true;return true;
      }
      node('storage-controls').hidden=!diagnostics;
      node('storage-persist').hidden=!diagnostics;
      if(diagnostics)node('storage-description').textContent=(testRoot?'ISOLATED TEST STORAGE: ':'Persistent Glide3 profile: ')+root+
        '. Separate from Glide2; no import. Wait for Saved locally before reloading. Pending changes may be lost on closing.';
      node('storage-fog-note').hidden=!diagnostics;
      node('storage-fog-note').textContent='Fog is configured in Graphics → Advanced Graphics. Original preserves native fog; Medium, High and Extreme are port enhancements.';
      Module.nfsUserStorage=createNfsUserStorage(Module,{root,saveWatchdogMs,strictTransactions:true,log,changed});
      Module.nfsFogState=createNfsFogState({Module,log});
      node('storage-retry').onclick=()=>Module.nfsUserStorage.retry();
      node('storage-persist').onclick=()=>Module.nfsUserStorage.requestPersistence();
      node('storage-temporary').onclick=()=>{
        if(!initialized || started || !Module.nfsUserStorage.temporary())return;
        Module.nfsFogState.refresh();node('start').disabled=false;node('status').textContent='Ready — explicitly temporary session';
      };
      window.addEventListener('beforeunload',event=>{
        if(Module.nfsUserStorage.info().hasUnconfirmedChanges){event.preventDefault();event.returnValue='';}
        // A warning only. Never wait, call the guest, or promise an unload save.
      });
      const restored=await Module.nfsUserStorage.initialize();
      initialized=true;if(restored)Module.nfsFogState.refresh();
      log('[storage-profile]',mode,'root='+root,'restored='+restored,'schema=2; no Glide2 database accessed');
      return restored;
    },
    canStart(){return initialized && (!persistent || Module.nfsUserStorage.canStart());},
    markStarted(){started=true;Module.nfsUserStorage?.markStarted();},
    session(){return persistent && Module.nfsUserStorage?.info().state!=='temporary' ? 'isolated persistent Glide3 session' : 'temporary session';}
  };
};
