'use strict';

const assert = require('node:assert/strict');
const { createHmac } = require('node:crypto');
const { test } = require('node:test');
const { createLobbyVoice } = require('../experiments/netipx1/voice/voice.cjs');

async function setup(options = {}) {
  const config = { key: 'test-key', secret: 'test-secret', url: 'http://127.0.0.1:7880', ...options };
  const trace = [], removed = [];
  let up = true;
  const output = (client, packet) => trace.push({ client, ...JSON.parse(packet.subarray(2)) });
  const voice = createLobbyVoice(config, () => {}, {
    async ready() { if (!up) throw Error('SFU is unavailable'); },
    async remove(channel, identity) { removed.push({ channel, identity }); },
  });
  await voice.refresh();
  let id = 0;
  function send(client, op, ...fields) {
    id = id % 255 + 1;
    assert(voice.receive(client, Buffer.from([0x17, 0x42, op, id, ...fields]), output));
    const message = trace.at(-1);
    assert.equal(message.client, client);
    assert.equal(message.id, id);
    return message;
  }
  function claim(client) {
    const row = send(client, 1);
    assert.equal(row.state, 'token');
    const [header, body, signature] = row.token.split('.');
    assert.equal(signature, createHmac('sha256', config.secret).update(header + '.' + body).digest('base64url'));
    const value = JSON.parse(Buffer.from(body, 'base64url'));
    assert.deepEqual(value.video.canPublishSources, ['microphone']);
    assert.equal(value.video.canPublishData, false);
    return value;
  }
  function game(name = 'Hometown') {
    const [a, b, c, d] = Array.from({ length: 4 }, (_, index) => ({ index }));
    const room = { name, creator: a };
    const players = [a, b, c, d];
    const roster = players.map((client, index) => {
      const node = '02000000000' + (index + 1);
      assert(voice.member(client, room, node, output));
      return { node, role: index < 2 ? 'runner' : 'interceptor' };
    });
    return { room, a, b, c, d, roster, players };
  }
  return { voice, trace, removed, send, claim, game, output,
    outage: async () => { up = false; await voice.refresh(); } };
}

test('room-wide Off revokes voice, declines late tickets, and rotates the lobby channel', async () => {
  const { voice, trace, removed, send, claim, game, output } = await setup({ off: true });
  const { room, a, b, roster } = game();
  const oldGrants = [claim(a), claim(b)];
  assert.equal(send(b, 2, 3).result, 'locked');
  assert.equal(send(a, 2, 3).result, 'confirmed');
  assert.deepEqual(removed, oldGrants.map(grant => ({channel: grant.video.room, identity: grant.sub})));
  assert.equal(send(a, 1).state, 'off');
  assert.equal(send(b, 1).state, 'off');
  const late = {};
  assert(voice.member(late, room, '020000000005', output));
  assert.equal(trace.at(-1).state, 'off');
  assert.equal(send(late, 1).state, 'off');
  voice.leave(late);
  assert.equal(send(a, 2, 0).result, 'confirmed');
  const common = claim(a).video.room;
  assert.notEqual(common, oldGrants[0].video.room);
  assert.equal(claim(b).video.room, common);
  assert.equal(send(a, 2, 3).result, 'confirmed');
  assert(voice.startAccepted(room));
  assert(voice.raceConfirmed(room, 'pursuit', roster));
  assert.equal(send(a, 1).state, 'off');
});

test('Full is default and four roles share one channel in lobby and race', async () => {
  const { voice, trace, claim, game, send, removed } = await setup();
  const { room, a, b, roster } = game();
  assert.equal(trace.at(-1).mode, 0);
  assert.equal(trace.at(-1).editable, false);
  const lobby = claim(a);
  assert.equal(claim(b).video.room, lobby.video.room);
  assert.equal(send(b, 2, 1).result, 'locked');
  assert.equal(voice.raceConfirmed(room, 'pursuit', roster), false);
  assert(voice.startAccepted(room));
  assert(voice.raceConfirmed(room, 'pursuit', roster));
  assert.equal(removed.length, 0);
  assert.equal(trace.at(-1).phase, 'race');
  assert.equal(trace.at(-1).revision, 1);
  assert.equal(send(a, 2, 1).result, 'locked');
});

test('Team changes no lobby channel and uses only HOST roles upon Start', async () => {
  const { voice, trace, claim, game, send, removed } = await setup();
  const { room, a, b, c, d, roster } = game();
  assert.equal(send(a, 2, 1).result, 'confirmed');
  assert.equal(send(a, 2, 2).result, 'proximity-unavailable');
  assert.equal(send(b, 2, 0).result, 'locked');
  const common = claim(a).video.room;
  for (const p of [b, c, d]) assert.equal(claim(p).video.room, common);
  assert(!trace.some(x => x.phase === 'lobby' && x.revision !== 1));
  assert.equal(removed.length, 0);
  assert(voice.startAccepted(room));
  assert.equal(send(a, 1).state, 'transition');
  assert.equal(voice.raceConfirmed(room, 'pursuit', [...roster, roster[0]]), false);
  assert(voice.raceConfirmed(room, 'pursuit', roster));
  assert.equal(removed.length, 4);
  const [r1, r2, i1, i2] = [a, b, c, d].map(claim).map(x => x.video.room);
  assert.equal(r1, r2);
  assert.equal(i1, i2);
  assert.notEqual(r1, i1);
  assert.notEqual(r1, common);
  assert.notEqual(i1, common);
  // No channel mutation or revocation from a repeated Start/roster (Restart).
  assert.equal(voice.startAccepted(room), false);
  assert.equal(voice.raceConfirmed(room, 'pursuit', roster), false);
  assert.equal(removed.length, 4);
  assert(voice.racePresence(room, roster.slice(0, 3).map(x => x.node)));
  assert.equal(send(d, 1).state, 'outside');
  assert(voice.lobbyConfirmed(room, roster.slice(0, 3).map(x => x.node)));
  const lobbyAgain = claim(a).video.room;
  assert.equal(claim(c).video.room, lobbyAgain);
  assert.notEqual(lobbyAgain, common);
  assert.equal(send(d, 1).state, 'outside');
});

test('Team normal shares sound and same names never share a game channel', async () => {
  const { voice, claim, game, send } = await setup();
  const first = game('Same name'), second = game('Same name');
  const common = claim(first.a).video.room;
  assert.notEqual(claim(second.a).video.room, common);
  assert.equal(send(first.a, 2, 1).result, 'confirmed');
  assert(voice.startAccepted(first.room));
  assert(voice.raceConfirmed(first.room, 'normal', first.roster.map(x => ({ ...x, role: 'driver' }))));
  assert.equal(claim(first.b).video.room, common);
  assert.equal(claim(first.c).video.room, common);
  assert.equal(claim(first.a).video.room, common);
  assert.equal(send({}, 1).state, 'outside');
});

test('a confirmed retirement revokes only that race member and preserves the other channels', async () => {
  const { voice, trace, claim, game, send, removed } = await setup();
  const first = game('Hometown'), second = game('Hometown');
  assert.equal(send(first.a, 2, 1).result, 'confirmed');
  const node = first.roster[1].node;
  assert.equal(voice.raceRetired(first.room, node), false);
  assert(voice.startAccepted(first.room));
  assert(voice.raceConfirmed(first.room, 'pursuit', first.roster));
  const grants = first.players.map(claim);
  const otherRoom = claim(second.b);
  assert.equal(voice.raceRetired(first.room, '020000000005'), false);
  const notifications = trace.length;
  assert(voice.raceRetired(first.room, node));
  assert.deepEqual(trace.slice(notifications), [{ client: first.b, state: 'outside' }]);
  assert(voice.raceRetired(first.room, node));
  assert.deepEqual(removed, [{ channel: grants[1].video.room, identity: grants[1].sub }]);
  assert.equal(send(first.b, 1).state, 'outside');
  assert.equal(send(first.b, 2, 0).result, 'outside');
  for (const survivor of [first.a, first.c, first.d, second.b])
    assert.equal(send(survivor, 1).state, 'retry');
  assert.notEqual(otherRoom.video.room, grants[1].video.room);
});

test('SFU failure preserves lobby option and revokes the affected voice permission', async () => {
  const { game, claim, removed, trace, send, outage } = await setup();
  const { a, b } = game();
  assert.equal(send(a, 2, 1).result, 'confirmed');
  claim(b);
  await outage();
  assert.equal(removed.length, 1);
  assert(trace.some(x => x.client === b && x.state === 'unavailable' && x.mode === 1));
  assert.equal(send(b, 1).state, 'unavailable');
});
