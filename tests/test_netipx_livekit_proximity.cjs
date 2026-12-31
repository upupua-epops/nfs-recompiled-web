'use strict';

const assert = require('node:assert/strict');
const { test } = require('node:test');
const { createVoiceProximity } = require('../experiments/netipx1/voice/voice-proximity.cjs');
const { createVoiceRouting } = require('../experiments/netipx1/voice/voice-routing.cjs');
const { attachNativeVoice, receiveNativeVoice } = require('../experiments/netipx1/voice/native-voice-bridge.cjs');

const nodes = ['020000000001', '020000000002'];

function fixture() {
  let now = 1000, seq = 0;
  const players = nodes.map((node, i) => ({ node, identity: 'p' + i, granted: true }));
  const state = { id: 'game', mode: 2, phase: 'race', members: new Set(players),
    match: { roster: new Map(nodes.map((node, i) => [node, i ? 'interceptor' : 'runner'])), proximity: 'game-proximity' } };
  const updates = [], policies = new Map();
  const ctl = createVoiceProximity({
    now: () => now,
    log() {},
    policy(player, near) { policies.set(player.node, near); },
    api: {
      async participants(channel) {
        assert.equal(channel, 'game-proximity');
        return players.map((p, i) => ({ identity: p.identity, sid: 'session-' + i,
          tracks: [{ sid: 'track-' + i, source: 'MICROPHONE' }] }));
      },
      async subscribe(channel, identity, tracks, which) {
        updates.push({ channel, identity, tracks, which });
      },
    },
  });
  async function sample(distance, tick = 600 + seq) {
    now += 300;
    assert(ctl.accept(state, { seq: ++seq, tick, measuredAt: now, rows: [
      { node: nodes[0], xyz: [0, 0, 0] }, { node: nodes[1], xyz: [distance, 0, 0] },
    ] }));
    await ctl.maintain(state);
    return policies.get(nodes[0]);
  }
  return { ctl, state, sample, updates, policies, players, advance: ms => { now += ms; } };
}

test('applies server subscriptions, distance gain and hysteresis across roles', async () => {
  const { sample, updates } = fixture();
  assert.deepEqual(await sample(10), [['p1', 13 / 14]]);
  assert.deepEqual(updates.map(row => row.which), [true, true]);
  const [[, gain]] = await sample(34);
  assert(gain < .2);
  assert.equal(updates.length, 2);
  assert.deepEqual(await sample(36), []);
  assert.deepEqual(updates.map(row => row.which), [true, true, false, false]);
  assert.deepEqual(await sample(34), []);
  assert.equal(updates.length, 4);
  assert.equal((await sample(31)).length, 1);
  assert.deepEqual(updates.map(row => row.which), [true, true, false, false, true, true]);
});

test('retires stale positions and resets hysteresis on a new native countdown', async () => {
  const { ctl, state, sample, updates, policies, advance } = fixture();
  await sample(24, 1000);
  assert.deepEqual(await sample(34, 513), []);
  assert.deepEqual(updates.map(row => row.which), [true, true, false, false]);
  await sample(12);
  advance(1500);
  await ctl.maintain(state);
  assert.deepEqual(policies.get(nodes[0]), []);
  assert.equal(updates.at(-1).which, false);
  assert.equal(ctl.accept(state, { seq: 3, tick: 614, measuredAt: 3000, rows: [] }), false);
  assert.equal(ctl.accept(state, { seq: 4, tick: 614, measuredAt: 1000, rows: [] }), false);
});

test('Proximity uses an independent race channel and preserves a common, creator-controlled lobby', () => {
  const a = {}, b = {}, room = { creator: a };
  const routing = createVoiceRouting({ proximity: true, changed() {}, retire() {}, log() {} });
  routing.member(a, room, nodes[0], () => {});
  routing.member(b, room, nodes[1], () => {});
  const lobby = routing.player(a).channel;
  assert.equal(routing.changeMode(b, 2), 'locked');
  assert.equal(routing.changeMode(a, 2), 'confirmed');
  assert.equal(routing.player(b).channel, lobby);
  assert.equal(routing.spatialState(room), undefined);
  routing.startAccepted(room);
  routing.raceConfirmed(room, 'pursuit', nodes.map((node, i) => ({ node, role: i ? 'interceptor' : 'runner' })));
  const race = routing.player(a).channel;
  assert.notEqual(race, lobby);
  assert.equal(routing.player(b).channel, race);
  assert.equal(routing.changeMode(a, 0), 'locked');
  assert(routing.spatialState(room));
  routing.lobbyConfirmed(room, nodes);
  assert.equal(routing.spatialState(room), undefined);
  assert.equal(routing.player(a).channel, routing.player(b).channel);
});

test('native bridge publishes complete finite snapshots with ordered batches', () => {
  const runtime = {}, packets = [], room = {};
  attachNativeVoice(runtime, packet => packets.push(packet));
  runtime.beginVoicePositions(1, 513, 1000, 2);
  runtime.appendVoicePosition(1, 0x02000000, 1, 6, 13, 24);
  runtime.beginVoicePositions(2, 533, 1310, 1);
  runtime.appendVoicePosition(1, 0x02000000, 1, 6, 13, 24);
  runtime.appendVoicePosition(2, 0x02000000, 2, 6, 13, 24);
  assert.equal(packets.length, 1);
  assert(receiveNativeVoice({ racePositions(actual, sample) {
    assert.equal(actual, room);
    assert.deepEqual(sample, { seq: 2, tick: 533, measuredAt: 1310, rows: [{ node: nodes[1], xyz: [6, 13, 24] }] });
    return true;
  }}, room, packets[0]));
  assert.equal(receiveNativeVoice({}, room, packets[0].subarray(0, 25)), false);
  packets[0].writeFloatBE(Infinity, 26);
  assert.equal(receiveNativeVoice({}, room, packets[0]), false);
});

test('Conversion moves both directions of Team voice on a ticket and restores roles on Restart', async () => {
  const a = {}, b = {}, room = { creator: a };
  const routing = createVoiceRouting({ changed() {}, retire() {}, log() {} });
  const players = [a, b].map((client, i) => {
    assert(routing.member(client, room, nodes[i], () => {}));
    return routing.player(client);
  });
  assert.equal(routing.changeMode(a, 1), 'confirmed');
  routing.startAccepted(room);
  const initial = [{ node: nodes[0], role: 'interceptor' }, { node: nodes[1], role: 'runner' }];
  assert(routing.raceConfirmed(room, 'conversion', initial));
  const channel = players[0].channel;
  assert.equal(players[1].channel, channel);
  const grants = players.map((player, i) => {
    player.granted = true;
    return { identity: player.identity, sid: 'session-' + i, tracks: [{ sid: 'track-' + i, source: 2 }] };
  });
  const revisions = players.map(player => player.revision);
  const subscriptions = [], edges = new Map();
  const ctl = createVoiceProximity({
    api: {
      async participants(name) { assert.equal(name, channel); return grants; },
      async subscribe(name, identity, tracks, enabled) {
        assert.equal(name, channel);
        subscriptions.push({ identity, tracks, enabled });
      },
    },
    log() {},
    policy(player, peers) { edges.set(player.identity, peers); },
  });
  const runtime = {}, packets = [];
  attachNativeVoice(runtime, packet => packets.push(packet));
  let seq = 0;
  async function fromHost(kind, roles) {
    runtime.beginNativeVoice(++seq, 6, kind, roles.length);
    roles.forEach((role, i) => runtime.appendNativeVoice(seq, 0x02000000, i + 1, role));
    let state;
    const received = receiveNativeVoice({
      raceRoles(r, list) { state = routing.raceRoles(r, list); return Boolean(state); },
    }, room, packets.shift());
    assert(received);
    const applying = ctl.maintain(state, true);
    assert.deepEqual(players.map(player => player.channel), [channel, channel]);
    assert.deepEqual(players.map(player => player.revision), revisions);
    assert.deepEqual(players.map(player => player.identity), grants.map(grant => grant.identity));
    return applying;
  }
  await fromHost(2, [2, 1]);
  for (const player of players) assert.deepEqual(edges.get(player.identity), []);
  assert.deepEqual(subscriptions.map(update => update.enabled), [false, false]);
  await fromHost(2, [2, 2]);
  for (const [i, player] of players.entries()) assert.deepEqual(edges.get(player.identity), [[grants[1-i].identity, 1]]);
  assert.deepEqual(subscriptions.slice(2).map(update => update.enabled), [true, true]);
  await fromHost(2, [2, 1]);
  for (const player of players) assert.deepEqual(edges.get(player.identity), []);
  assert.deepEqual(subscriptions.slice(4).map(update => update.enabled), [false, false]);
});
