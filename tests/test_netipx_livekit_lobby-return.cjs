'use strict';

// Exercise the exact packaged client and routing modules at the voice boundary.
// The DOM and SDK are test doubles. EA is not driven by this fixture.
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const path = require('node:path');
const { setImmediate: turn } = require('node:timers/promises');
const { test } = require('node:test');
const { runInNewContext } = require('node:vm');

const clientFile = process.env.NFS_TEST_VOICE_CLIENT ||
  path.join(__dirname, '../experiments/netipx1/voice/voice.js');
const clientSource = readFileSync(clientFile, 'utf8');
const { createLobbyVoice } = require('../experiments/netipx1/voice/voice.cjs');
const { receiveNativeVoice } = require('../experiments/netipx1/voice/native-voice-bridge.cjs');

function browser(voice, client) {
  const elements = new Map();
  const calls = [];
  const make = () => ({ hidden: true, append() {}, querySelector: selector => elements.get(selector) });
  for (const name of ['enable', 'mute', 'play', 'status', 'media']) elements.set('#voice-' + name, make());
  let panel;
  class Room {
    constructor() {
      this.state = 'disconnected';
      this.localParticipant = {
        getTrackPublication() {},
        setMicrophoneEnabled: async enabled => { calls.push({ enabled }); },
      };
    }
    on() {}
    async startAudio() {}
    async disconnect() { this.state = 'disconnected'; calls.push({ disconnected: this.channel }); }
    async connect(url, token) {
      assert.equal(url, 'ws://127.0.0.1:7890/');
      this.state = 'connected';
      const claims = JSON.parse(Buffer.from(token.split('.')[1], 'base64url'));
      this.channel = claims.video.room;
      calls.push({ channel: this.channel });
    }
  }
  const sdk = { Room, RoomEvent: {}, Track: { Source: { Microphone: 'microphone' } } };
  const makeVoice = runInNewContext(clientSource + '\ncreateIpxLobbyVoice', {
    document: { createElement: make }, window: { LivekitClient: sdk },
    navigator: { mediaDevices: { getUserMedia() {} } }, Uint8Array, TextDecoder, setTimeout, clearTimeout, clearInterval,
    URL, location: { href: 'http://127.0.0.1:8100/nfs3hp.html' },
  });
  const native = [];
  const module = { _nfs_ipx_lobby_voice(...args) { native.push(args); } };
  const handler = makeVoice(module, { append(element) { panel = element; } }, () => {});
  const output = (recipient, packet) => { assert.equal(recipient, client); handler.receive(packet); };
  handler.open(packet => voice.receive(client, Buffer.from(packet), output));
  return { calls, output, native, panel, enable: elements.get('#voice-enable'), mute: elements.get('#voice-mute') };
}

function boundary(voice, game, phase, kind, nodes) {
  const rows = nodes.map(([node, role]) => Buffer.concat([Buffer.from(node, 'hex'), Buffer.of(role)]));
  return receiveNativeVoice(voice, game, Buffer.concat([Buffer.of(0x17, 0x42, 16, phase, kind, rows.length), ...rows]));
}

test('confirmed return reunites Team and preserves opt-in and mute through packaged clients', async () => {
  const voice = createLobbyVoice({ key: 'fixture', secret: 'fixture-secret', url: 'http://127.0.0.1:7890', proximity: true },
    () => {}, { async ready() {}, async remove() {} });
  await voice.refresh();
  const clients = [{}, {}, {}];
  const [creator] = clients;
  const game = { creator };
  const nodes = ['020000000001', '020000000002', '020000000003'];
  const [a, b, c] = clients.map(client => browser(voice, client));
  for (const [i, item] of [a, b, c].entries()) assert(voice.member(clients[i], game, nodes[i], item.output));
  voice.receive(creator, Buffer.of(0x17, 0x42, 2, 251, 1), a.output);
  assert.deepEqual(a.native.at(-1), [1, 1, 1]);
  assert.deepEqual(b.native.at(-1), [1, 1, 0]);
  a.enable.onclick(); b.enable.onclick();
  await turn();
  const common = a.calls[0].channel;
  assert(common && b.calls[0].channel === common);
  await a.mute.onclick();
  assert.deepEqual(a.calls.filter(call => 'enabled' in call), [{ enabled: true }, { enabled: false }]);
  assert(voice.startAccepted(game));
  assert(boundary(voice, game, 1, 1, [[nodes[0], 1], [nodes[1], 2], [nodes[2], 2]]));
  await turn();
  const teamA = a.calls.filter(call => call.channel).at(-1).channel;
  const teamB = b.calls.filter(call => call.channel).at(-1).channel;
  assert.notEqual(teamA, teamB);
  assert(boundary(voice, game, 2, 0, nodes.map(node => [node, 0])));
  await turn();
  const fresh = a.calls.filter(call => call.channel).at(-1).channel;
  assert.notEqual(fresh, common);
  assert.equal(b.calls.filter(call => call.channel).at(-1).channel, fresh);
  assert.equal(a.mute.textContent, 'Activar micrófono');
  assert.deepEqual(a.calls.filter(call => 'enabled' in call), [{ enabled: true }, { enabled: false }]);
  assert.deepEqual(b.calls.filter(call => 'enabled' in call), [{ enabled: true }, { enabled: true }, { enabled: true }]);
  assert.deepEqual(c.calls, [], 'return cannot opt in a third player');
  assert(boundary(voice, game, 4, 0, []));
  await turn();
  for (const item of [a, b, c]) assert.equal(item.panel.hidden, true);
  assert.equal(a.calls.at(-1).disconnected, fresh);
  assert.equal(b.calls.at(-1).disconnected, fresh);
  for (const client of clients) {
    let message;
    voice.receive(client, Buffer.of(0x17, 0x42, 1, 252), (_, packet) => {
      message = JSON.parse(packet.subarray(2));
    });
    assert.equal(message.state, 'outside');
  }
});
