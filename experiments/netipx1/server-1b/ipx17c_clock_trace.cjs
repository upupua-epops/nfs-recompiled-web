'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { performance } = require('node:perf_hooks');

function clockAnchor() {
    const before = Number(process.hrtime.bigint()) / 1e6;
    const at = performance.timeOrigin + performance.now();
    const after = Number(process.hrtime.bigint()) / 1e6;
    return { epochMs: at, hrtimeMs: (before + after) / 2, bracketMs: after - before };
}

function open(runtime, directory) {
    assert.equal(typeof runtime._nfs_ipx17c_trace_count, 'function', '17C trace build required');
    const channels = ['scheduler', 'guest', 'queued', 'ws-send'].map(name => fs.openSync(path.join(directory, name + '.bin'), 'wx'));
    const seen = [0, 0, 0];
    const stride = 24;
    const wire = Buffer.alloc(2048 * stride);
    let queued = 0;
    let omitted = 0;
    let reportedOmitted = 0;
    fs.writeFileSync(path.join(directory, 'host-clock-anchor.json'),
        JSON.stringify({...clockAnchor(), wsBoundary: 'before'}) + '\n', {flag: 'wx'});

    setInterval(() => {
        for (let stream = 0; stream < seen.length; ++stream) {
            const count = runtime._nfs_ipx17c_trace_count(stream);
            const first = runtime._nfs_ipx17c_trace_data(stream) + seen[stream] * 32;
            if (seen[stream] !== count) {
                const bytes = Buffer.from(runtime.HEAPU8.subarray(first, first + (count - seen[stream]) * 32));
                fs.writeSync(channels[stream], bytes);
                seen[stream] = count;
            }
        }
        if (queued) {
            fs.writeSync(channels[3], wire.subarray(0, queued * stride));
            queued = 0;
        }
        const drops = omitted + seen.reduce((count, _, stream) => count + runtime._nfs_ipx17c_trace_omitted(stream), 0);
        if (drops !== reportedOmitted) {
            console.log('[ipx17c-trace-drops]', drops);
            reportedOmitted = drops;
        }
    }, 500).unref();

    return (bytes) => {
        const size = bytes.length - 11;
        if (size < 43 || size > 75 || (size - 43) % 4 ||
            bytes[11] !== 0xea || bytes[12] !== 0x64 ||
            bytes[13] !== 0x61 || bytes[14] !== 0x74 ||
            bytes[15] !== 0xfe || bytes[16] !== size - 10 || bytes[21] !== 6)
            return;
        if (queued === 2048) {
            ++omitted;
            return;
        }
        const at = performance.timeOrigin + performance.now();
        const start = queued++ * stride;
        const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
        let hash = 2166136261;
        for (let i = 11; i < bytes.length; ++i)
            hash = Math.imul(hash ^ bytes[i], 16777619);
        wire.writeDoubleLE(at, start);
        wire.writeUInt32LE(view.getUint32(17), start + 8);
        wire.writeUInt32LE(hash >>> 0, start + 12);
        wire.writeUInt32LE(view.getUint32(2), start + 16);
        wire.writeUInt32LE(size, start + 20);
    };
}

module.exports = { open, clockAnchor };
