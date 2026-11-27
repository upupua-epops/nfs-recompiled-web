'use strict';

const assert = require('node:assert/strict');
const { test } = require('node:test');
const { createNamedRooms } = require('./netipx17d_named_rooms.cjs');

const control = (op, id, value, suffix = []) => Buffer.from([0x17, 0x41, op, id, value, ...suffix]);
const node = value => Buffer.from(value, 'hex');

function datagram(length, kind, destination, sourcePort = 0x4000, destPort = 0x4000) {
  const bytes = Buffer.alloc(11 + length);
  node(destination).copy(bytes);
  bytes.writeUInt16BE(sourcePort, 6);
  bytes.writeUInt16BE(destPort, 8);
  bytes.writeUInt32BE(kind, 11);
  return bytes;
}

test('named HOSTs isolate join, admin and lifecycle while exposing native discovery', async () => {
  const sockets = ['creatorA', 'creatorB', 'guestA', 'guestB', 'hostA', 'hostB'];
  const peers = new Map(sockets.map((socket, index) => [socket, {id: `02000000000${index + 1}`}]));
  const id = socket => peers.get(socket).id;
  const launches = [], sends = [];
  const router = createNamedRooms((owner, settings) => new Promise(resolve => {
    launches.push({owner, settings, resolve});
  }), () => {});
  const receive = (socket, frame) => router.receive(socket, frame, peers, (client, bytes) => sends.push([client, bytes]));
  const bind = (socket, launch) => receive(socket,
    Buffer.from([0x17, 0x41, 0, ...node(launch.settings.roomKey)]));
  const flush = async () => new Promise(setImmediate);

  receive('creatorA', control(1, 1, 0));
  assert.deepEqual(launches, []);
  receive('creatorA', control(5, 1, 0, Buffer.from('Hometown A')));
  receive('creatorB', control(5, 1, 0, Buffer.from('Country B')));
  receive('guestA', control(5, 2, 0, Buffer.from('hometown a')));
  receive('guestB', control(5, 3, 0, Buffer.from('invalid!')));
  await flush();
  assert.deepEqual(launches.map(x => [x.owner, x.settings.roomName]),
    [[id('creatorA'), 'Hometown A'], [id('creatorB'), 'Country B']]);
  assert.notEqual(launches[0].settings.roomKey, launches[1].settings.roomKey);
  assert(sends.some(([to, payload]) => to === 'guestA' && payload.equals(control(25, 2, 2))));
  assert(sends.some(([to, payload]) => to === 'guestB' && payload.equals(control(25, 3, 1))));
  bind('hostA', launches[0]);
  bind('hostB', launches[1]);
  assert(sends.some(([to, payload]) => to === 'creatorA' && payload.equals(control(24, 0, 0, node(id('hostA'))))));

  const sap = datagram(4, 0x000108be, 'ffffffffffff', 0x4000, 0x0452);
  assert(!router.allowNative('guestA', 'hostA', sap));
  receive('hostA', control(17, 7, 2, node(id('creatorA'))));
  receive('hostB', control(17, 7, 2, node(id('creatorB'))));
  assert(router.allowNative('guestA', 'hostA', sap));
  assert(router.allowNative('guestA', 'hostB', sap));
  assert(!router.allowNative('hostA', 'creatorB', sap));

  for (const [guest, chosen] of [['guestA', 'hostA'], ['guestB', 'hostB']]) {
    const join = datagram(140, 0xea616464, id(chosen));
    node(id(chosen)).copy(join, 23);
    node(id(guest)).copy(join, 59);
    router.beforeNative(guest, join, peers);
    assert(router.allowNative(guest, chosen, join));
    const accepted = datagram(36, 0xea727370, id(guest));
    accepted.writeUInt32BE(1, 15);
    accepted.writeUInt32BE(1, 39);
    assert(router.allowNative(chosen, guest, accepted));
  }
  const race = datagram(16, 0xea646174, id('hostA'));
  assert(router.allowNative('guestA', 'hostA', race));
  assert(!router.allowNative('guestA', 'hostB', race));
  assert(!router.allowNative('hostB', 'guestA', race));
  receive('creatorA', control(3, 4, 1));
  assert.deepEqual(sends.at(-1), ['hostA', control(3, 4, 1, node(id('creatorA')))]);
  receive('creatorB', control(2, 5, 3));
  assert.deepEqual(sends.at(-1), ['hostB', control(2, 5, 3, node(id('creatorB')))]);
  receive('hostA', control(20, 6, 5, node(id('creatorA'))));
  receive('guestA', control(7, 7, 0));
  assert.deepEqual(sends.at(-1), ['guestA', control(23, 7, 1)]);
  receive('creatorA', control(7, 8, 0));
  assert.deepEqual(sends.at(-1), ['hostA', control(7, 8, 0, node(id('creatorA')))]);

  router.close('hostA');
  launches[0].resolve();
  await flush();
  await flush();
  assert(sends.some(([socket, packet]) => socket === 'guestA' && packet.equals(control(22, 0, 0))));
  assert(router.allowNative('guestB', 'hostB', race));
  receive('creatorA', control(5, 9, 0, Buffer.from('Second A')));
  await flush();
  assert.equal(launches.at(-1).settings.roomName, 'Second A');
  launches.forEach(entry => entry.resolve());
});

test('Traffic stays room-local and is delivered before Start can reach the HOST', async () => {
  const peers = new Map(['creator', 'guest', 'host', 'other'].map((socket, index) =>
    [socket, {id: `02000000000${index + 1}`} ]));
  const identity = socket => node(peers.get(socket).id);
  const sends = [];
  const output = (socket, bytes) => sends.push([socket, bytes]);
  let settings, finish;
  const router = createNamedRooms((owner, room) => new Promise(resolve => {
    settings = room;
    finish = resolve;
  }), () => {}, {nativeOptions: true, lobbyTraffic: true, roomRestart: true});
  const receive = (socket, frame) => router.receive(socket, frame, peers, output);
  const create = name => receive('creator', control(5, 1, 0, Buffer.from(name)));
  const bind = () => receive('host', Buffer.from([0x17, 0x41, 0, ...node(settings.roomKey)]));
  const flush = () => new Promise(setImmediate);

  create('Hometown');
  await flush();
  bind();
  assert(sends.some(([to, frame]) => to === 'creator' && frame.equals(control(58, 0, 0))));
  receive('host', control(17, 1, 2, identity('creator')));
  receive('creator', control(41, 2, 4));
  assert.deepEqual(sends.at(-1), ['host', control(41, 2, 4, identity('creator'))]);
  receive('creator', control(4, 3, 0));
  assert.deepEqual(sends.at(-1), ['creator', control(20, 3, 2)]);
  receive('host', control(57, 2, 0x84, identity('creator')));
  assert.deepEqual(sends.slice(-2), [['creator', control(58, 0, 4)], ['creator', control(57, 2, 0x84)]]);

  const join = datagram(140, 0xea616464, peers.get('host').id);
  identity('host').copy(join, 23);
  identity('guest').copy(join, 59);
  router.beforeNative('guest', join, peers, output);
  assert.deepEqual(sends.at(-1), ['guest', control(58, 0, 4)]);
  receive('guest', control(41, 3, 1));
  assert.deepEqual(sends.at(-1), ['host', control(41, 3, 1, identity('guest'))]);
  receive('host', control(57, 3, 1, identity('guest')));
  assert.deepEqual(sends.at(-1), ['guest', control(57, 3, 1)]);
  receive('creator', control(4, 4, 0));
  assert.deepEqual(sends.at(-1), ['host', control(4, 4, 0, identity('creator'))]);
  receive('host', control(20, 4, 5, identity('creator')));
  receive('guest', control(8, 5, 0));
  assert.deepEqual(sends.at(-1), ['guest', control(24, 5, 1)]);
  receive('creator', control(8, 6, 0));
  assert.deepEqual(sends.at(-1), ['host', control(8, 6, 0, identity('creator'))]);
  receive('host', control(24, 6, 5, identity('creator')));
  assert.deepEqual(sends.at(-1), ['creator', control(24, 6, 5)]);
  receive('creator', control(7, 7, 0));
  assert.deepEqual(sends.at(-1), ['host', control(7, 7, 0, identity('creator'))]);
  receive('creator', control(41, 5, 2));
  assert.deepEqual(sends.at(-1), ['creator', control(21, 0, 3)]);
  assert(!sends.some(([to, frame]) => to === 'other' && frame[2] === 58));

  router.close('host');
  finish();
  await flush();
  await flush();
  const start = sends.length;
  create('Recreated');
  await flush();
  bind();
  assert(sends.slice(start).some(([to, frame]) => to === 'creator' && frame.equals(control(58, 0, 0))));
  finish();
});
