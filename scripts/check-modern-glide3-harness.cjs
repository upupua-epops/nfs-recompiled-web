// Only the isolated driver harness. Never invokes a game, browser or game main.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {spawnSync}=require('node:child_process');
const root=path.resolve(__dirname,'..');
const build=path.resolve(process.argv[2]||path.join(root,'build/modern-glide3-context-wasm-v1'));
const logs=path.join(root,'local/glide3-feasibility/context');fs.mkdirSync(logs,{recursive:true});
function run(mode) {
    const child=spawnSync(process.execPath,[path.join(__dirname,'run-web-probe.cjs'),path.join(build,'modern_glide3_loader.js'),'--'+mode,'--diagnostics-verbose'],
        {encoding:'utf8',timeout:55000,maxBuffer:8*1024*1024});
    assert.ifError(child.error);const output=child.stdout+child.stderr;
    fs.writeFileSync(path.join(logs,'checked-loader-'+mode+'.log'),output);
    return {code:child.status,output};
}
for(const [mode,marker] of [['modules','DRIVER-MODULES-PASS'],['abi','DRIVER-ABI-PASS'],['tls','DRIVER-TLS-PASS'],['glide-tests','DRIVER-GLIDE-STATE-PASS'],['identity-tests','DRIVER-IDENTITY-PASS'],['catalog-tests','DRIVER-CATALOG-PASS']]) {
    const result=run(mode);assert.equal(result.code,0,result.output);assert.ok(result.output.includes(marker));
    assert.ok(!result.output.includes('[glide3-missing]'));console.log('PASS isolated '+mode);
    assert.match(result.output,/\[harness-thread\] enter runtimeId=1 apiId=1 .*registeredTLS=1/);
    assert.match(result.output,/\[harness-thread\] leave runtimeId=1 .*registeredTLS=0/);
}
const unsupported=run('glide-query-missing');
assert.notEqual(unsupported.code,0);
assert.match(unsupported.output,/\[glide3-query-unavailable\] selector=0xb/);
assert.match(unsupported.output,/\[glide3-missing\] _grGet@12/);
console.log('PASS known unimplemented capability query stops explicitly; no fabricated unsupported aspect capability');
const result=run('real-init');
assert.notEqual(result.code,0,'Missing Glide3 must terminate, never return success');
assert.match(result.output,/DllMain returned=0x1, savedModule=0x20001/);
assert.match(result.output,/\[glide3-lifecycle\] init generation=1 initialized=1 callback=0x0 boards=0 backend=no-context\/not-probed; void/);
assert.match(result.output,/\[glide3-lifecycle\] error callback=0x1001880 ABI=pinned-watcom-eax-edx; void/);
assert.equal((result.output.match(/GR_NUM_BOARDS\(0x0f\).*value=0 returnedBytes=4/g)||[]).length,2);
assert.ok(!result.output.includes('[glide3-select]'),'THRASH must not select a board when count is zero');
assert.match(result.output,/\[backend-profile\].*evidence=no-context\/not-probed devices=0 operational=0 contextVerified=0/);
assert.match(result.output,/\[glide3-string\] selector=0xa1 .*value="NFS WebGL2"/);
for(const selector of ['11','c','e']) assert.match(result.output,new RegExp('selector=0x'+selector+' returnedBytes=0 outputUnchanged=1 reason=no-selected-device'));
assert.match(result.output,/\[driver-identity\] native-class=4 routing-byte=1 compatibility-byte=0 memory-policy=1/);
assert.match(result.output,/\[glide3-missing\] _grTexMaxAddress@4 parameters=I esp=0x[0-9a-f]+ args=0x0/);
assert.match(result.output,/\[translated-stack\][\s\S]*modern_glide3_thrash::sub_10018d8[\s\S]*modern_glide3_thrash::sub_1001eb0/);
assert.equal((result.output.match(/F = &win32::kernel32::GetProcAddress/g)||[]).length,56);
assert.ok(!result.output.includes('Unsupported guest instruction'));
assert.ok(!result.output.includes('ABI callback fixture'));
assert.ok(!result.output.includes('[test-provider]'));
assert.ok(!result.output.includes('evidence=controlled-test-provider'));
assert.ok(!result.output.includes('memory access out of bounds'));
assert.ok(!result.output.includes('stack overflow'));
assert.equal((result.output.match(/\[harness-thread\] enter/g)||[]).length,1);
assert.ok(!result.output.includes('F = &win32::kernel32::CreateThread'));
console.log('PASS real DLL PROCESS_ATTACH + THRASH_init: own virtual identity, zero exposed devices, coherent no-device query failures, native generic routing, fatal grTexMaxAddress(TMU0). No fixture capabilities, context, drawing, game or Safari capability claim.');
