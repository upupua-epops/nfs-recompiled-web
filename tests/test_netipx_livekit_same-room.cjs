'use strict';

const assert = require('node:assert/strict');
const { test } = require('node:test');

const { createLobbyVoice } = require('../experiments/netipx1/voice/voice.cjs');
const { createNamedRooms } = require('./netipx17d_named_rooms.cjs');

test('only an accepted HOST lobby phase resumes controls in the retained room', async () => {
  const creator = {}, host = {};
  const ownerNode = '020000000001', otherNode = '020000000003';
  const peers = new Map([[creator, { id: ownerNode }], [host, { id: '020000000002' }]]);
  const events = [], delivered = [];
  const log = row => events.push(row);
  const output = (destination, packet) => delivered.push({ destination, packet });
  const voice = createLobbyVoice({ key: 'fixture', secret: 'fixture-secret', url: 'http://127.0.0.1:7890' },
    log, { async ready() {}, async remove() {} });
  await voice.refresh();
  let hostKey, finishHost;
  const stopped = new Promise(resolve => { finishHost = resolve; });
  const rooms = createNamedRooms((owner, { roomKey }) => {
    assert.equal(owner, ownerNode);
    hostKey = roomKey;
    return stopped;
  }, log, { voice });
  const send = (client, packet) => assert(rooms.receive(client, packet, peers, output));
  const control = (op, id, value) => Buffer.of(0x17, 0x41, op, id, value);
  const reply = (op, id, value) => Buffer.concat([control(op, id, value), Buffer.from(ownerNode, 'hex')]);
  const phase = (state, kind, first, second) => Buffer.concat([
    Buffer.of(0x17, 0x42, 16, state, kind, 2),
    Buffer.from(ownerNode, 'hex'), Buffer.of(first),
    Buffer.from(otherNode, 'hex'), Buffer.of(second),
  ]);
  const lobby = phase(2, 0, 0, 0);
  const eventCount = name => events.filter(row => row.event === name).length;

  try {
    send(creator, Buffer.concat([control(5, 1, 0), Buffer.from('Room')]));
    await Promise.resolve();
    send(host, Buffer.concat([Buffer.of(0x17, 0x41, 0), Buffer.from(hostKey, 'hex')]));
    send(host, reply(17, 1, 2));
    send(host, lobby);
    assert.equal(eventCount('room-controls-resumed'), 0);

    send(creator, control(4, 2, 0));
    send(host, reply(20, 2, 5));
    send(host, phase(1, 1, 1, 2));
    send(creator, lobby);
    send(host, lobby.subarray(0, -1));
    assert.equal(eventCount('room-controls-resumed'), 0);
    send(creator, control(4, 3, 0));
    assert.deepEqual(delivered.at(-1), { destination: creator, packet: control(21, 0, 3) });

    send(host, lobby);
    send(host, lobby);
    assert.equal(eventCount('voice-return-lobby'), 1);
    assert.equal(eventCount('room-controls-resumed'), 1);
    assert.deepEqual(delivered.at(-1), { destination: creator, packet: control(22, 0, 2) });
    send(creator, control(4, 4, 0));
    assert.deepEqual(delivered.at(-1), { destination: host, packet: reply(4, 4, 0) });
  } finally {
    finishHost();
  }
});

{
  const { createRoomFrames } = require('./netipx17a_room_frames.cjs');

  test('Return to lobby is separate from End and Restart and requires the reserved creator', () => {
    const token = '0'.repeat(32);
    const creator = {}, guest = {}, host = {};
    const owner = '020000000001';
    const peers = new Map([[creator, { id: owner }], [guest, { id: '020000000003' }],
      [host, { id: '020000000002' }]]);
    const rows = [];
    const output = (destination, packet) => rows.push({ destination, packet });
    const controls = createRoomFrames(token, () => {}, () => new Promise(() => {}), { roomRestart: true });
    const control = (op, id, value) => Buffer.of(0x17, 0x41, op, id, value);
    const reply = (op, id, value) => Buffer.concat([control(op, id, value), Buffer.from(owner, 'hex')]);
    const send = (client, packet) => assert(controls.receive(client, packet, peers, output));
    send(creator, control(5, 1, 0));
    send(host, Buffer.concat([Buffer.of(0x17, 0x41, 0), Buffer.from(token, 'hex')]));
    send(creator, control(10, 2, 0));
    assert.deepEqual(rows.at(-1), { destination: creator, packet: control(26, 2, 6) });

    send(host, reply(20, 3, 5));
    send(guest, control(10, 4, 0));
    assert.deepEqual(rows.at(-1), { destination: guest, packet: control(26, 4, 1) });
    for (const op of [7, 8, 10]) {
      send(creator, control(op, op, 0));
      assert.deepEqual(rows.at(-1), { destination: host, packet: reply(op, op, 0) });
      send(host, reply(op + 16, op, 5));
      assert.deepEqual(rows.at(-1), { destination: creator, packet: control(op + 16, op, 5) });
    }
    controls.returnToLobby(peers, output);
    send(creator, control(4, 11, 0));
    assert.deepEqual(rows.at(-1), { destination: host, packet: reply(4, 11, 0) });
  });
}
