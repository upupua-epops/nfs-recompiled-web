// Native visibility history is separate from errors/performance samples.
// Long runs retain a bounded tail without changing the live preview cadence.
globalThis.createNfsVisibilityLog = function() {
  const rows=[];let characters=0,dropped=0;
  return {
    accept(timestamped,text) {
      if(!text.startsWith('[visibility'))return false;
      rows.push(timestamped);characters+=timestamped.length;
      while(rows.length>128 || characters>262144) {characters-=rows.shift().length;++dropped;}
      return true;
    },
    capture(Module,log) {
      if(typeof Module?._nfs_web_visibility_snapshot!=='function')return;
      try {
        const json=Module.UTF8ToString(Module._nfs_web_visibility_snapshot());
        JSON.parse(json); // Incomplete worker publication is reported, never used as a partial snapshot.
        log('[visibility recent] '+json);
      } catch(error) {log('[visibility snapshot error] '+String(error));}
    },
    merge(base,summary=true) {
      const combined=[...base,...rows];combined.sort();
      if(summary)combined.push(new Date().toISOString()+' [visibility history] retained='+rows.length+' dropped='+dropped+'; latest native window is in [visibility recent]');
      return combined;
    },
    info:()=>({lines:rows.length,characters,dropped})
  };
};
