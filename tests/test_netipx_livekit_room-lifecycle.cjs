'use strict';

const assert = require('node:assert/strict');
const { test } = require('node:test');
const { createLobbyVoice } = require('../experiments/netipx1/voice/voice.cjs');
const { createNamedRooms } = require('./netipx17d_named_rooms.cjs');

test('native retirement releases one route while simultaneous reservations remain independent', async () => {
  const sockets = Object.fromEntries(['ownerA', 'ownerB', 'hostA', 'hostB', 'observer', 'hostC']
    .map(name => [name, {}]));
  const peers = new Map(Object.entries(sockets).map(([,client], index) =>
    [client, { id: '02000000000' + (index + 1) }]));
  const node = name => Buffer.from(peers.get(sockets[name]).id, 'hex');
  const trace = [], packets = [], hosts = new Map();
  const log = event => trace.push(event);
  const output = (client, packet) => packets.push({ client, packet });
  const voice = createLobbyVoice({ key: 'fixture', secret: 'fixture', url: 'http://127.0.0.1:7910' },
    log, { async ready() {}, async remove() {} });
  await voice.refresh();
  const rooms = createNamedRooms((owner, { roomName, roomKey }) => new Promise(exit => {
    hosts.set(roomName, { owner, roomKey, exit });
  }), log, { voice });
  const ctrl = (op, id, value) => Buffer.of(0x17, 0x41, op, id, value);
  const send = (name, packet) => assert(rooms.receive(sockets[name], packet, peers, output));
  const create = (client, name) => send(client, Buffer.concat([ctrl(5, 1, 0), Buffer.from(name)]));
  const bind = (host, name) => send(host, Buffer.concat(
    [Buffer.of(0x17, 0x41, 0), Buffer.from(hosts.get(name).roomKey, 'hex')]));
  const status = (host, member, value = 2) => send(host, Buffer.concat([ctrl(17, 1, value), node(member)]));
  const game = (host, client, size, kind) => {
    const packet = Buffer.alloc(11 + size);
    node(host).copy(packet);
    packet.writeUInt16BE(0x4000, 6);
    packet.writeUInt16BE(0x4000, 8);
    packet.writeUInt32BE(kind, 11);
    if (size === 140) {
      node(host).copy(packet, 23);
      node(client).copy(packet, 59);
    }
    return packet;
  };
  try {
    create('ownerA', 'RoomA');
    create('ownerB', 'RoomB');
    await Promise.resolve();
    assert.equal(hosts.size, 2);
    assert.notEqual(hosts.get('RoomA').roomKey, hosts.get('RoomB').roomKey);
    bind('hostA', 'RoomA');
    bind('hostB', 'RoomB');
    assert(!rooms.allowNative(sockets.hostA, sockets.ownerB, game('ownerB', 'hostA', 176, 0xea646563)));
    status('hostA', 'ownerA');
    status('hostB', 'ownerB');
    assert(rooms.allowNative(sockets.hostB, sockets.observer, game('observer', 'hostB', 176, 0xea646563)));
    send('hostA', Buffer.concat([ctrl(20, 2, 5), node('ownerA')]));
    send('hostA', Buffer.concat([Buffer.of(0x17, 0x42, 16, 1, 0, 2),
      node('ownerA'), Buffer.of(0), node('observer'), Buffer.of(0)]));
    const retirement = Buffer.concat([Buffer.of(0x17, 0x42, 16, 5, 0, 1), node('ownerA'), Buffer.of(0)]);
    send('observer', retirement);
    send('hostB', retirement);
    send('hostA', retirement.subarray(0, -1));
    assert(!trace.some(row => row.event === 'room-member-retired'));
    send('hostA', retirement);
    send('hostA', retirement);
    assert.equal(trace.filter(row => row.event === 'room-member-retired').length, 1);
    assert.deepEqual(packets.at(-1), { client: sockets.ownerA, packet: ctrl(22, 0, 0) });
    assert(rooms.allowNative(sockets.hostB, sockets.ownerA, game('ownerA', 'hostB', 176, 0xea646563)));
    assert(rooms.allowNative(sockets.hostB, sockets.ownerB, game('ownerB', 'hostB', 176, 0xea646563)));
    const join = game('hostB', 'ownerA', 140, 0xea616464);
    join.writeUInt32BE(7, 15);
    rooms.beforeNative(sockets.ownerA, join, peers, output);
    const accepted = game('ownerA', 'hostB', 36, 0xea727370);
    accepted.writeUInt32BE(1, 15);
    accepted.writeUInt32BE(1, 39);
    assert(rooms.allowNative(sockets.hostB, sockets.ownerA, accepted));
    // The joining peer is a guest. Status 2 announces the native room owner.
    status('hostB', 'ownerA', 1);
    assert.equal(trace.at(-1).matched, false);
    accepted.writeUInt32BE(7, 15);
    assert(rooms.allowNative(sockets.hostB, sockets.ownerA, accepted));
    assert.equal(trace.at(-1).matched, true);
    const profile = game('hostB', 'ownerA', 106, 0xea646174);
    profile[15] = 0xfe;
    profile[16] = 96;
    profile.writeUInt32LE(3, 21);
    profile.writeUInt32LE(1, 25);
    profile.write('OwnerA', 30, 'ascii');
    rooms.beforeNative(sockets.ownerA, profile, peers, output);
    status('hostB', 'ownerA', 1);
    assert.equal(trace.at(-1).event, 'voice-member');
    assert.equal(trace.at(-1).creator, false);
    // The same browser may create again after the second room closes.
    create('ownerA', 'RoomC');
    assert.equal(trace.at(-1).reason, 'already-in-room');
    hosts.get('RoomB').exit();
    await new Promise(resolve => setImmediate(() => setImmediate(resolve)));
    create('ownerA', 'RoomC');
    await Promise.resolve();
    assert.equal(hosts.get('RoomC').owner, peers.get(sockets.ownerA).id);
  } finally {
    for (const host of hosts.values()) host.exit();
  }
});
