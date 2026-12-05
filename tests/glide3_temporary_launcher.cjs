// Execute launcher setup in Node with strict storage doubles; NEVER NFS/WASM.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const html=fs.readFileSync('experiments/modern-glide3/game_preview.html','utf8');
const code=html.split('<script>')[1].split('</script>')[0].replaceAll('@NFS_WEB_BUILD_ID@','test-preview').replace('@NFS_LOG_DOWNLOAD_JS@',fs.readFileSync('experiments/modern-glide3/log_download.js','utf8')).replace('@NFS_WEB_PLAYER_JS@',fs.readFileSync('web/player-controls.js','utf8')).replace('@NFS_WEB_CRITICAL_RECORD_JS@','').replace('@NFS_FRAME_CAPTURE_JS@',fs.readFileSync('experiments/modern-glide3/frame_capture.js','utf8')).replace('@NFS_WEB_FULLSCREEN_JS@',fs.readFileSync('web/fullscreen.js','utf8')).replace('@NFS_GLIDE3_STORAGE_MODE@','temporary-MEMFS-only').replace('@NFS_GLIDE3_STORAGE_SCRIPTS@','').replace('@NFS_GLIDE3_STORAGE_PROFILE_JS@',fs.readFileSync('experiments/modern-glide3/storage_profile.js','utf8')).replace('@NFS_NETIPX1_SCRIPT@','').replace('@NFS_WEB_MENU_MOUSE_JS@','').replace('@NFS_WEB_TOUCH_JS@','').replace('@NFS_WEB_TOUCH_LAUNCHER_JS@','').replace('@NFS_WEB_XBOX_JS@','').replace('@NFS_DIAGNOSTICS_JS@','true').replace('bindNfsFullscreenVisibility(window,gameStage,Module.canvas,fullscreenButton);','');
const ipxUrl='ws://127.0.0.1:8016/netipx1/ipx2';
async function run(storage,mounted=false,search="",profile='test-preview',ipx=false) {
 const nodes={};const intervals=new Map(),events=new Map(),canvasEvents=new Map();const directories=[],calls=[],visibility=[];
 // Presentation adapters are explicit doubles here. Mouse/touch have separate tests.
 const presentation={bindNfsMenuMouse(){},bindNfsTouch(){},bindNfsNativeName:()=>()=>false,
  bindNfsLoading:()=>({stage(){},ready(){},start(){},fail(){},packageStatus(){}})};
 const context={...presentation,URL,navigator:{userAgent:'Node contract double'},crossOriginIsolated:true,URLSearchParams,location:{href:'http://127.0.0.1:8025/nfs3hp.html',search},performance,setInterval(fn,ms){intervals.set(ms,fn);},setTimeout(){},console,
  document:{body:{classList:{contains:()=>false},appendChild(){}},visibilityState:'visible',addEventListener(name,fn){events.set(name,fn);},getElementById(id){return this.querySelector('#'+id);},querySelector(selector){return nodes[selector]??=(selector==='#canvas'?{width:640,height:480,focus(){},addEventListener(name,fn){canvasEvents.set(name,fn);}}:{disabled:true,textContent:'',setAttribute(){},addEventListener(){}});}},
  fetch:async()=>({json:async()=>({id:profile,storage,artifacts:{},netIpx1:ipx?{url:ipxUrl,defaultProvider:'IPX'}:null}),headers:{get:()=> 'main-preserved'}}),
  addEventListener(name,fn){events.set(name,fn);}};
 context.window=context;
 Object.defineProperty(context,'indexedDB',{get(){throw Error('Persistent DB must not be accessed');}});
 vm.createContext(context);vm.runInContext(code.replaceAll('test-preview',profile),context);
 context.Module._nfs_glide3_diagnostics_detail=value=>assert.equal(value,(new URLSearchParams(search).get('diagnostics')==='verbose'?1:0)+(new URLSearchParams(search).get('imageDiagnostics')==='1'?2:0)+(new URLSearchParams(search).get('drawChecks')==='primitive'?4:0)+(new URLSearchParams(search).get('clearTrace')==='1'?8:0)+(new URLSearchParams(search).get('bridgeMode')==='per-call'?16:0)+(new URLSearchParams(search).get('bridgeScope')==='export'?32:0)+(new URLSearchParams(search).get('batching')==='off'?64:0)+(new URLSearchParams(search).get('stateUpdates')==='full'?128:0)+(new URLSearchParams(search).get('ownershipChecks')==='full'?256:0)+(new URLSearchParams(search).get('drawTiming')==='full'?512:0));
 context.Module.IDBFS={};
 context.Module.FS={root:{mount:{type:{},mountpoint:'/',mounts:mounted?[{type:context.Module.IDBFS,mountpoint:'/nfs3-user',mounts:[]}]:[]}},mkdirTree:path=>directories.push(path),mount(){throw Error('Persistent filesystem must not be mounted');},syncfs(){throw Error('Must not sync persistent data');}};
 context.Module._nfs_glide3_preview_capabilities=()=>1;context.Module._nfs_web_set_fog_level=()=>1;context.Module.callMain=args=>calls.push(Array.from(args));
 context.Module._nfs_glide3_race_visibility=value=>visibility.push(value);
 let rejectIpx;
 if(ipx){
  context.connectNetIpx=(module,url)=>{
   assert.equal(module,context.Module);assert.equal(url,ipxUrl);
   return new Promise((resolve,reject)=>{rejectIpx=reject;});
  };
 }
 let captureRequested=false;
 context.Module._nfs_glide3_capture_arm=()=>{captureRequested=true;return 1;};context.Module._nfs_glide3_capture_disarm=()=>{captureRequested=false;};
 const initialization=context.Module.onRuntimeInitialized();
 if(ipx){
  await new Promise(setImmediate);
  assert.equal(nodes['#start'].disabled,false,'A pending IPX handshake must not block single-player');
  rejectIpx(Error('controlled relay outage'));
  await new Promise(setImmediate); // Drain the launcher's async data-check/connection chain.
  assert.equal(nodes['#start'].disabled,false);
  assert.equal(nodes['#net-ipx-status'].hidden,false);
  assert.ok(context.previewLog.some(line=>line.includes('[ipx-connect-error]')));
 }
 await initialization;
 if(storage!=='temporary-MEMFS-only'||mounted) {
  assert.equal(nodes['#start'].disabled,true);assert.equal(nodes['#status'].textContent,'Preview verification failed');assert.equal(directories.length,0);
 } else {
  assert.deepEqual(visibility,[1]);context.document.visibilityState='hidden';events.get('visibilitychange')();
  context.document.visibilityState='visible';events.get('visibilitychange')();events.get('pagehide')();events.get('pageshow')();events.get('freeze')();events.get('resume')();
  assert.deepEqual(visibility,[1,0,1,0,1,0,1]);
  if(new URLSearchParams(search).get('capture')==='mirror'){assert.equal(captureRequested,true);assert.equal(nodes['#capture'].textContent,'Cancel capture');nodes['#capture'].onclick();assert.equal(captureRequested,false);}
  assert.equal(nodes['#capture'].disabled,false);nodes['#capture'].onclick();assert.equal(captureRequested,true);assert.equal(nodes['#capture'].textContent,'Cancel capture');nodes['#capture'].onclick();assert.equal(captureRequested,false);
  assert.equal(nodes['#start'].disabled,false);assert.equal(context.Module.nfsUserStorage,undefined);
  assert.deepEqual(directories,['/game/fedata/config','/game/fedata/stats/carspecs','/game/fedata/save']);
  nodes['#start'].onclick();assert.deepEqual(calls,[['/game']]);assert.equal(context.Module.nfsFogState.commit(3),true);
  assert.equal(context.Module.nfsUserStorage,undefined);
  if(profile.includes('net2b-transition-preview')||profile.includes('net2c-phase1-preview')||profile.includes('net2e-host-ack15-preview')||profile.includes('net2i-common-barrier-preview')||profile.includes('net2k-runtime8-preview')){
   const key=canvasEvents.get('keydown'),pointer=canvasEvents.get('pointerdown');assert.ok(key&&pointer);
   const count=()=>context.previewLog.filter(line=>line?.includes('[net2b-input]')).length;
   key({type:'keydown',key:'A'});pointer({type:'pointerdown',button:2});assert.equal(count(),0);
   const activation={type:'keydown',key:'Enter',preventDefault(){throw Error('Input consumed');},stopPropagation(){throw Error('Input stopped');}};
   for(let i=0;i<40;++i)key(activation);assert.equal(count(),32);
   if(profile.includes('net2k-runtime8-preview')){
    const escape={...activation,key:'Escape'};for(let i=0;i<20;++i)key(escape);
    assert.equal(context.previewLog.filter(line=>line?.includes('[net2k-escape]')).length,8);
    assert.equal(count(),32);
   }
  }else assert.equal(canvasEvents.has('pointerdown'),false);
  // NET-2A periodic publication is cached in JS. Download must never call WASM,
  // even when guest execution/publication is inaccessible at click time.
  let lobbyReads=0;
  context.Module.UTF8ToString=value=>value;
  context.Module._nfs_net2a_lobby_snapshot=()=>{++lobbyReads;return '{"schema":1,"enabled":true,"events":7,"recent":[]}';};
  let transitionReads=0;
  context.Module._nfs_net2b_transition_snapshot=()=>{++transitionReads;return '{"schema":1,"enabled":true,"threads":[],"events":[]}';};
  let barrierReads=0;
  context.Module._nfs_net2i_barrier_snapshot=()=>{++barrierReads;return '{"schema":1,"calls":12,"handoffs":5,"recent":[]}';};
  intervals.get(5000)();assert.equal(lobbyReads,1);
  context.Module._nfs_net2a_lobby_snapshot=()=>{++lobbyReads;throw Error('Guest inaccessible during click');};
  context.Module._nfs_net2b_transition_snapshot=()=>{++transitionReads;throw Error('VM inaccessible during click');};
  context.Module._nfs_net2i_barrier_snapshot=()=>{++barrierReads;throw Error('No barrier snapshot during download');};
  nodes['#download'].onclick();assert.equal(lobbyReads,1);
  assert.equal(transitionReads,1);
  assert.equal(barrierReads,1);
  assert.ok(context.previewLog.some(line=>line?.includes('[net2i-barriers-final]')&&line.includes('"calls":12')));
  assert.ok(context.previewLog.some(line=>line?.includes('[net2b-transition-final]')));
  assert.ok(context.previewLog.some(line=>line?.includes('[net2a-lobby-final]')&&line.includes('"events":7')));
  delete context.Module._nfs_net2a_lobby_snapshot;
  delete context.Module._nfs_net2b_transition_snapshot;
  delete context.Module._nfs_net2i_barrier_snapshot;
  for(let i=0;i<100;++i)context.Module.printErr('warning: unsupported syscall: __syscall_mprotect');
  assert.equal(context.previewLog.filter(x=>x.includes('warning: unsupported syscall: __syscall_mprotect')).length,1);
  context.Module.printErr('other fatal');assert.ok(context.previewLog.some(x=>x.includes('other fatal')));
  context.Module.UTF8ToString=x=>x;context.Module._nfs_glide3_diagnostics_snapshot=()=> '{}';
  let costStatus=1;
  context.Module._nfs_glide3_cost_snapshot=()=>'{"startMonotonicMs":100,"endMonotonicMs":5100}';
  context.Module._nfs_glide3_cost_snapshot_status=()=>costStatus;
  intervals.get(5000)();
  assert.ok(!context.previewLog.some(x=>x.includes('[draw-cost]')),'Pending publication must not disable the source');
  costStatus=0;
  let costs=context.previewLog.filter(x=>x.includes('[launcher-log-cost] '));let counts=JSON.parse(costs.at(-1).split('[launcher-log-cost] ')[1]);
  assert.equal(counts.mprotectWarnings,100);assert.equal(counts.mprotectWarningsTotal,100);
  intervals.get(5000)();costs=context.previewLog.filter(x=>x.includes('[launcher-log-cost] '));counts=JSON.parse(costs.at(-1).split('[launcher-log-cost] ')[1]);assert.equal(counts.mprotectWarnings,0);assert.equal(counts.mprotectWarningsTotal,100);
  assert.ok(context.previewLog.some(x=>x.includes('[draw-cost]') && x.includes('startMonotonicMs')));
  const displays=[];nodes['#log']={set textContent(value){displays.push(value);}};intervals.get(1000)();intervals.get(1000)();assert.equal(displays.length,1);
  for(let i=0;i<15000;++i)vm.runInContext('record("ring",'+i+')',context);
  assert.equal(context.previewLog.length,10000);assert.ok(context.previewLog.at(-1).endsWith('ring 14999'));assert.ok(context.previewBootstrap.length<=512);
  intervals.get(1000)();assert.equal(displays.length,2);assert.ok(displays.at(-1).split('\n').length<=45);
  let snapshots=0,otherSnapshots=0;context.Module._nfs_glide3_diagnostics_snapshot=()=>{++snapshots;throw Error('controlled snapshot failure');};
  context.Module._nfs_web_perf_snapshot=()=>{++otherSnapshots;return '{}';};
  context.Module._nfs_glide3_race_snapshot=()=>'{"total":{"simulationPerReal":1},"configurationTotal":{}}';
  intervals.get(5000)();intervals.get(5000)();assert.equal(snapshots,1);assert.equal(otherSnapshots,2);
  assert.ok(context.previewLog.some(line=>line.includes('[race-clock]')),'Broken backend summary must not disable the race clock');
  context.Module.onAbort('controlled fatal');intervals.get(5000)();assert.equal(snapshots,1);assert.ok(context.previewLog.some(line=>line.includes('controlled fatal')));
  let downloaded=false;context.Blob=Blob;context.URL={createObjectURL:()=> 'blob:test',revokeObjectURL(){}};context.document.createElement=()=>({click(){downloaded=true;}});nodes['#download'].onclick();assert.equal(downloaded,true);
  // A separate live-observer download, no VM lock or game interaction. The
  // production code waits asynchronously for a fresh bounded publication.
  vm.runInContext('diagnosticsStopped=false;diagnosticFailures.clear()',context);downloaded=false;
  let ticket=0;context.Module._nfs_glide3_race_request=()=>++ticket;context.Module._nfs_glide3_race_completed=()=>ticket;
  context.Module._nfs_glide3_diagnostics_snapshot=()=>'{}';
  context.Module._nfs_glide3_race_snapshot=()=>'{"total":{"simulationPerReal":1},"configurationTotal":{}}';
  intervals.get(5000)();
  context.Module._nfs_glide3_race_snapshot=()=>{throw Error('No guest calls during download');};
  nodes['#download'].onclick();assert.equal(downloaded,true);
  assert.ok(context.previewLog.some(line=>line.includes('[race-clock-final]') && line.includes('fresh=false source=last-coherent-periodic')));
 }
}
(async()=>{await run('temporary-MEMFS-only');await run('persistent');await run('temporary-MEMFS-only',true);await run('temporary-MEMFS-only',false,'?drawTiming=full');await run('temporary-MEMFS-only',false,'?diagnostics=verbose');await run('temporary-MEMFS-only',false,'?imageDiagnostics=1');await run('temporary-MEMFS-only',false,'?drawChecks=primitive');await run('temporary-MEMFS-only',false,'?diagnostics=verbose&imageDiagnostics=1&drawChecks=primitive');await run('temporary-MEMFS-only',false,'?clearTrace=1&bridgeMode=per-call');await run('temporary-MEMFS-only',false,'?bridgeScope=export');await run('temporary-MEMFS-only',false,'?capture=mirror');await run('temporary-MEMFS-only',false,'?batching=off');await run('temporary-MEMFS-only',false,'?stateUpdates=full&ownershipChecks=full');await run('temporary-MEMFS-only',false,'','nfs3-net2b-transition-preview-fixture');await run('temporary-MEMFS-only',false,'','nfs3-net2c-phase1-preview-fixture');await run('temporary-MEMFS-only',false,'','nfs3-net2e-host-ack15-preview-fixture');await run('temporary-MEMFS-only',false,'','nfs3-net2i-common-barrier-preview-fixture');await run('temporary-MEMFS-only',false,'','nfs3-net2k-runtime8-preview-fixture');console.log('GLIDE3-TEMPORARY-LAUNCHER-PASS: readiness, real directories, no IDBFS mount/read/sync, temporary fog and rejected storage mode; doubles only, no game');})().catch(e=>{console.error(e);process.exitCode=1;});
run('temporary-MEMFS-only',false,'','test-preview',true).then(()=>{
 console.log('GLIDE3-IPX-LAUNCHER-PASS: pending and unavailable relay leave single-player available');
}).catch(error=>{console.error(error);process.exitCode=1;});
