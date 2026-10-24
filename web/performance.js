// Main-thread CPU timings, not GPU timings. Native WebGL methods are observed
// without changing their arguments, return values or exceptions.
const perf = (() => {
  const clock = () => globalThis.performance?.now() ?? Date.now();
  let browser = {}, methods = {}, audioNode, audioLast = 0, phase = 'startup';
  let previous = clock();
  const snapshots = [];
  const add = (key, n=1) => { browser[key] = (browser[key] || 0) + n; };
  if (typeof WebGL2RenderingContext !== 'undefined') {
    const prototype = WebGL2RenderingContext.prototype;
    for (const key of Object.getOwnPropertyNames(prototype)) {
      const descriptor = Object.getOwnPropertyDescriptor(prototype, key);
      if (key === 'constructor' || typeof descriptor.value !== 'function') continue;
      const original = descriptor.value;
      Object.defineProperty(prototype, key, {...descriptor, value: function(...args) {
        const start = clock();
        try { return original.apply(this, args); }
        finally { add('webglCalls'); add('webglMainCpuMs', clock()-start); methods[key]=(methods[key]||0)+1; }
      }});
    }
  }
  function audioHook() {
    const node = Module.SDL3?.audio_playback?.scriptProcessorNode;
    if (!node || node === audioNode || !node.onaudioprocess) return;
    audioNode = node;
    const original = node.onaudioprocess;
    node.onaudioprocess = function(event) {
      const t = clock(), expected = 1000 * event.outputBuffer.length / event.outputBuffer.sampleRate;
      if (audioLast) {
        const late = Math.max(0, t-audioLast-expected);
        add('audioCallbackLateMs', late);
        browser.audioCallbackMaxLateMs = Math.max(browser.audioCallbackMaxLateMs || 0, late);
        if (late > expected) add('audioCallbackLateEvents');
      }
      audioLast=t; add('audioBrowserCallbacks');
      try { return original.call(this,event); }
      finally { add('audioBrowserCpuMs',clock()-t); }
    };
  }
  function collect() {
    if (typeof Module._nfs_web_perf_snapshot !== 'function') return;
    const t = clock();
    const cxx = JSON.parse(Module.UTF8ToString(Module._nfs_web_perf_snapshot()));
    const report = {build: expectedBuild, phase, wallMs:t-previous,
      visibility: document.hidden ? 'hidden' : 'visible',
      audioState:Module.SDL3?.audioContext?.state || 'absent', browser, webglMethods:methods, cxx};
    previous=t; browser={}; methods={};
    snapshots.push(report);
    const frames=cxx.counters.softwareFrames+cxx.counters.glideFrames;
    const display=document.getElementById('metrics');
    if (display) display.textContent = phase + ': ' + (1000*frames/report.wallMs).toFixed(1) +
      ' submitted FPS; WebGL ' + (1000*(report.browser.webglCalls||0)/report.wallMs).toFixed(0) +
      ' calls/s; audio ' + report.audioState;
    log('[perf] '+JSON.stringify(report));
    return report;
  }
  function mark(label) { collect(); phase=label; log('[phase] '+label); }
  setInterval(audioHook,250);
  setInterval(collect,5000);
  const api = {add, clock, snapshots, collect, mark};
  window.nfsPerformance=api;
  return api;
})();
