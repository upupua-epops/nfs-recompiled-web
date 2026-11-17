'use strict';
// Offline safety checks for the audit overlay, not a Ready/runtime acceptance.
const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const crypto=require('node:crypto'),Module=require('node:module');
assert(!process.env.NFS_READY_BOUNDARY_TRACE,'Run offline checks without the opt-in environment');
const loader=Module._extensions['.js'],websocket=global.WebSocket;
const {instrument,pins}=require('../experiments/net4e6a/ready_boundary_trace.cjs');
assert.equal(Module._extensions['.js'],loader);assert.equal(global.WebSocket,websocket);
const source=fs.readFileSync('build/net4d2b-harness-v3/net4d2b_race.js','utf8');
const changed=instrument(source);new vm.Script(changed);
assert.throws(()=>instrument(source+' '),assert.AssertionError);
assert.equal(crypto.createHash('sha256').update(fs.readFileSync('build/net4d2b-harness-v3/net4d2b_race.wasm')).digest('hex'),pins.wasm);
const call='getWasmTableEntry(callbackFunc)(0, eventPtr, userData)';
assert.equal(changed.split(call).length,source.split(call).length);
const noAddedNativeCalls=s=>s.match(/\b(?:getWasmTableEntry|proxyToMainThread|_malloc|_free)\([^\n;]*/g).length;
assert.equal(noAddedNativeCalls(changed),noAddedNativeCalls(source));
assert.equal(changed.split('socket.onmessage = e => {').length,2);
assert.equal(changed.split('socket.onopen = e => {').length,2);
console.log('NET-4E6A offline safety checks pass: opt-in, pins, parse, ABI call count and handler installation unchanged. No event/Ready injected.');
