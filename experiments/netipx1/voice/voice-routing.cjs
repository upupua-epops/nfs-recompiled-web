'use strict';

const { randomUUID } = require('node:crypto');

const modeLabels = Object.freeze(['Full', 'Team', 'Proximity', 'Off']);
const offMode = 3;
const phases = Object.freeze({ lobby: 'lobby', starting: 'starting', race: 'race' });
const nodePattern = /^[0-9a-f]{12}$/;

function createVoiceRouting({ changed, retire, log, proximity = false, off = false, solo = false }) {
  const states = new WeakMap();
  const players = new Map();

  function stateFor(room) {
    let state = states.get(room);
    if (!state) {
      const id = 'nfs3-' + randomUUID();
      state = { id, mode: 0, phase: phases.lobby, common: id + '-lobby', match: null, members: new Set() };
      states.set(room, state);
    }
    return state;
  }

  function channelOf(player) {
    const state = player.state;
    if (state.mode === offMode) return null;
    if (state.phase === phases.lobby) return state.common;
    if (state.mode === 0) return state.common;
    if (state.phase !== phases.race) return null;
    const match = state.match;
    const role = match.roster.get(player.node);
    if (role === undefined) return null;
    if (state.mode === 2) return match.proximity;
    if (match.kind === 'normal') return state.common;
    if (match.kind === 'conversion') return match.teams;
    return role === 'runner' ? match.runners : match.interceptors;
  }

  function view(player) {
    const { state } = player;
    return {
      revision: player.revision,
      editable: state.phase === phases.lobby && player.room.creator === player.client,
      mode: state.mode,
      phase: state.phase,
      proximity,
      off,
      spatial: state.phase === phases.race && state.mode === 2,
      team: state.phase === phases.race && state.mode === 1 && state.match.kind === 'conversion',
      inChannel: player.channel !== null,
    };
  }

  function notify(player, force = false) {
    const channel = channelOf(player);
    if (channel !== player.channel) {
      if (player.channel !== null) retire(player);
      player.channel = channel;
      player.identity = randomUUID();
      player.revision++;
      player.lastRequest = -Infinity;
    }
    const next = view(player);
    const previous = player.lastView;
    if (force || !previous || Object.keys(next).some(key => next[key] !== previous[key])) {
      player.lastView = next;
      changed(player, next);
    }
  }

  function leave(client) {
    const player = players.get(client);
    if (!player) return;
    players.delete(client);
    player.state.members.delete(player);
    retire(player);
    changed(player, null);
  }

  function member(client, room, node, output) {
    if (!nodePattern.test(node)) return false;
    const existing = players.get(client);
    if (existing?.room === room && existing.node === node) return true;
    const state = stateFor(room);
    // Browser requests and transport promises cannot register a race player.
    if (state.phase !== phases.lobby) return false;
    if ([...state.members].some(player => player.client !== client && player.node === node)) return false;
    if (existing) leave(client);
    const player = { client, room, state, node, output, channel: null, identity: null, revision: 0,
      granted: false, lastRequest: -Infinity, lastView: null };
    players.set(client, player);
    state.members.add(player);
    notify(player);
    log({ event: 'voice-member', game: state.id, node, creator: room.creator === client });
    return true;
  }

  function changeMode(client, value) {
    const player = players.get(client);
    if (!player) return 'outside';
    const { state, room } = player;
    if (room.creator !== client || state.phase !== phases.lobby) return 'locked';
    if (!Number.isInteger(value) || value < 0 || value >= modeLabels.length) return 'invalid';
    if (value === 2 && !proximity) return 'proximity-unavailable';
    if (value === offMode && !off) return 'off-unavailable';
    if (state.mode !== value) {
      // Old tickets belong to the previous room, even after voice is re-enabled.
      if (value === offMode) state.common = state.id + '-lobby-' + randomUUID();
      state.mode = value;
      for (const member of state.members) notify(member);
      log({ event: 'voice-mode', game: state.id, mode: modeLabels[value] });
    }
    return 'confirmed';
  }

  function startAccepted(room) {
    const state = stateFor(room);
    if (state.phase !== phases.lobby) return false;
    state.phase = phases.starting;
    // Full can keep the shared channel. Team waits for the authoritative Start
    // snapshot, including in a normal race where it can then keep one channel.
    for (const player of state.members) notify(player);
    log({ event: 'voice-start-accepted', game: state.id, mode: modeLabels[state.mode] });
    return true;
  }

  function raceConfirmed(room, kind, list) {
    const state = stateFor(room);
    if (state.phase !== phases.starting ||
        !['normal', 'pursuit', 'conversion'].includes(kind) ||
        !Array.isArray(list) || list.length < (solo && kind === 'normal' ? 1 : 2) || list.length > 16)
      return false;
    const roster = new Map();
    for (const row of list) {
      if (!row || !nodePattern.test(row.node) || roster.has(row.node) ||
          (kind === 'normal' ? row.role !== 'driver' : !['runner', 'interceptor'].includes(row.role)))
        return false;
      roster.set(row.node, row.role);
    }
    if (state.members.size && !roster.has([...state.members].find(player => player.client === room.creator)?.node))
      return false;
    const matchId = state.id + '-' + randomUUID();
    state.match = { kind, roster, runners: matchId + '-runners', interceptors: matchId + '-interceptors',
                    proximity: matchId + '-proximity', teams: matchId + '-teams' };
    state.phase = phases.race;
    for (const player of state.members) {
      if (roster.has(player.node)) notify(player);
      else leave(player.client);
    }
    log({ event: 'voice-race', game: state.id, kind, mode: modeLabels[state.mode], roster: [...roster] });
    return true;
  }

  function racePresence(room, nodes) {
    const state = states.get(room);
    if (state?.phase !== phases.race || !Array.isArray(nodes) || nodes.length > 16 ||
        new Set(nodes).size !== nodes.length || !nodes.every(node => state.match.roster.has(node)))
      return false;
    const live = new Set(nodes);
    for (const player of state.members) if (!live.has(player.node)) leave(player.client);
    return true;
  }

  function raceRetired(room, node) {
    const state = states.get(room);
    if (state?.phase !== phases.race || !state.match.roster.has(node)) return false;
    const player = [...state.members].find(member => member.node === node);
    if (player) {
      leave(player.client);
      log({ event: 'voice-race-retired', game: state.id, node });
    }
    return true;
  }

  function spatialState(room) {
    const state = states.get(room);
    return state?.phase === phases.race && state.mode === 2 ? state : undefined;
  }

  function raceRoles(room, list) {
    const state = states.get(room);
    if (state?.phase !== phases.race || state.match.kind !== 'conversion' || !Array.isArray(list) ||
        list.length !== state.match.roster.size ||
        new Set(list.map(row => row.node)).size !== list.length ||
        !list.every(row => state.match.roster.has(row.node) &&
          ['runner', 'interceptor'].includes(row.role)))
      return undefined;
    for (const { node, role } of list) state.match.roster.set(node, role);
    return state;
  }

  function lobbyConfirmed(room, nodes) {
    const state = states.get(room);
    if (!state || state.phase === phases.lobby || !Array.isArray(nodes) || nodes.length > 16 ||
        new Set(nodes).size !== nodes.length || !nodes.every(node => nodePattern.test(node)))
      return false;
    const live = new Set(nodes);
    state.phase = phases.lobby;
    state.match = null;
    // A new common channel after a split makes previously issued credentials
    // for the pre-race lobby useless for listening to the returning players.
    if (state.mode !== 0) state.common = state.id + '-lobby-' + randomUUID();
    for (const player of state.members) {
      if (live.has(player.node)) notify(player);
      else leave(player.client);
    }
    log({ event: 'voice-return-lobby', game: state.id, members: [...live] });
    return true;
  }

  return {
    member, leave, changeMode, startAccepted, raceConfirmed, racePresence, raceRetired, lobbyConfirmed, spatialState,
    raceRoles, view,
    ownerChanged(room) {
      for (const player of states.get(room)?.members ?? []) notify(player);
    },
    closeRoom(room) {
      const state = states.get(room);
      if (state) for (const player of state.members) leave(player.client);
      states.delete(room);
    },
    player: client => players.get(client),
    *active() { yield* players.values(); },
  };
}

module.exports = { createVoiceRouting, modeLabels };
