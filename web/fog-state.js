// No DOM control: the game edits a draft, storage owns the confirmed preference.
globalThis.createNfsFogState=function({Module,log=()=>{}}) {
  const levels=['off','original','medium','high','extreme'];let initialized=false;
  function apply(value) {
    const index=levels.indexOf(value);
    if(index<0 || Module._nfs_web_set_fog_level?.(index)!==1)throw Error('Could not apply confirmed fog preference: '+value);
  }
  return {
    refresh() {
      if(initialized || !Module.nfsUserStorage?.canStart())return;
      const value=Module.nfsUserStorage.info().fogLevel;apply(value);initialized=true;
      log('[fog preference] restored='+value+'; Graphics menu owns editing');
    },
    commit(index) {
      if(!initialized || !Number.isInteger(index) || index<0 || index>=levels.length || !Module.nfsUserStorage.canStart())return false;
      const value=levels[index],before=Module.nfsUserStorage.info().fogLevel;
      apply(value);
      if(!Module.nfsUserStorage.setFogLevel(value)) {apply(before);return false;}
      log('[fog preference] Graphics Done='+value+'; IndexedDB completion reported separately');return true;
    }
  };
};
