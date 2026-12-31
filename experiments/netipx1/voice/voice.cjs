'use strict';

const { createHmac } = require('node:crypto');
const { createVoiceRouting } = require('./voice-routing.cjs');
const { createVoiceProximity, limits } = require('./voice-proximity.cjs');
const { readFileSync } = require('node:fs');
const tag = Buffer.from([0x17, 0x42]);

function configFromFile(path) {
  const { key, secret, port } = JSON.parse(readFileSync(path, 'utf8'));
  if (!/^[a-z0-9]{16,64}$/.test(key) || !/^[a-f0-9]{64}$/.test(secret) ||
      !Number.isInteger(port) || port < 1024 || port > 65535)
    throw Error('Invalid LiveKit credentials file');
  return { key, secret, url: 'http://127.0.0.1:' + port };
}

const encode = value => Buffer.from(JSON.stringify(value)).toString('base64url');

function sign(config, video, identity, ttl = 30, metadata) {
  const now = Math.floor(Date.now() / 1000);
  const token = encode({ alg: 'HS256', typ: 'JWT' }) + '.' +
    encode({ iss: config.key, sub: identity, nbf: now - 2, exp: now + ttl, video, metadata });
  return token + '.' + createHmac('sha256', config.secret).update(token).digest('base64url');
}

function roomService(config) {
  async function request(method, grant, body, signal = AbortSignal.timeout(1000)) {
    const response = await fetch(config.url + '/twirp/livekit.RoomService/' + method, {
      method: 'POST', signal, body: JSON.stringify(body),
      headers: { Authorization: 'Bearer ' + sign(config, grant, 'lobby-service'),
                 'Content-Type': 'application/json' },
    });
    if (method === 'RemoveParticipant' && response.status === 404) return {};
    if (!response.ok) throw Error('RoomService HTTP ' + response.status);
    return response.json();
  }
  return {
    ready: () => request('ListRooms', { roomList: true }, {}),
    remove: (room, identity) =>
      request('RemoveParticipant', { roomAdmin: true, room }, { room, identity }),
    participants: async room =>
      (await request('ListParticipants', { roomAdmin: true, room }, { room })).participants ?? [],
    subscribe: (room, identity, trackSids, subscribe) =>
      request('UpdateSubscriptions', { roomAdmin: true, room }, { room, identity, track_sids: trackSids, subscribe }),
  };
}

function createLobbyVoice(config, log, api = roomService(config)) {
  let ready = false;
  let polling = false;
  let lastHealth = -Infinity;
  const send = (output, client, row) =>
    output(client, Buffer.concat([tag, Buffer.from(JSON.stringify(row))]));

  function retire(player) {
    if (!player.granted) return;
    player.granted = false;
    api.remove(player.channel, player.identity).catch(() => log({ event: 'voice-revoke-unconfirmed' }));
  }

  function changed({ client, output }, view) {
    send(output, client, view ? {
      state: view.mode === 3 ? 'off' : !ready ? 'unavailable' : view.inChannel ? 'available' : 'transition',
      ...view,
    } : { state: 'outside' });
  }

  const routing = createVoiceRouting({ changed, retire, log, proximity: config.proximity === true,
    off: config.off === true, solo: config.solo === true });
  const proximity = createVoiceProximity({ api, log, audit: config.audit, policy(player, peers) {
    send(player.output, player.client, { type: 'spatial-policy', revision: player.revision,
                                        peers, lifetimeMs: limits.lifetimeMs });
  }});

  async function refresh() {
    if (polling) return;
    polling = true;
    lastHealth = performance.now();
    let next = false;
    try { await api.ready(); next = true; } catch {}
    polling = false;
    if (next === ready) return;
    ready = next;
    log({ event: 'voice-availability', ready });
    for (const player of routing.active()) {
      if (!ready) retire(player);
      changed(player, routing.view(player));
    }
  }

  return {
    member: routing.member, leave: routing.leave, closeRoom: routing.closeRoom, ownerChanged: routing.ownerChanged,
    startAccepted: routing.startAccepted, raceConfirmed: routing.raceConfirmed,
    racePresence: routing.racePresence, raceRetired: routing.raceRetired,
    lobbyConfirmed: routing.lobbyConfirmed, refresh,
    raceRoles(room, rows) {
      const state = routing.raceRoles(room, rows);
      if (!state) return false;
      if (ready && state.mode === 1) void proximity.maintain(state, true);
      return true;
    },
    racePositions(room, frame) {
      const state = routing.spatialState(room);
      return state ? proximity.accept(state, frame) : false;
    },
    maintain() {
      if (performance.now() - lastHealth >= 1500) void refresh();
      if (!ready) return;
      const active = new Set([...routing.active()].filter(p => p.granted &&
        (config.proximity || p.state.mode === 1)).map(p => p.state));
      for (const state of active) void proximity.maintain(state);
    },
    receive(client, packet, output) {
      if (!packet.subarray(0, 2).equals(tag)) return false;
      const id = packet[3];
      if (!id) return true;
      if (packet[2] === 2 && packet.length === 5) {
        const result = routing.changeMode(client, packet[4]);
        send(output, client, { type: 'setting', id, result });
        return true;
      }
      if (packet[2] !== 1 || packet.length !== 4) return true;
      const player = routing.player(client);
      if (!player || !ready || !player.channel) {
        send(output, client, { id, state: !player ? 'outside' : player.state.mode === 3 ? 'off'
          : !ready ? 'unavailable' : 'transition' });
        return true;
      }
      const now = performance.now();
      if (now - player.lastRequest < 500) {
        send(output, client, { id, state: 'retry' });
        return true;
      }
      player.lastRequest = now;
      player.granted = true;
      const token = sign(config, { roomJoin: true, room: player.channel, canSubscribe: true,
        canPublish: true, canPublishSources: ['microphone'], canPublishData: false,
        canUpdateOwnMetadata: true }, player.identity, 30, 'nfs-ipx:' + player.node);
      send(output, client, { id, state: 'token', revision: player.revision,
        url: config.clientUrl ?? config.url.replace(/^http:/, 'ws:'), token });
      log({ event: 'voice-grant', game: player.state.id, channel: player.channel, node: player.node });
      return true;
    },
  };
}

module.exports = { configFromFile, createLobbyVoice, roomService };
