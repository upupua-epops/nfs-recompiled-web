'use strict';

// Exercise the exact packaged client and routing modules at the voice boundary.
// The DOM and SDK are test doubles. EA is not driven by this fixture.
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const path = require('node:path');
const { setImmediate: turn, setTimeout: delay } = require('node:timers/promises');
const { test } = require('node:test');
const { runInNewContext } = require('node:vm');

const clientFile = process.env.NFS_TEST_VOICE_CLIENT ||
  path.join(__dirname, '../experiments/netipx1/voice/voice.js');
const clientSource = readFileSync(clientFile, 'utf8');
const bindVolume = runInNewContext(readFileSync(path.join(__dirname, '../web/player-controls.js'), 'utf8') +
  '\nbindNfsVolume');
const { createLobbyVoice } = require('../experiments/netipx1/voice/voice.cjs');
const { receiveNativeVoice } = require('../experiments/netipx1/voice/native-voice-bridge.cjs');

function browser(voice, client, { lobby = false, microphone, capture, volume = false, connect, noMicrophone = false,
  playbackAllowed = true, localStorage } = {}) {
  const elements = new Map();
  const calls = [];
  const make = () => ({ hidden: true, append() {}, setAttribute() {}, querySelector: selector => elements.get(selector) });
  for (const name of ['mute', 'play', 'status', 'media']) elements.set('#voice-' + name, make());
  const controls = make();
  if (lobby) {
    elements.set('[data-lobby-voice="mic"]', elements.get('#voice-mute'));
    elements.set('[data-lobby-voice="speaker"]', make());
    elements.set('[role="status"]', elements.get('#voice-status'));
  }
  const volumeControl = {
    valueAsNumber: 100,
    setAttribute(name, value) { this[name] = value; },
    addEventListener(name, handler) { this[name] = handler; },
    set(value) { this.valueAsNumber = value; this.input(); },
  };
  const volumePercent = {};
  let panel;
  let room;
  class Room {
    constructor(options) {
      room = this;
      this.options = options;
      this.events = new Map();
      this.state = 'disconnected';
      this.canPlaybackAudio = playbackAllowed;
      let publication;
      this.localParticipant = {
        getTrackPublication() { return publication; },
        setMicrophoneEnabled: async enabled => {
          calls.push({ enabled });
          if (publication) publication.isMuted = !enabled;
          else microphone?.(enabled);
        },
        async publishTrack(track, options) {
          calls.push({ published: options.source });
          publication = { track, isMuted: false };
        },
      };
    }
    on(event, handler) { this.events.set(event, handler); }
    async startAudio() { this.canPlaybackAudio = true; }
    async disconnect() { this.state = 'disconnected'; calls.push({ disconnected: this.channel }); }
    async connect(url, token) {
      assert.equal(url, 'ws://127.0.0.1:7890/');
      connect?.();
      this.state = 'connected';
      const claims = JSON.parse(Buffer.from(token.split('.')[1], 'base64url'));
      this.channel = claims.video.room;
      calls.push({ channel: this.channel });
    }
  }
  const RoomEvent = Object.fromEntries(['TrackSubscribed', 'TrackUnsubscribed', 'AudioPlaybackStatusChanged',
    'SignalConnected', 'Disconnected', 'Reconnecting', 'Reconnected'].map(name => [name, name]));
  const sdk = { Room, RoomEvent, Track: { Source: { Microphone: 'microphone' } },
    LocalAudioTrack: class {
      constructor(track, constraints, userProvided) {
        assert.equal(Object.keys(constraints).length, 0);
        assert.equal(userProvided, false);
        this.mediaStreamTrack = track;
      }
    } };
  const makeVoice = runInNewContext(clientSource + '\ncreateIpxLobbyVoice', {
    document: { createElement: make },
    window: { LivekitClient: sdk, localStorage, AudioContext: volume ? class {} : undefined },
    navigator: noMicrophone ? {} : { mediaDevices: { getUserMedia: capture ?? (() => {}) } },
    Uint8Array, TextDecoder, setTimeout, clearTimeout, clearInterval,
    URL, location: { href: 'http://127.0.0.1:8100/nfs3hp.html' },
  });
  const native = [];
  const module = { _nfs_ipx_lobby_voice(...args) { native.push(args); },
    nfsVoiceVolume: volume ? bindVolume({localStorage}, volumeControl, volumePercent, 'nfs3.voice-volume') : undefined };
  const traces = [];
  const handler = makeVoice(module, { append(element) { panel = element; } }, (...entry) => traces.push(entry),
    Boolean(lobby), lobby ? controls : null);
  const output = (recipient, packet) => { assert.equal(recipient, client); handler.receive(packet); };
  handler.open(packet => voice.receive(client, Buffer.from(packet), output));
  function subscribe(identity) {
    const element = { muted: room.options.webAudioMix, remove() {}, async play() {} };
    const track = {
      kind: 'audio', attach: () => element, detach() {},
      setVolume(value) { this.volume = value; },
    };
    room.events.get(RoomEvent.TrackSubscribed)(track, { source: 'microphone' }, { identity });
    return { track, element };
  }
  return { calls, output, native, panel, traces, handler, subscribe,
    volumeControl, volumePercent, mute: elements.get('#voice-mute'),
    speaker: elements.get('[data-lobby-voice="speaker"]'),
    setRoomState(state, event) {
      room.state = state;
      room.events.get(event)();
    } };
}

function boundary(voice, game, phase, kind, nodes) {
  const rows = nodes.map(([node, role]) => Buffer.concat([Buffer.from(node, 'hex'), Buffer.of(role)]));
  return receiveNativeVoice(voice, game, Buffer.concat([Buffer.of(0x17, 0x42, 16, phase, kind, rows.length), ...rows]));
}

test('playback volume is local and survives speaker mute and a Team round trip', async () => {
  const voice = createLobbyVoice({ key: 'fixture', secret: 'fixture', url: 'http://127.0.0.1:7890' },
    () => {}, { async ready() {}, async remove() {} });
  await voice.refresh();
  const creator = {};
  const guest = {};
  const game = { creator };
  const nodes = ['020000000001', '020000000002'];
  const a = browser(voice, creator, { lobby: true, volume: true });
  const b = browser(voice, guest, { lobby: true, volume: true });
  assert(voice.member(creator, game, nodes[0], a.output));
  assert(voice.member(guest, game, nodes[1], b.output));
  voice.receive(creator, Buffer.of(0x17, 0x42, 2, 251, 1), a.output);
  await turn();
  const lobbyChannel = a.calls.find(call => call.channel).channel;
  assert.equal(a.volumePercent.value, '100%');
  const lobbyA = a.subscribe(nodes[1]);
  const lobbyB = b.subscribe(nodes[0]);
  assert.equal(lobbyA.track.volume, 1);
  a.volumeControl.set(45);
  assert.equal(a.volumePercent.value, '45%');
  assert.equal(lobbyA.track.volume, 0.45);
  assert.equal(lobbyB.track.volume, 1);
  assert.equal(lobbyA.element.muted, true);
  a.handler.toggleListening();
  assert.equal(lobbyA.track.volume, 0);
  assert.equal(a.volumePercent.value, '45%');
  assert.equal(a.subscribe(nodes[1]).track.volume, 0);
  a.handler.toggleListening();
  assert.equal(lobbyA.track.volume, 0.45);
  assert.equal(a.subscribe(nodes[1]).track.volume, 0.45);
  assert(voice.startAccepted(game));
  assert(boundary(voice, game, 1, 1, nodes.map(node => [node, 1])));
  await turn();
  const raceChannel = a.calls.filter(call => call.channel).at(-1).channel;
  assert.notEqual(raceChannel, lobbyChannel);
  assert.equal(a.subscribe(nodes[1]).track.volume, 0.45);
  assert(boundary(voice, game, 2, 0, nodes.map(node => [node, 0])));
  await turn();
  assert.notEqual(a.calls.filter(call => call.channel).at(-1).channel, raceChannel);
  assert.equal(a.subscribe(nodes[1]).track.volume, 0.45);
  a.volumeControl.set(0);
  assert.equal(a.subscribe(nodes[1]).track.volume, 0);
  assert.equal(a.volumePercent.value, '0%');
  assert(!a.calls.some(call => 'enabled' in call || 'published' in call));
  assert(!b.calls.some(call => 'enabled' in call || 'published' in call));
  a.handler.close();
  b.handler.close();
});

test('voice volume and reception restore across page reload without requesting a microphone', async () => {
  const voice = createLobbyVoice({key: 'fixture', secret: 'fixture', url: 'http://127.0.0.1:7890'},
    () => {}, {async ready() {}, async remove() {}});
  await voice.refresh();
  const entries = new Map();
  const localStorage = {getItem: key => entries.get(key) ?? null, setItem: (key, value) => entries.set(key, value)};
  const host = {}, guest = {}, nextHost = {};
  const hostNode = '020000000001', guestNode = '020000000002';
  const game = {creator: host};
  const options = {lobby: true, volume: true, localStorage};
  const first = browser(voice, host, options);
  assert(voice.member(host, game, hostNode, first.output));
  await turn();
  first.volumeControl.set(37);
  first.handler.toggleListening();
  first.handler.close();

  const newGame = {creator: nextHost};
  const reloaded = browser(voice, nextHost, options);
  assert.equal(reloaded.volumePercent.value, '37%');
  assert(voice.member(nextHost, newGame, hostNode, reloaded.output));
  assert(voice.member(guest, newGame, guestNode, browser(voice, guest).output));
  await turn();
  assert.equal(reloaded.handler.voiceState().listeningMuted, true);
  const remote = reloaded.subscribe(guestNode);
  assert.equal(remote.track.volume, 0);
  reloaded.handler.toggleListening();
  assert.equal(remote.track.volume, 0.37);
  assert(!reloaded.calls.some(call => 'enabled' in call || 'published' in call));
  reloaded.handler.close();
});

test('confirmed return automatically reunites Team and preserves microphone preference', async () => {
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
  await turn();
  const common = a.calls[0].channel;
  assert(common && b.calls[0].channel === common && c.calls[0].channel === common);
  assert(![a, b, c].some(item => item.calls.some(call => 'enabled' in call)));
  await a.mute.onclick();
  await b.mute.onclick();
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
  assert.equal(c.calls.filter(call => call.channel).at(-1).channel, fresh);
  assert(!c.calls.some(call => 'enabled' in call));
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

test('speaker never captures, and an overconstrained microphone uses the default input', async () => {
  const voice = createLobbyVoice({ key: 'fixture', secret: 'fixture', url: 'http://127.0.0.1:7890' },
    () => {}, { async ready() {}, async remove() {} });
  await voice.refresh();
  const creator = {};
  const requested = [];
  const client = browser(voice, creator, {
    lobby: true,
    microphone() { throw Object.assign(Error('capture failed'), { name: 'OverconstrainedError', constraint: 'deviceId' }); },
    async capture(options) {
      requested.push(JSON.stringify(options));
      return { getAudioTracks: () => [{ enabled: true, readyState: 'live', addEventListener() {}, removeEventListener() {} }] };
    },
  });
  assert(voice.member(creator, { creator }, '020000000001', client.output));
  await turn();
  assert.equal(client.handler.voiceState().listening, true);
  assert.deepEqual(requested, []);
  assert(!client.calls.some(call => 'enabled' in call));
  await client.handler.toggleMicrophone();
  assert.deepEqual(requested, ['{"audio":true}']);
  assert(client.traces.some(entry => entry[1] === 'microphone-default-retry' && entry[2] === 'deviceId'));
  assert(client.calls.some(call => call.published === 'microphone'));
  assert.equal(client.handler.voiceState().microphone, true);
  client.handler.toggleListening();
  assert.equal(client.handler.voiceState().listening, false);
  assert.equal(client.handler.voiceState().microphone, true);
  await client.handler.toggleMicrophone();
  assert.equal(client.handler.voiceState().microphone, false);
  client.handler.close();
});

test('denied microphone permission leaves the automatic listener connected', async () => {
  const voice = createLobbyVoice({ key: 'fixture', secret: 'fixture', url: 'http://127.0.0.1:7890' },
    () => {}, { async ready() {}, async remove() {} });
  await voice.refresh();
  const creator = {};
  const client = browser(voice, creator, { lobby: true,
    microphone() { throw Object.assign(Error('capture failed'), { name: 'NotAllowedError' }); },
  });
  assert(voice.member(creator, { creator }, '020000000001', client.output));
  await turn();
  assert(!client.calls.some(call => 'enabled' in call));
  await client.handler.toggleMicrophone();
  const state = client.handler.voiceState();
  assert.equal(state.connected, true);
  assert.equal(state.listening, true);
  assert.equal(state.microphoneMuted, true);
  assert.equal(state.microphoneBusy, false);
  assert.match(state.message, /Microphone permission denied/);
  assert(!client.calls.some(call => 'disconnected' in call));
  client.handler.close();
});

test('browser autoplay blocking affects playback only and retains the existing audio action', async () => {
  const voice = createLobbyVoice({ key: 'fixture', secret: 'fixture', url: 'http://127.0.0.1:7890' },
    () => {}, { async ready() {}, async remove() {} });
  await voice.refresh();
  const creator = {};
  const client = browser(voice, creator, { lobby: true, playbackAllowed: false, noMicrophone: true });
  assert(voice.member(creator, { creator }, '020000000001', client.output));
  await turn();
  assert(client.handler.voiceState().connected);
  assert(!client.handler.voiceState().listening);
  assert.equal(client.handler.voiceState().playbackBlocked, true);
  await client.speaker.onclick();
  assert(client.handler.voiceState().listening);
  assert.equal(client.handler.voiceState().playbackBlocked, false);
  await client.speaker.onclick();
  assert(client.handler.voiceState().listeningMuted);
  await client.handler.toggleMicrophone();
  assert.match(client.handler.voiceState().message, /Microphone unavailable/);
  assert(client.handler.voiceState().connected);
  assert.equal(client.calls.filter(call => call.channel).length, 1);
  assert(!client.calls.some(call => 'enabled' in call));
  client.handler.close();
});

test('automatic join follows Off, membership and creator migration without crossing games', async () => {
  const voice = createLobbyVoice({ key: 'fixture', secret: 'fixture', url: 'http://127.0.0.1:7890', off: true },
    () => {}, { async ready() {}, async remove() {} });
  await voice.refresh();
  const host = {}, guest = {}, other = {};
  const game = { creator: host }, second = { creator: other };
  const a = browser(voice, host, { lobby: true });
  const b = browser(voice, guest, { lobby: true });
  const c = browser(voice, other, { lobby: true });
  assert(voice.member(host, game, '020000000001', a.output));
  voice.receive(host, Buffer.of(0x17, 0x42, 2, 251, 3), a.output);
  assert(voice.member(guest, game, '020000000002', b.output));
  assert(voice.member(other, second, '020000000001', c.output));
  await turn();
  assert(!a.calls.some(call => call.channel));
  assert.deepEqual(b.calls, []);
  assert(c.handler.voiceState().connected);
  voice.receive(host, Buffer.of(0x17, 0x42, 2, 252, 0), a.output);
  await turn();
  const common = a.calls.find(call => call.channel).channel;
  assert.equal(b.calls[0].channel, common);
  assert.notEqual(c.calls[0].channel, common);
  b.handler.toggleListening();
  voice.leave(host);
  game.creator = guest;
  voice.ownerChanged(game);
  await turn();
  assert(!a.handler.voiceState().connected);
  assert.deepEqual(b.native.at(-1), [0, 1, 1]);
  assert.deepEqual(b.calls, [{ channel: common }]);
  assert(b.handler.voiceState().listeningMuted);
  assert(b.handler.voiceState().microphoneMuted);
  voice.closeRoom(game);
  await turn();
  assert(!b.handler.voiceState().connected);
  assert(c.handler.voiceState().connected);
  c.handler.close();
});

test('an SFU failure retries automatically, and a later departure cancels the retry', async () => {
  const voice = createLobbyVoice({ key: 'fixture', secret: 'fixture', url: 'http://127.0.0.1:7890' },
    () => {}, { async ready() {}, async remove() {} });
  await voice.refresh();
  const creator = {};
  let attempts = 0;
  const client = browser(voice, creator, { lobby: true, connect() {
    if (++attempts === 1) throw Error('RTC unavailable');
  } });
  assert(voice.member(creator, { creator }, '020000000001', client.output));
  await turn();
  assert(!client.handler.voiceState().connected);
  await delay(1100);
  assert(client.handler.voiceState().connected);
  client.handler.toggleListening();
  client.setRoomState('reconnecting', 'Reconnecting');
  assert(client.handler.voiceState().transitioning);
  client.setRoomState('connected', 'Reconnected');
  assert(client.handler.voiceState().listeningMuted);
  client.setRoomState('disconnected', 'Disconnected');
  await delay(1100);
  assert(client.handler.voiceState().connected);
  assert(client.handler.voiceState().listeningMuted);
  assert(!client.calls.some(call => 'enabled' in call));
  client.setRoomState('disconnected', 'Disconnected');
  voice.leave(creator);
  await delay(1100);
  assert.equal(attempts, 3);
  assert(!client.handler.voiceState().connected);
});
