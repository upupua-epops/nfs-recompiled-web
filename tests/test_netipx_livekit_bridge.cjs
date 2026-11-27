'use strict';

const assert = require('node:assert/strict');
const { test } = require('node:test');
const { attachNativeVoice, receiveNativeVoice } = require('../experiments/netipx1/voice/native-voice-bridge.cjs');

test('publish a single completed native roster, preserve role and reject stale fragments', () => {
  const runtime = {}, sent = [], room = {};
  attachNativeVoice(runtime, value => sent.push(value));
  runtime.beginNativeVoice(1, 1, 1, 2);
  runtime.appendNativeVoice(1, 0x02000000, 1, 1);
  runtime.appendNativeVoice(0, 0x02000000, 2, 2);
  assert.equal(sent.length, 0);
  runtime.appendNativeVoice(1, 0x02000000, 3, 2);
  assert.equal(sent.length, 1);
  runtime.beginNativeVoice(1, 1, 1, 0);
  assert.equal(sent.length, 1);
  assert(receiveNativeVoice({ raceConfirmed(r, kind, rows) {
    assert.equal(r, room);
    assert.equal(kind, 'pursuit');
    assert.deepEqual(rows, [
      { node: '020000000001', role: 'runner' },
      { node: '020000000003', role: 'interceptor' },
    ]);
    return true;
  } }, room, sent[0]));
  sent[0][19] = 0;
  assert.equal(receiveNativeVoice({}, room, sent[0]), false);
});

test('empty presence and leave are delivered only to their explicit handlers', () => {
  const runtime = {}, sent = [], room = {};
  attachNativeVoice(runtime, value => sent.push(value));
  runtime.beginNativeVoice(1, 3, 0, 0);
  runtime.beginNativeVoice(2, 4, 0, 0);
  let closed = false;
  const voice = { racePresence: (r, nodes) => r === room && nodes.length === 0,
    closeRoom: r => { closed = r === room; } };
  assert(receiveNativeVoice(voice, room, sent[0]));
  assert.equal(closed, false);
  assert(receiveNativeVoice(voice, room, sent[1]));
  assert.equal(closed, true);
});

test('a native retirement identifies exactly one player', () => {
  const runtime = {}, sent = [], room = {};
  attachNativeVoice(runtime, packet => sent.push(packet));
  runtime.beginNativeVoice(1, 5, 0, 0);
  runtime.beginNativeVoice(2, 5, 0, 1);
  runtime.appendNativeVoice(2, 0x02000000, 2, 0);
  assert.equal(receiveNativeVoice({}, room, sent[0]), false);
  assert(receiveNativeVoice({ raceRetired(received, node) {
    return received === room && node === '020000000002';
  } }, room, sent[1]));
});
