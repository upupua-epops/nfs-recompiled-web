// Exercise the generated launcher's build mismatch guard, not browser graphics.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const build = path.resolve(process.argv[2] || path.join(__dirname, '../build/web-modern-debug'));
const id = JSON.parse(fs.readFileSync(path.join(build, 'build-info.json'), 'utf8')).id;
const html = fs.readFileSync(path.join(build, 'nfs3hp.html'), 'utf8');
const scripts = [...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(match => match[1]);
assert.equal(scripts.length, 2);

async function load(serverID, wasmID, deferRestore = false, fogLevel='original') {
    const elements = {};
    const added = [];
    const element = name => elements[name] ||= {
        value: '', textContent: '', disabled: true,
        handlers:{},addEventListener(name,callback) {this.handlers[name]=callback;}, focus() {}, setAttribute() {},
        content: {querySelector: () => ({getAttribute: () => 'nfs3hp.js'})}
    };
    const context = vm.createContext({
        URL, Date, performance: {now: () => 0},
        setInterval: () => 0,
        location: new URL('http://127.0.0.1:8001/nfs3hp.html'),
        navigator: {userAgent: 'launcher guard test'},
        window: {crossOriginIsolated: true, addEventListener() {}},
        document: {
            baseURI: 'http://127.0.0.1:8001/nfs3hp.html',
            getElementById: element, createElement: () => ({}),
            body: {appendChild: script => added.push(script.src)}
        },
        fetch: async () => ({
            ok: true, headers: {get: () => serverID}, json: async () => ({id: serverID})
        })
    });
    for (const source of scripts) vm.runInContext(source, context);
    await new Promise(setImmediate);
    let finishRestore, initialize;
    const fogApplications=[];let storageReady=!deferRestore;
    if (added.length) {
        // Storage itself is exercised with real IndexedDB/IDBFS in Safari's
        // isolated probe. Here inject a gate to test launcher ordering only.
        context.createNfsUserStorage = () => ({
            initialize: () => deferRestore ? new Promise(resolve => {finishRestore=value=>{storageReady=value;resolve(value);};}) : Promise.resolve(true),
            canStart: () => storageReady, markStarted() {},
            info:()=>({state:storageReady?'ready':'restoring',fogLevel,committedFogLevel:null,preferencePending:false})
        });
        context.Module._nfs_web_set_fog_level=value=>{fogApplications.push(value);return 1;};
        context.Module.FS = {stat() {}};
        context.Module._nfs_web_build_id = () => 1;
        context.Module.UTF8ToString = () => wasmID;
        initialize = context.Module.onRuntimeInitialized();
        if (!deferRestore) await initialize;
    }
    return {elements, added, context,fogApplications, restore: async () => {finishRestore(true);await initialize;}};
}

(async () => {
    const current = await load(id, id);
    assert.equal(new URL(current.added[0]).searchParams.get('build'), id);
    assert.equal(current.elements.start.disabled, false);
    assert.deepEqual(current.fogApplications,[1],'Original applied before enabling Start');
    if(html.includes('_nfs_web_arm_wall_capture')) {
        let requests=0;current.context.Module._nfs_web_arm_wall_capture=()=>++requests;
        current.context.document.getElementById('phase').value='intro';current.elements.mark.handlers.click();assert.equal(requests,0);
        current.elements.phase.value='race';current.elements.mark.handlers.click();assert.equal(requests,1);
        current.elements.mark.handlers.click();assert.equal(requests,2);
        console.log('PASS: only explicit race markers request bounded wall capture; no automatic game control.');
    }
    const savedOff=await load(id,id,false,'off');assert.deepEqual(savedOff.fogApplications,[0]);
    const restoring = await load(id,id,true);
    assert.equal(restoring.elements.start.disabled,true,'Start remains disabled while restore is pending');
    assert.deepEqual(restoring.fogApplications,[]);
    await restoring.restore();
    assert.equal(restoring.elements.start.disabled,false);
    assert.deepEqual(restoring.fogApplications,[1]);
    // The known, successful SDK stub warning may be aggregated; arbitrary
    // errors and a real mprotect failure must remain complete and visible.
    const warning = 'warning: unsupported syscall: __syscall_mprotect';
    for (let i=0;i<3;i++) current.context.Module.printErr(warning);
    current.context.Module.printErr('Unexpected renderer failure: FULL ORIGINAL MESSAGE');
    current.context.Module.printErr('mprotect failed: return=-1 address=0x1234 size=4096');
    const recorded=vm.runInContext('logLines.join("\\n")',current.context);
    assert.equal(recorded.split(warning).length-1,1);
    assert.ok(recorded.includes('FULL ORIGINAL MESSAGE'));
    assert.ok(recorded.includes('mprotect failed: return=-1 address=0x1234 size=4096'));
    current.context.Module.print('[perf] {"histogram":"FULL_HISTOGRAM_PAYLOAD"}');
    vm.runInContext('refreshLog()',current.context);
    assert.ok(current.elements.log.value.includes('FULL ORIGINAL MESSAGE'));
    assert.ok(!current.elements.log.value.includes('FULL_HISTOGRAM_PAYLOAD'));
    assert.ok(vm.runInContext('logLines.join("\\n")',current.context).includes('FULL_HISTOGRAM_PAYLOAD'));
    current.context.Module._nfs_web_perf_snapshot=()=>2;
    current.context.Module.UTF8ToString=()=>JSON.stringify({counters:{softwareFrames:0,glideFrames:0}});
    const sample=vm.runInContext('perf.collect()',current.context);
    assert.equal(sample.browser.mprotectWarnings,3);
    const staleServer = await load('older-server', id);
    assert.equal(staleServer.added.length, 0);
    assert.equal(staleServer.elements.start.disabled, true);
    const staleWasm = await load(id, 'older-wasm');
    assert.equal(staleWasm.elements.start.disabled, true);
    assert.ok(staleWasm.elements.status.textContent.includes('mismatch'));
    console.log('PASS: current build loads; stale server and stale WASM cannot start; script URL includes build ID.');
    console.log('PASS: known warning aggregation retains occurrence counts; unexpected errors and failed syscalls remain complete.');
    console.log('This checks launcher logic in a simulated DOM, not a browser or WebGL.');
})().catch(error => { console.error(error); process.exitCode = 1; });
