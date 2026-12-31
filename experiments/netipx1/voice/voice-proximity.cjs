'use strict';

const limits = Object.freeze({ enter: 32, leave: 36, full: 8, lifetimeMs: 1050, pollMs: 250 });
const epochNow = () => performance.timeOrigin + performance.now();

function createVoiceProximity({ api, policy, log, audit = false, now = epochNow }) {
  const games = new WeakMap();

  function stateFor(state) {
    const match = state.match;
    let game = games.get(match);
    if (!game) {
      game = { seq: 0, tick: 0, received: -Infinity, rows: new Map(), edges: new Map(),
               known: new Map(), next: 0, busy: false };
      games.set(match, game);
    }
    return game;
  }

  function accept(state, frame) {
    const game = stateFor(state);
    const age = now() - frame.measuredAt;
    if (frame.seq <= game.seq || !Number.isFinite(age) || age < -10 || age >= limits.lifetimeMs ||
        !frame.rows.every(row => row.xyz.every(Number.isFinite) && state.match.roster.has(row.node)))
      return false;
    if (frame.tick < game.tick) game.edges.clear();
    game.seq = frame.seq;
    game.tick = frame.tick;
    game.received = frame.measuredAt;
    game.rows = new Map(frame.rows.map(row => [row.node, row.xyz]));
    return true;
  }

  function graph(state, game, at) {
    const members = [...state.members].filter(player => player.granted);
    const edges = new Map(members.map(player => [player, new Map()]));
    if (state.mode === 1) {
      for (const a of members) for (const b of members) {
        if (a !== b && state.match.roster.get(a.node) === state.match.roster.get(b.node))
          edges.get(a).set(b, 1);
      }
      return edges;
    }
    if (at - game.received < limits.lifetimeMs) {
      for (let i = 0; i < members.length; i++) {
        const a = members[i], posA = game.rows.get(a.node);
        if (!posA) continue;
        for (const b of members.slice(i + 1)) {
          const posB = game.rows.get(b.node);
          if (!posB) continue;
          const distance = Math.hypot(...posA.map((value, axis) => value - posB[axis]));
          const hold = game.edges.get(a)?.has(b);
          if (distance >= (hold ? limits.leave : limits.enter)) continue;
          const gain = Math.max(0.12, Math.min(1, 1 - (distance - limits.full) / (limits.leave - limits.full)));
          edges.get(a).set(b, gain);
          edges.get(b).set(a, gain);
        }
      }
    }
    game.edges = edges;
    return edges;
  }

  async function maintain(state, changedRoles = false) {
    if (state.phase !== 'race' ||
        (state.mode !== 2 && (state.mode !== 1 || state.match.kind !== 'conversion'))) return;
    const match = state.match, game = stateFor(state), at = now();
    const channel = state.mode === 1 ? match.teams : match.proximity;
    if (!changedRoles && at < game.next) return;
    game.next = at + limits.pollMs;
    const current = () => state.match === match && state.phase === 'race';
    function publish(edges) {
      for (const [player, neighbors] of edges)
        policy(player, [...neighbors].map(([peer, gain]) => [peer.identity, gain]));
    }
    const edges = graph(state, game, at);
    if (audit && edges.size === 2 && game.rows.size === 2 && game.seq !== game.loggedSeq && game.loggedSamples !== 192) {
      const [first, second] = edges.keys();
      const a = game.rows.get(first.node), b = game.rows.get(second.node);
      if (a && b && at - game.received < limits.lifetimeMs) {
        game.loggedSeq = game.seq;
        game.loggedSamples = (game.loggedSamples ?? 0) + 1;
        const distance = Math.hypot(...a.map((value, axis) => value - b[axis]));
        log({ event: 'voice-proximity-sample', game: state.id, tick: game.tick, seq: game.seq,
              nodes: [first.node, second.node], distance, gain: edges.get(first).get(second) ?? 0 });
      }
    }
    publish(edges);
    if (game.busy || !edges.size) return;
    game.busy = true;
    try {
      const rows = await api.participants(channel);
      if (!current()) return;
      const players = new Map([...state.members].filter(p => p.granted).map(p => [p.identity, p]));
      const connected = rows.filter(row => players.has(row.identity));
      const tracks = connected.flatMap(p => (p.tracks ?? [])
        .filter(track => ['MICROPHONE', 2].includes(track.source) && typeof track.sid === 'string')
        .map(track => [track.sid, players.get(p.identity)]));
      const desired = graph(state, game, now());
      for (const { identity, sid } of connected) {
        const receiver = players.get(identity);
        if (!state.members.has(receiver) || !receiver.granted) continue;
        const previous = game.known.get(sid) ?? new Map();
        for (const track of previous.keys()) if (!tracks.some(([id]) => id === track)) previous.delete(track);
        game.known.set(sid, previous);
        const remove = tracks.filter(([track, sender]) => sender !== receiver &&
          !desired.get(receiver)?.has(sender) && previous.get(track) !== false);
        const add = tracks.filter(([track, sender]) => sender !== receiver &&
          desired.get(receiver)?.has(sender) && previous.get(track) !== true);
        for (const [direction, set] of [[false, remove], [true, add]]) {
          if (!current() || !state.members.has(receiver) || !receiver.granted) break;
          const valid = direction ? set.filter(([, sender]) => graph(state, game, now()).get(receiver)?.has(sender)) : set;
          if (!valid.length) continue;
          await api.subscribe(channel, identity, valid.map(([track]) => track), direction);
          for (const [track] of valid) previous.set(track, direction);
          log({ event: 'voice-proximity-subscription', game: state.id, receiver: receiver.node,
                senders: valid.map(([, sender]) => sender.node), subscribe: direction, tick: game.tick });
        }
      }
      for (const sid of game.known.keys()) if (!connected.some(row => row.sid === sid)) game.known.delete(sid);
    } catch {
      if (current() && !game.reportedError) {
        game.reportedError = true;
        log({ event: 'voice-proximity-api-unavailable', game: state.id });
      }
    } finally {
      game.busy = false;
    }
  }

  return { accept, maintain };
}

module.exports = { createVoiceProximity, limits };
