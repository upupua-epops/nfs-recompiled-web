// Generated-template logic with a deferred storage double; no DB/game/browser.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
let code=fs.readFileSync('experiments/modern-glide3/game_preview.html','utf8').split('<script>')[1].split('</script>')[0];
code=code.replace('@NFS_NETIPX1_SCRIPT@','');
for(const [key,value] of Object.entries({NFS_WEB_BUILD_ID:'fixture',NFS_WEB_PLAYER_JS:fs.readFileSync('web/player-controls.js','utf8'),NFS_WEB_CRITICAL_RECORD_JS:'',NFS_DIAGNOSTICS_JS:'true',NFS_WEB_MENU_MOUSE_JS:'',NFS_WEB_TOUCH_JS:'',NFS_WEB_TOUCH_LAUNCHER_JS:'',NFS_WEB_XBOX_JS:'',NFS_GLIDE3_STORAGE_MODE:'isolated-IDBFS-glide3',NFS_GLIDE3_STORAGE_SCRIPTS:fs.readFileSync('web/fog-state.js','utf8'),NFS_GLIDE3_STORAGE_PROFILE_JS:fs.readFileSync('experiments/modern-glide3/storage_profile.js','utf8'),NFS_LOG_DOWNLOAD_JS:fs.readFileSync('experiments/modern-glide3/log_download.js','utf8'),NFS_FRAME_CAPTURE_JS:fs.readFileSync('experiments/modern-glide3/frame_capture.js','utf8'),NFS_WEB_FULLSCREEN_JS:fs.readFileSync('web/fullscreen.js','utf8')}))code=code.replaceAll('@'+key+'@',value);
async function run({restore=true,search='',manifestRoot='/nfs3-glide3-user',ipx=false}={}){
 const nodes={},calls=[],roots=[],events={};let resolveRestore,entered;
 const waiting=new Promise(r=>resolveRestore=r),initializing=new Promise(r=>entered=r);let state='restoring';
 const context={bindNfsNativeName:()=>({pointer:()=>false}),bindNfsMenuMouse(){},bindNfsTouch(){},
  bindNfsLoading:()=>({stage(){},ready(){},start(){},fail(){},packageStatus(){}}),
  navigator:{userAgent:'Node fixture'},URL,URLSearchParams,location:{href:'http://127.0.0.1:8025/nfs3hp.html',search},crossOriginIsolated:true,performance,setTimeout(){},setInterval(){},
  addEventListener:(name,fn)=>{events[name]=fn;},document:{body:{classList:{contains:()=>false}},visibilityState:'visible',addEventListener(){},getElementById:id=>context.document.querySelector('#'+id),querySelector:id=>nodes[id]??={disabled:true,hidden:true,textContent:'',width:640,height:480,focus(){},setAttribute(){},addEventListener(){}}},
  fetch:async()=>({json:async()=>({id:'fixture',storage:'isolated-IDBFS-glide3',storageRoot:manifestRoot,artifacts:{},netIpx1:ipx?{defaultProvider:'IPX',url:'ws://127.0.0.1:8016/netipx1/ipx2'}:null}),headers:{get(){return 'unchanged';}}})};
 context.window=context;vm.createContext(context);vm.runInContext(code,context);
 const Module=context.Module;Module.FS={root:{mount:{type:{},mounts:[]}},mkdirTree(){}};Module.IDBFS={};
 Module._nfs_glide3_diagnostics_detail=()=>{};Module._nfs_glide3_preview_capabilities=()=>1;Module._nfs_web_set_fog_level=i=>{Module.appliedFog=i;return 1;};Module._nfs_glide3_race_visibility=()=>{};Module.callMain=args=>calls.push(Array.from(args));
 context.createNfsUserStorage=(module,options)=>{roots.push(options.root);const storage={async initialize(){entered();const ok=await waiting;state=ok?'ready':'blocked';options.changed(storage.info());return ok;},
  info:()=>({state,detail:state,root:options.root,fogLevel:'original',operationPending:false}),canStart:()=>['ready','temporary'].includes(state),markStarted(){},temporary(){state='temporary';options.changed(storage.info());return true;},retry(){},requestPersistence(){}};return storage;};
 if(ipx)context.connectNetIpx=()=>new Promise(()=>{});
 const promise=Module.onRuntimeInitialized();
 if(ipx){
  await new Promise(setImmediate);
  assert.equal(roots.length,1,'IPX negotiation must not block storage restoration');
 }
 if(manifestRoot!=='/nfs3-glide3-user'||search.includes('=/nfs3-user')){await promise;assert.equal(nodes['#start'].disabled,true);assert.equal(calls.length,0);assert.equal(roots.length,0);return;}
 await initializing;assert.equal(nodes['#start'].disabled,true);nodes['#start'].onclick();assert.equal(calls.length,0);assert.equal(Module.appliedFog,undefined);
 resolveRestore(restore);await promise;
 if(!restore){assert.equal(nodes['#start'].disabled,true);assert.equal(nodes['#storage-temporary'].hidden,false);nodes['#storage-temporary'].onclick();}
 assert.equal(nodes['#start'].disabled,false);assert.equal(Module.appliedFog,1);nodes['#start'].onclick();assert.deepEqual(calls,[['/game']]);
 assert.deepEqual(roots,[search?'/nfs3-storage-test-launcher':'/nfs3-glide3-user']);
 assert.ok(nodes['#storage-fog-note'].textContent.includes('Extreme'));
}
(async()=>{await run();await run({restore:false});await run({search:'?storageTestRoot=/nfs3-storage-test-launcher'});await run({search:'?storageTestRoot=/nfs3-user'});await run({manifestRoot:'/nfs3-user'});await run({ipx:true});console.log('GLIDE3-PERSISTENT-LAUNCHER-PASS: restore gates Start/fog including pending IPX, explicit temporary fallback, fixed/test roots, rejects Glide2/manifest mismatch; doubles only');})().catch(e=>{console.error(e);process.exitCode=1;});
