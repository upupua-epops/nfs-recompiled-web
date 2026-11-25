'use strict';

const assert = require('node:assert/strict');
const { test } = require('node:test');
const { createRoomFrames } = require('./netipx17a_room_frames.cjs');

test('native options and the HOST assists value travel through the opt-in room transport', () => {
  const key = '0123456789abcdef0123456789abcdef';
  const host = {}, creator = {};
  const creatorNode = Buffer.from('020000000002', 'hex');
  const peers = new Map([[host, {id: '020000000001'}], [creator, {id: creatorNode.toString('hex')}]]);
  for (const nativeOptions of [false, true]) {
    const frames = createRoomFrames(key, () => {}, null, {nativeOptions});
    const seen = [];
    const receive = (peer, bytes) => frames.receive(peer, Buffer.from(bytes), peers,
      (target, payload) => seen.push([target, [...payload]]));
    receive(host, [0x17, 0x41, 0, ...Buffer.from(key, 'hex')]);
    const option = [0x17, 0x41, 34, 1, 1];
    const state = [0x17, 0x41, 56, 1, 1];
    receive(creator, option);
    receive(host, [...state, ...creatorNode]);
    assert.deepEqual(seen, nativeOptions
      ? [[host, [...option, ...creatorNode]], [creator, state]] : []);
  }
});

test('room requests use the sender connection identity and only the bound host can reply', () => {
  const key = '0123456789abcdef0123456789abcdef';
  const frames = createRoomFrames(key, () => {});
  const host = {}, creator = {}, guest = {};
  const peers = new Map([[host, {id: '020000000001'}], [creator, {id: '020000000002'}],
    [guest, {id: '020000000003'}]]);
  const seen = [];
  const receive = (peer, bytes) => frames.receive(peer, Buffer.from(bytes), peers,
    (destination, packet) => seen.push([destination, [...packet]]));
  const request = [0x17, 0x41, 3, 1, 1];
  assert.equal(receive(guest, [2, 0, 0, 0, 0, 2, 64, 0, 64, 0, 0, 1]), false);
  assert.equal(receive(guest, [0x17, 0x41, 0, ...Buffer.alloc(16)]), true);
  receive(creator, request);
  assert.deepEqual(seen.pop(), [creator, [0x17, 0x41, 19, 1, 0]]);
  receive(host, [0x17, 0x41, 0, ...Buffer.from(key, 'hex')]);
  receive(guest, [...request, 2, 0, 0, 0, 0, 2]);
  assert.equal(seen.length, 0);
  receive(guest, request);
  assert.deepEqual(seen.pop(), [host, [...request, 2, 0, 0, 0, 0, 3]]);
  const reply = [0x17, 0x41, 19, 1, 1];
  receive(guest, [...reply, 2, 0, 0, 0, 0, 2]);
  assert.equal(seen.length, 0);
  receive(host, [...reply, 2, 0, 0, 0, 0, 3]);
  assert.deepEqual(seen.pop(), [guest, reply]);
  const start = [0x17, 0x41, 20, 2, 5];
  receive(host, [...start, 2, 0, 0, 0, 0, 3]);
  assert.deepEqual(seen.splice(0), [[guest, start], [guest, [0x17, 0x41, 21, 0, 3]]]);
  receive(creator, request);
  assert.deepEqual(seen.pop(), [creator, [0x17, 0x41, 21, 0, 3]]);
  frames.close(host);
  receive(creator, request);
  assert.deepEqual(seen.pop(), [creator, [0x17, 0x41, 19, 1, 0]]);
});

test('on-demand Create reserves the actual sender and admits it before any guest', async () => {
  const key = '0123456789abcdef0123456789abcdef';
  const creator = {}, guest = {}, host = {};
  const peers = new Map([[creator, {id: '020000000002'}], [guest, {id: '020000000003'}]]);
  const calls = [], sent = [], finish = [];
  const frames = createRoomFrames(key, () => {}, node => {
    calls.push(node);
    return new Promise(resolve => finish.push(resolve));
  });
  const send = (client, op, id = 1, value = 0, ...rest) => frames.receive(client,
    Buffer.from([0x17, 0x41, op, id, value, ...rest]), peers,
    (target, packet) => sent.push([target, ...packet.subarray(2)]));
  send(guest, 1);
  assert.deepEqual(sent.pop(), [guest, 22, 0, 0]);
  assert.deepEqual(calls, []);
  send(creator, 5);
  send(guest, 5);
  send(guest, 5, 1, 0, ...Buffer.from('020000000002', 'hex'));
  await new Promise(setImmediate);
  assert.deepEqual(calls, ['020000000002']);
  peers.set(host, {id: '020000000004'});
  const [first, second, ...rest] = Buffer.from(key, 'hex');
  send(host, 0, first, second, ...rest);
  assert.equal(frames.allowNative(creator, host), true);
  assert.equal(frames.allowNative(host, guest), false);
  assert.equal(frames.allowNative(guest, host), false);

  send(guest, 17, 1, 2, ...Buffer.from('020000000002', 'hex'));
  assert.equal(frames.allowNative(host, guest), false);
  send(host, 17, 1, 2, ...Buffer.from('020000000002', 'hex'));
  assert.equal(frames.allowNative(host, guest), true);

  send(creator, 7, 2);
  assert.deepEqual(sent.pop(), [creator, 23, 2, 6]);
  send(host, 20, 3, 5, ...Buffer.from('020000000002', 'hex'));
  assert.deepEqual(sent.pop(), [creator, 20, 3, 5]);
  send(guest, 7, 4);
  assert.deepEqual(sent.pop(), [guest, 23, 4, 1]);
  const count = sent.length;
  send(guest, 7, 5, 0, ...Buffer.from('020000000002', 'hex'));
  assert.equal(sent.length, count);
  send(creator, 7, 6);
  assert.deepEqual(sent.pop(), [host, 7, 6, 0, ...Buffer.from('020000000002', 'hex')]);
  send(host, 23, 6, 5, ...Buffer.from('020000000002', 'hex'));
  assert.deepEqual(sent.pop(), [creator, 23, 6, 5]);

  frames.close(host);
  peers.delete(host);
  send(guest, 5);
  assert.equal(calls.length, 1);
  finish[0]();
  await new Promise(setImmediate);
  assert.deepEqual(sent.pop(), [guest, 22, 0, 0]);
  send(guest, 5);
  await new Promise(setImmediate);
  assert.deepEqual(calls, ['020000000002', '020000000003']);
  finish[1]();
});
