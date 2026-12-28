'use strict';

const {createHash, randomInt} = require('node:crypto');

const tag = Buffer.from([0x17, 0x44]);
const digest = /^[0-9a-f]{64}$/;
const trackId = /^[a-z][a-z0-9-]{0,30}$/;
const wire = Object.freeze({
  propose: 1, prepare: 2, received: 3, rejected: 4, round: 5, clear: 6, finish: 7, results: 8,
  conversionStart: 9, conversionRoster: 10, conversionStep: 11,
});
const variantNames = ['reverse', 'mirror', 'night', 'weather'];
const tournamentPoints = [30, 25, 20, 16, 12, 8, 4, 0]; // EA PE table at 0x454f10.
const dedicatedSeriesCapacity = 7;
const conversionMode = 4;
const peerNode = /^[0-9a-f]{12}$/;

function supportsTrackOptions(track, mode, variants, traffic = false) {
  return variantNames.every((flag, bit) => !(variants & 1 << bit) || track.variants.includes(flag)) &&
    (mode !== 3 && mode !== conversionMode || track.variants.includes('pursuit')) &&
    (!traffic || track.variants.includes('traffic'));
}

function supportsDedicatedRound(catalogue, round, mode, variants, traffic) {
  if (mode !== 0 && mode !== conversionMode && (mode !== 3 || round.profile !== 0)) return false;
  if (round.row < 9) {
    const track = catalogue.originals[round.row];
    if ((mode !== 0 && mode !== conversionMode) || !track?.headlessMaterials?.[(variants >> 1) & 1]) return false;
    const slot = round.profile.toString(16).padStart(2, '0');
    const light = (variants & 4 ? 'n' : '') + (variants & 8 ? 'w' : '');
    return Boolean(track.files?.['3tr' + slot + light + '.hrz']) &&
      (!(variants & 1) || Boolean(track.files['speedsr.bin'] && track.files['tut' + slot + 'b.bin']));
  }
  const track = catalogue.addons[round.row - 9];
  return Boolean(track && supportsTrackOptions(track, mode, variants, traffic) &&
    track.headlessMaterials?.[(variants >> 1) & 1]);
}

function decodeFrame(packet) {
  if (!packet.subarray(0, 2).equals(tag) || packet.length < 4 || packet.length > 8192) return null;
  try {
    return {op: packet[2], data: JSON.parse(packet.subarray(3).toString('utf8'))};
  } catch {
    return null;
  }
}

function encodeFrame(op, data) {
  return Buffer.concat([tag, Buffer.from([op]), Buffer.from(JSON.stringify(data))]);
}

function conversionLaps(plan, count) {
  return plan.laps ?? (count <= 4 ? 2 : count <= 8 ? 3 : 4);
}

function validConversionGrid(plan, grid, index, preparation) {
  if (plan?.mode !== conversionMode || grid?.planId !== plan.planId ||
      grid.index !== index || grid.preparation !== preparation ||
      !Number.isSafeInteger(grid.attempt) || grid.attempt <= 0)
    return false;
  const round = plan.rounds[index];
  const current = grid.current;
  if (!round || !current || !['id', 'revision', 'row', 'profile', 'variants'].every(key => round[key] === current[key]))
    return false;
  const {nodes, initialOfficer, laps} = grid.conversion ?? {};
  return Array.isArray(nodes) && nodes.length >= 2 && nodes.length <= 16 &&
    nodes.every((node, i) => peerNode.test(node) && (!i || nodes[i - 1] < node)) &&
    nodes.includes(initialOfficer) && laps === conversionLaps(plan, nodes.length);
}

function conversionMachine(grid, nativeNodes) {
  const {nodes, initialOfficer} = grid.conversion;
  const sorted = [...nativeNodes].sort();
  if (sorted.length !== nodes.length || sorted.some((node, i) => node !== nodes[i])) return 0;
  return nativeNodes.indexOf(initialOfficer) + 1;
}

function validConversionAssignments(assignments, count) {
  return Array.isArray(assignments) && assignments.length === count &&
    assignments.every(pair => Array.isArray(pair) && pair.length === 2 &&
      pair[0] !== pair[1] && pair.every(model => Number.isInteger(model) && model >= 0 && model <= 255));
}

function resolveRoomEvent(catalogue, spec) {
  if (!spec || ![0, 1, 2, 3, conversionMode].includes(spec.mode) || !Number.isInteger(spec.entrants) ||
      spec.entrants < (spec.mode === 1 ? 1 : 2) || spec.entrants > 16 || !Array.isArray(spec.rounds))
    throw Error('Invalid event plan');
  const size = spec.rounds.length;
  if (spec.mode === 2 ? size !== spec.entrants - 1 :
      spec.mode === 1 ? size < 2 || size > 8 : size !== 1)
    throw Error('Round count does not match the event mode');
  const originalRows = catalogue.originals ?? [];
  if (catalogue.schema !== 1 || originalRows.length !== 9 || catalogue.addons.length > 55)
    throw Error('Invalid server track catalogue');
  const entries = [...originalRows, ...catalogue.addons];
  const rounds = spec.rounds.map(choice => {
    if (!choice || !trackId.test(choice.id) || !digest.test(choice.revision) ||
        !Number.isInteger(choice.variants) || choice.variants < 0 || choice.variants > 15)
      throw Error('Invalid circuit choice');
    const row = entries.findIndex(entry => entry.id === choice.id);
    const track = entries[row];
    if (!track || track.revision !== choice.revision)
      throw Error('Circuit or simulation revision is incompatible');
    if (row >= originalRows.length && !supportsTrackOptions(track, spec.mode, choice.variants))
      throw Error('Circuit does not support the selected variant');
    return {id: track.id, revision: track.revision, row, profile: track.engineProfile, variants: choice.variants};
  });
  const plan = {mode: spec.mode, entrants: spec.entrants, rounds};
  if (spec.mode === conversionMode) {
    const laps = spec.laps ?? null;
    if (laps !== null && (!Number.isInteger(laps) || laps < 1 || laps > 64))
      throw Error('Invalid lap count for Conversion');
    plan.laps = laps;
  }
  const planId = createHash('sha256').update(JSON.stringify(plan)).digest('hex');
  return {planId, ...plan};
}

function createRoomTrackState(catalogue, {conversion = false} = {}) {
  let pending = null;
  let active = null;
  const prepared = new Map();
  const scores = new Map();
  let cursor = 0;
  let preparation = 0;
  let sequence = 0;
  let start = null;
  let finish = null;
  let survivors = null;
  let tournamentRoster = null;
  const selection = () => pending ?? active;
  const matchesPreparation = report => {
    const event = selection();
    return Boolean(event && report?.planId === event.planId &&
      report.index === cursor && report.preparation === preparation);
  };
  return {
    propose(spec) {
      if (active) throw Error('An event is already active');
      if (spec?.mode === conversionMode && !conversion)
        throw Error('The dedicated HOST is not configured for Conversion');
      pending = resolveRoomEvent(catalogue, spec);
      ++preparation;
      prepared.clear();
      return this.preparationFrame;
    },
    matchesPreparation,
    witness(client, report) {
      if (!matchesPreparation(report)) return false;
      prepared.set(client, preparation);
      return true;
    },
    ready(members) {
      return !selection() || members.every(client => prepared.get(client) === preparation);
    },
    canStartRoster(nodes) {
      const event = selection();
      if (!event || event.mode === 0 || event.mode === 3) return true;
      if (new Set(nodes).size !== nodes.length)
        return false;
      if (event.mode === conversionMode)
        return nodes.length >= 2 && nodes.length <= 16 && nodes.every(node => peerNode.test(node));
      if (event.mode === 1) {
        // A plan published by a lone creator can accept guests up to series
        // capacity before its first start. Later grids keep the native roster.
        const limit = event.entrants === 1 ? dedicatedSeriesCapacity : event.entrants;
        return nodes.length >= 2 && nodes.length <= limit &&
          (!tournamentRoster || nodes.every(node => tournamentRoster.has(node)));
      }
      return nodes.length === (survivors?.size ?? event.entrants) &&
        (!survivors || nodes.every(node => survivors.has(node)));
    },
    canPrepareNext(nodes) {
      if (!this.hasNext) return false;
      if (active.mode === 1) return this.canStartRoster(nodes);
      const present = new Set(nodes);
      // An eliminated driver may still be viewing the last results. Start
      // remains gated until EA's lobby contains only the qualified drivers.
      return survivors && [...survivors].every(node => present.has(node));
    },
    reserveConversion(members, nodes) {
      const event = selection();
      if (event?.mode !== conversionMode || finish || !this.ready(members) ||
          members.length !== nodes.length + 1 || !this.canStartRoster(nodes) ||
          !nodes.every(node => peerNode.test(node)))
        throw Error('Conversion requires a prepared roster of two to sixteen drivers');
      return {index: cursor, preparation, planId: event.planId, current: event.rounds[cursor],
        attempt: ++sequence,
        conversion: {nodes: [...nodes].sort(), initialOfficer: nodes[randomInt(nodes.length)],
          laps: conversionLaps(event, nodes.length)}};
    },
    commitConversion(reservation, machines, assignments) {
      const event = selection();
      if (event?.mode !== conversionMode || reservation.planId !== event.planId ||
          reservation.preparation !== preparation || reservation.attempt !== sequence ||
          !Array.isArray(machines) || !conversionMachine(reservation, machines) ||
          !validConversionAssignments(assignments, machines.length))
        return false;
      active = event;
      pending = null;
      const grid = {...reservation, machines: [...machines], assignments: assignments.map(pair => [...pair])};
      start = {grid, attempt: reservation.attempt, nodes: new Set(reservation.conversion.nodes), lastTick: 0};
      return grid;
    },
    restartConversion(acceptedAttempt) {
      if (active?.mode !== conversionMode || !start?.grid || start.attempt !== acceptedAttempt ||
          sequence >= 0xffffffff)
        return null;
      const previousAttempt = start.attempt;
      const attempt = ++sequence;
      const grid = {...start.grid, attempt, previousAttempt};
      start = {...start, grid, attempt, lastTick: 0, departed: 0};
      return grid;
    },
    recordConversionStep(report) {
      if (active?.mode !== conversionMode || !start || report?.attempt !== start.attempt ||
          !Number.isInteger(report.tick) || report.tick <= 0 || report.tick > 0xffffffff ||
          (start.lastTick && report.tick !== start.lastTick + 1) || !Array.isArray(report.fines) ||
          report.fines.length >= start.nodes.size)
        return false;
      const departed = report.departed ?? 0;
      const previousDepartures = start.departed ?? 0;
      if (!Number.isInteger(departed) || departed < 0 || departed >= (1 << start.nodes.size) ||
          (departed & previousDepartures) !== previousDepartures)
        return false;
      const runners = new Set();
      const validMachine = value => Number.isInteger(value) && value >= 1 && value <= start.nodes.size;
      for (const fine of report.fines) {
        if (!fine || !validMachine(fine.officer) || !validMachine(fine.runner) ||
            fine.officer === fine.runner || runners.has(fine.runner)) return false;
        runners.add(fine.runner);
      }
      start.lastTick = report.tick;
      start.departed = departed;
      return true;
    },
    begin(members, nodes) {
      if (!this.ready(members)) throw Error('The event is still being prepared');
      if (finish) throw Error('The event round is already complete');
      const event = selection();
      if (!event) return null;
      if (event.mode === conversionMode)
        throw Error('Conversion requires a grid reservation before Start');
      const roster = new Set(nodes);
      if (!nodes.length || nodes.length > 16 || roster.size !== nodes.length ||
          !nodes.every(node => peerNode.test(node)))
        throw Error('Invalid roster for the native round');
      if (!this.canStartRoster(nodes))
        throw Error(event.mode === 1 ? 'Tournament requires the admitted drivers' :
          'Knockout requires the qualified native participants');
      if (pending) {
        active = pending;
        pending = null;
        cursor = 0;
      }
      start = {attempt: ++sequence, nodes: roster};
      if (active.mode === 1) tournamentRoster = roster;
      finish = null;
      return {index: cursor, preparation, planId: active.planId, current: active.rounds[cursor],
        attempt: start.attempt};
    },
    recordFinish(report) {
      if (!active || active.mode === conversionMode || !start || finish || !report || report.planId !== active.planId ||
          report.attempt !== start.attempt || report.index !== cursor)
        return false;
      const rows = report.rows;
      if (!Array.isArray(rows) || rows.length !== start.nodes.size)
        return false;
      const nodes = new Set();
      let previous = 0;
      for (const row of rows) {
        if (!row || !start.nodes.has(row.node) || nodes.has(row.node) ||
            !Number.isInteger(row.place) || row.place <= previous || row.place > 16 ||
            !Number.isInteger(row.laps) || row.laps < 1 || row.laps > 64 || row.laps !== rows[0].laps ||
            !Number.isInteger(row.finishTick) || row.finishTick < 1 || row.finishTick > 0xffffffff)
          return false;
        nodes.add(row.node);
        previous = row.place;
      }
      finish = rows.map(({node, place, laps, finishTick}) => ({node, place, laps, finishTick}));
      if (active.mode === 1) {
        for (const {node, place} of finish) {
          const points = tournamentPoints[place - 1] ?? 0;
          scores.set(node, (scores.get(node) ?? 0) + points);
        }
      }
      if (active.mode === 2)
        survivors = new Set(finish.slice(0, -1).map(row => row.node));
      return true;
    },
    advance(index) {
      if (!active || !finish || !Number.isInteger(index) || index !== cursor + 1 || index >= active.rounds.length)
        throw Error('Invalid native round transition');
      cursor = index;
      ++preparation;
      start = finish = null;
      prepared.clear();
      return active.rounds[cursor];
    },
    get selection() { return selection(); },
    get conversionAttempt() { return start?.grid ? start.attempt : undefined; },
    get preparationFrame() {
      const event = selection();
      return event && {...event, index: cursor, preparation};
    },
    get index() { return cursor; },
    get inSeries() { return (active?.rounds.length ?? 0) > 1; },
    get hasNext() { return Boolean(finish && active && cursor + 1 < active.rounds.length); },
    get seriesResult() {
      if (!finish || (active.mode !== 1 && active.mode !== 2)) return null;
      const result = {planId: active.planId, mode: active.mode, index: cursor,
        total: active.rounds.length, rows: finish};
      if (active.mode === 1) {
        result.standings = [...scores].map(([node, points]) => ({node, points}));
        result.standings.sort((a, b) => b.points - a.points || a.node.localeCompare(b.node));
      } else {
        result.eliminated = finish.at(-1).node;
        result.qualifiers = [...survivors];
      }
      return result;
    },
    retire(client) { prepared.delete(client); },
    clear() {
      pending = active = null;
      start = finish = null;
      survivors = null;
      tournamentRoster = null;
      cursor = 0;
      prepared.clear();
      scores.clear();
    },
  };
}

module.exports = {tag, wire, dedicatedSeriesCapacity, conversionMode, decodeFrame, encodeFrame, resolveRoomEvent, createRoomTrackState,
  supportsDedicatedRound, validConversionGrid, conversionMachine, validConversionAssignments};
