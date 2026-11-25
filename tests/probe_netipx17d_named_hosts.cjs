'use strict';

const assert = require('node:assert/strict');
const { spawn } = require('node:child_process');
const { once } = require('node:events');
const { closeSync, mkdirSync, openSync, readFileSync } = require('node:fs');
const path = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');

const root = path.resolve(__dirname, '..');
const evidence = path.resolve(process.argv[2]);
const client = path.join(root, 'build', process.env.NET_IPX_18A_CLIENT || 'ipx17b-client-storage9-room');
const port = 8067;
mkdirSync(evidence, { mode: 0o700 });
const log = path.join(evidence, 'relay.log');
const fd = openSync(log, 'wx');
const relay = spawn(process.execPath, ['tests/netipx8d_preview.cjs', 'control'], {
  cwd: root, stdio: ['ignore', fd, fd], env: {
    ...process.env, NFS_IPX_TEST_PORT: String(port), NFS_IPX_TEST_CAPACITY: '17', NFS_IPX_TEST_ALLOW_NODE: '1',
    NFS_IPX_TEST_ARTIFACTS: client, NFS_IPX_TEST_ID: readFileSync(path.join(client, 'web-build-id.txt'), 'utf8').trim(),
    NET_IPX_NAMED_ROOMS: '1',
    ...(process.env.NET_IPX_18A_HOST ?
      {NET_IPX_17D_LEGACY_ROOM_ROSTER: '1', NET_IPX_17A_START_HOT_PURSUIT: '1'} : {}),
    NET_IPX_ROOM_HOST: process.env.NET_IPX_18A_HOST || 'ipx17b-host-trace-named1',
    NET_IPX_ROOM_EVIDENCE: evidence,
  },
});
closeSync(fd);
const relayExit = once(relay, 'close');
const sockets = [];

const read = () => readFileSync(log, 'utf8');
async function until(predicate, label, limit = 14000) {
  const deadline = performance.now() + limit;
  while (performance.now() < deadline && relay.exitCode === null) {
    const observed = predicate();
    if (observed) return observed;
    await delay(75);
  }
  throw Error('Missing witness: ' + label);
}

async function connect(roomName) {
  const socket = new WebSocket(`ws://127.0.0.1:${port}/netipx1/ipx17b`);
  sockets.push(socket);
  socket.binaryType = 'arraybuffer';
  const inbox = [];
  socket.addEventListener('message', event => inbox.push(Buffer.from(event.data)));
  const creator = await until(() => inbox[0]?.length === 6 && inbox[0], 'assigned IPX node');
  return { socket, inbox, creator, roomName };
}

function send(client, dst, port, bytes) {
  const prefix = Buffer.alloc(11);
  dst.copy(prefix);
  prefix.writeUInt16BE(0x4000, 6);
  prefix.writeUInt16BE(port, 8);
  client.socket.send(Buffer.concat([prefix, bytes]));
}

async function discoverRoom(client) {
  const fromHost = (prefix, length) => client.inbox.find(packet => packet.length === 11 + length &&
    packet.subarray(0, 6).equals(client.host) && packet.readUInt32BE(11) === prefix);
  let offer;
  await until(() => {
    send(client, Buffer.alloc(6, 0xff), 0x0452, Buffer.from('000108be', 'hex'));
    offer = fromHost(0x000208be, 66);
    return offer;
  }, client.roomName + ' native SAP');
  const service = offer.subarray(15, 57);
  send(client, client.host, 0x4000, Buffer.concat([Buffer.from('ea737276', 'hex'), service, Buffer.alloc(1)]));
  const descriptor = await until(() => fromHost(0xea646563, 176), client.roomName + ' native descriptor');
  assert(descriptor.includes(Buffer.from(client.roomName + '\0')));
  return { room: client.roomName, nativeDescriptorBytes: 176,
    creator: client.creator.toString('hex'), nativeHost: client.host.toString('hex') };
}

(async () => {
  try {
    await until(() => read().includes('"event":"listen"'), 'loopback relay');
    const clients = await Promise.all(['Hometown A', 'Country B'].map(connect));
    for (const c of clients)
      c.socket.send(Buffer.concat([Buffer.from([0x17, 0x41, 5, 1, 0]), Buffer.from(c.roomName)]));
    await Promise.all(clients.map(async c => {
      const ready = await until(() => c.inbox.find(p => p.length === 11 && p[0] === 0x17 && p[2] === 24),
        c.roomName + ' dedicated HOST identity');
      c.host = ready.subarray(5);
    }));
    assert(!clients[0].host.equals(clients[1].host));
    const observed = await Promise.all(clients.map(discoverRoom));
    await until(() => read().split('"event":"room-host-exit","status":0,"signal":null').length === 3,
      'both native HOSTs exit autonomously after initial vacancy', 37000);
    for (let i = 0; i < clients.length; i++) {
      const host = readFileSync(path.join(evidence, `host-${i + 1}.log`), 'utf8');
      assert(host.includes('slotFree=1') && host.includes('nativeBefore=0 requested=1'));
      assert(host.includes('closed nativeSession=0 nativeConnections=0'));
    }
    console.log(JSON.stringify({ rooms: observed, autonomousVacancyClosures: 2 }, null, 2));
  } finally {
    for (const socket of sockets) socket.close();
    if (relay.exitCode === null) relay.kill('SIGTERM');
    await relayExit;
  }
})().catch(error => { console.error(error); process.exitCode = 1; });
