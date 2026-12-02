'use strict';
// Readiness and vacancy checks from the pinned named-host probe.
// Uses the isolated relay that the service supervisor has already started.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');

const [port, log, evidence] = process.argv.slice(2);
assert(/^\d+$/.test(port) && Number(port) >= 1024 && Number(port) <= 65535);
const room = 'StableCheck';
const socket = new WebSocket('ws://127.0.0.1:' + port + '/netipx1/ipx17b');
socket.binaryType = 'arraybuffer';
const inbox = [];
socket.addEventListener('message', e => inbox.push(Buffer.from(e.data)));

async function until(check, label, ms = 14000) {
  const deadline = performance.now() + ms;
  while (performance.now() < deadline) {
    const value = check();
    if (value) return value;
    await delay(75);
  }
  throw Error('Missing witness: ' + label);
}
function send(dst, port, data) {
  const prefix = Buffer.alloc(11);
  dst.copy(prefix);
  prefix.writeUInt16BE(0x4000, 6);
  prefix.writeUInt16BE(port, 8);
  socket.send(Buffer.concat([prefix, data]));
}

(async () => {
  try {
    const creator = await until(() => inbox[0]?.length === 6 && inbox[0], 'assigned IPX node');
    socket.send(Buffer.concat([Buffer.from([0x17, 0x41, 5, 1, 0]), Buffer.from(room)]));
    const ready = await until(() => inbox.find(p => p.length === 11 && p[0] === 0x17 && p[2] === 24), 'HOST identity');
    const host = ready.subarray(5);
    assert(!host.equals(creator));
    const response = (tag, size) => inbox.find(p => p.length === 11 + size &&
      p.subarray(0, 6).equals(host) && p.readUInt32BE(11) === tag);
    const offer = await until(() => {
      send(Buffer.alloc(6, 0xff), 0x0452, Buffer.from('000108be', 'hex'));
      return response(0x000208be, 66);
    }, 'native SAP');
    send(host, 0x4000, Buffer.concat([Buffer.from('ea737276', 'hex'), offer.subarray(15, 57), Buffer.alloc(1)]));
    const descriptor = await until(() => response(0xea646563, 176), 'native EA descriptor');
    assert(descriptor.includes(Buffer.from(room + '\0')));
    socket.close();
    await until(() => fs.readFileSync(log, 'utf8').includes('"event":"room-host-exit","status":0,"signal":null'),
      'autonomous vacancy exit', 35000);
    const line = fs.readFileSync(path.join(evidence, 'host-1.log'), 'utf8');
    assert(line.includes('slotFree=1') && line.includes('nativeBefore=0 requested=1'));
    assert(line.includes('closed nativeSession=0 nativeConnections=0'));
    console.log(JSON.stringify({ room, nativeDescriptor: descriptor.length - 11, creator: creator.toString('hex'),
      host: host.toString('hex'), nativeSession: 0, nativeConnections: 0, exitCode: 0, startSent: false }));
  } finally {
    socket.close();
  }
})().catch(error => { console.error(error); process.exitCode = 1; });
