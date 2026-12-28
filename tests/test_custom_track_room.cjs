'use strict';

const assert = require('node:assert/strict');
const {test} = require('node:test');
const {wire, decodeFrame, encodeFrame, resolveRoomEvent, createRoomTrackState, supportsDedicatedRound, conversionMode,
  validConversionGrid, conversionMachine} =
  require('../experiments/netipx1/voice/custom-track-room.cjs');
const {createNamedRooms} = require('./netipx17d_named_rooms.cjs');

const stockRevision = 'a'.repeat(64);
const addonRevision = 'b'.repeat(64);
const catalogue = {schema: 1,
  originals: Array.from({length: 9}, (_, i) =>
    ({id: 'trk00' + i, revision: stockRevision, engineProfile: i})),
  addons: Array.from({length: 55}, (_, i) =>
    ({id: 'map-' + i, revision: addonRevision, engineProfile: 0, variants: ['mirror']})),
};
const stock = {id: 'trk008', revision: stockRevision, variants: 0};
const addon = {id: 'map-54', revision: addonRevision, variants: 2};
const event = {mode: 1, entrants: 8, rounds: [stock, addon, stock]};

test('events resolve stable identities and revisions, including catalogue position 64', () => {
  const plan = resolveRoomEvent(catalogue, event);
  assert.deepEqual(plan.rounds.map(entry => entry.row), [8, 63, 8]);
  assert.equal(plan.rounds[1].profile, 0);
  assert.deepEqual(decodeFrame(encodeFrame(wire.prepare, plan)), {op: wire.prepare, data: plan});
  assert.equal(decodeFrame(Buffer.alloc(8200)), null);
  assert.throws(() => resolveRoomEvent(catalogue, {...event, rounds: [{...addon, revision: stockRevision}, stock]}),
    /revision is incompatible/);
  assert.throws(() => resolveRoomEvent(catalogue, {...event, rounds: [{...addon, id: 'map-55'}, stock]}),
    /revision is incompatible/);
  assert.throws(() => resolveRoomEvent(catalogue, {...event, mode: 3, rounds: [addon]}),
    /selected variant/);
  assert.throws(() => resolveRoomEvent(catalogue, {...event, mode: 2, rounds: [addon]}),
    /Round count/);
  assert.equal(resolveRoomEvent(catalogue, {...event, mode: 2, rounds: Array(7).fill(addon)}).rounds.length, 7);
});

test('Conversion prepares the agreed circuit and chooses from the admitted roster', () => {
  const available = {...catalogue, addons: catalogue.addons.map(track =>
    track.id === addon.id ? {...track, variants: [...track.variants, 'pursuit']} : track)};
  const spec = {mode: conversionMode, entrants: 2, rounds: [addon]};
  assert.throws(() => createRoomTrackState(available).propose(spec), /not configured for Conversion/);
  assert.throws(() => resolveRoomEvent(catalogue, spec), /selected variant/);
  assert.throws(() => resolveRoomEvent(available, {...spec, laps: 0}), /Invalid lap count/);
  const defaults = [[2, 2], [4, 2], [5, 3], [8, 3], [9, 4], [16, 4]];
  for (const [count, laps] of defaults) {
    const room = createRoomTrackState(available, {conversion: true});
    const peers = Array.from({length: count + 1}, () => ({}));
    const nodes = Array.from({length: count}, (_, i) => (i + 1).toString(16).padStart(12, '0'));
    const plan = room.propose(spec);
    assert(!room.canStartRoster([nodes[0]]));
    assert(!room.canStartRoster([nodes[0], nodes[0]]));
    for (const peer of peers.slice(0, -1)) assert(room.witness(peer, plan));
    assert.throws(() => room.reserveConversion(peers, nodes), /requires a prepared roster/);
    assert(room.witness(peers.at(-1), plan));
    const discarded = room.reserveConversion(peers, nodes);
    const start = room.reserveConversion(peers, nodes);
    const assignments = nodes.map((_, i) => [6, i % 2 ? 59 : 65]);
    assert(!room.commitConversion(discarded, nodes, assignments));
    assert(!room.commitConversion(start, nodes.slice(1), assignments));
    assert(!room.commitConversion(start, nodes, assignments.slice(1)));
    assert(!room.commitConversion(start, nodes, nodes.map(() => [6, 256])));
    assert.deepEqual(room.commitConversion(start, nodes, assignments).assignments, assignments);
    assert.equal(start.current.row, 63);
    assert.equal(start.conversion.laps, laps);
    assert(nodes.includes(start.conversion.initialOfficer));
    assert(validConversionGrid(plan, start, plan.index, plan.preparation));
    assert(!validConversionGrid(plan, start, plan.index, plan.preparation + 1));
    assert(!validConversionGrid(plan, {...start, conversion: {...start.conversion, laps: 15}},
      plan.index, plan.preparation));
    const reversed = [...nodes].reverse();
    assert.equal(conversionMachine(start, reversed), reversed.indexOf(start.conversion.initialOfficer) + 1);
    assert.equal(conversionMachine(start, reversed.slice(1)), 0);
    assert.equal(conversionMachine(start, ['020000000000', ...reversed.slice(1)]), 0);
    assert(!room.recordFinish({...start, rows: []}));
    assert(room.recordConversionStep({attempt: start.attempt, tick: 512, fines: [], departed: 1 << (count - 1)}));
    assert(!room.recordConversionStep({attempt: start.attempt, tick: 513, fines: [], departed: 1 << count}));
    assert(!room.recordConversionStep({attempt: start.attempt, tick: 513, fines: [], departed: 0}));
    assert.equal(room.restartConversion(start.attempt - 1), null);
    const restarted = room.restartConversion(start.attempt);
    assert.equal(restarted.previousAttempt, start.attempt);
    assert.deepEqual(restarted.conversion, start.conversion);
    assert.deepEqual(restarted.machines, nodes);
    assert.deepEqual(restarted.assignments, assignments);
    assert(!room.recordConversionStep({attempt: start.attempt, tick: 513, fines: []}));
    assert(room.recordConversionStep({attempt: restarted.attempt, tick: 1, fines: []}));
  }
  const room = createRoomTrackState(available, {conversion: true});
  const plan = room.propose({...spec, laps: 7});
  const peers = [{}, {}, {}];
  for (const peer of peers) assert(room.witness(peer, plan));
  assert.equal(room.reserveConversion(peers, ['020000000001', '020000000002']).conversion.laps, 7);
});

test('the HOST checks live EA options against all verified files of the selected circuit', () => {
  const addon = {id: 'map-0', revision: addonRevision, engineProfile: 0,
    variants: ['mirror', 'pursuit'],
    headlessMaterials: {0: {entries: 178, unused: []}, 1: {entries: 176, unused: []}}};
  const available = {...catalogue, originals: [...catalogue.originals], addons: [addon]};
  const round = resolveRoomEvent(available, {mode: 0, entrants: 2,
    rounds: [{id: addon.id, revision: addon.revision, variants: 0}]}).rounds[0];
  assert(supportsDedicatedRound(available, round, 0, 0, false));
  assert(supportsDedicatedRound(available, round, 3, 2, false));
  assert(!supportsDedicatedRound(available, round, 3, 2, true));
  assert(!supportsDedicatedRound(available, round, 0, 1, false));
  assert(!supportsDedicatedRound(available, {...round, profile: 1}, 3, 2, false));
  assert(!supportsDedicatedRound(available, round, 0, 4, false));
  const original = available.originals[8] = {...available.originals[8],
    files: {'3tr08.hrz': {}, '3tr08n.hrz': {}, 'speedsr.bin': {}},
    headlessMaterials: {0: {entries: 278, unused: []}, 1: {entries: 278, unused: []}}};
  const empire = resolveRoomEvent(available, {mode: 0, entrants: 2,
    rounds: [{id: original.id, revision: original.revision, variants: 0}]}).rounds[0];
  assert(supportsDedicatedRound(available, empire, 0, 6, false));
  assert(!supportsDedicatedRound(available, empire, 0, 1, false));
  assert(!supportsDedicatedRound(available, empire, 0, 8, false));
});

test('a fixed schedule requires the current peers, survives a change of creator and rejects a stale proposal', () => {
  const room = createRoomTrackState(catalogue);
  const [host, creator, guest, otherGuest, rejoined] = [{}, {}, {}, {}, {}];
  const [guestNode, otherGuestNode, rejoinedNode] = ['020000000001', '020000000002', '020000000003'];
  const rows = [guestNode, otherGuestNode].map((node, index) => ({node, place: index + 1, laps: 2, finishTick: 8000 + index}));
  const plan = room.propose({...event, entrants: 3});
  assert(room.witness(host, plan));
  assert(room.witness(creator, plan));
  assert(!room.witness(guest, {...plan, planId: stockRevision}));
  assert.throws(() => room.begin([host, creator, guest, otherGuest], [guestNode, otherGuestNode]), /still being prepared/);
  assert(room.witness(guest, plan));
  assert(room.witness(otherGuest, plan));
  room.retire(creator);
  assert(room.canStartRoster([guestNode, otherGuestNode]));
  const first = room.begin([host, guest, otherGuest], [guestNode, otherGuestNode]);
  assert.equal(first.current.id, stock.id);
  assert.throws(() => room.advance(1), /Invalid native round transition/);
  const result = {planId: plan.planId, index: first.index, attempt: first.attempt, rows};
  assert(!room.recordFinish({...result, attempt: 0}));
  assert(!room.recordFinish({...result, rows: [rows[0], {...rows[1], node: rejoinedNode}]}));
  assert(!room.recordFinish({...result, rows: [rows[0], {...rows[1], finishTick: 0}]}));
  assert(room.recordFinish(result));
  assert(!room.recordFinish(result));
  assert.deepEqual(room.seriesResult.standings, [{node: guestNode, points: 30}, {node: otherGuestNode, points: 25}]);
  assert.throws(() => room.begin([host, guest, otherGuest], [guestNode, otherGuestNode]), /already complete/);
  assert.equal(room.advance(1).id, addon.id);
  assert.throws(() => room.advance(1), /Invalid native round transition/);
  assert(!room.ready([host, guest, rejoined]));
  const next = room.preparationFrame;
  assert.equal(next.planId, plan.planId);
  assert(!room.matchesPreparation(plan));
  assert(!room.witness(host, plan));
  assert(!room.witness(host, {...next, index: plan.index}));
  assert(!room.witness(host, {...next, preparation: plan.preparation}));
  assert(room.witness(host, next));
  assert(room.witness(guest, next));
  assert(room.witness(otherGuest, next));
  assert(room.witness(rejoined, next));
  assert(room.ready([host, guest, rejoined]));
  assert.throws(() => room.propose(event), /already active/);
  assert.throws(() => room.begin([host, guest, rejoined], [guestNode, rejoinedNode]), /Tournament requires the admitted drivers/);
  const second = room.begin([host, guest, otherGuest], [guestNode, otherGuestNode]);
  assert.equal(second.current.id, addon.id);
  assert(!room.recordFinish({...result, attempt: second.attempt}));
  assert(room.recordFinish({...result, index: second.index, attempt: second.attempt}));
  assert.deepEqual(room.seriesResult.standings, [{node: guestNode, points: 60},
    {node: otherGuestNode, points: 50}]);
  assert.equal(room.advance(2).id, stock.id);
  room.clear();
  assert.equal(room.selection, null);
  assert.equal(room.seriesResult, null);
  assert(room.ready([host, guest]));
  const repeated = room.propose({...event, entrants: 3});
  assert.equal(repeated.planId, plan.planId);
  assert.equal(repeated.index, plan.index);
  assert(!room.witness(host, plan));
  assert(room.witness(host, repeated));
});

test('Tournament retains points and advances with the remaining admitted drivers', () => {
  const room = createRoomTrackState(catalogue);
  const [first, second, third, departed, replacement] = Array.from({length: 5}, (_, index) =>
    (index + 1).toString(16).padStart(12, '0'));
  const drivers = [first, second, third, departed];
  room.propose({...event, entrants: 4});
  assert(!room.canStartRoster([first]));
  assert(!room.canStartRoster([...drivers, replacement]));
  const row = (node, index) => ({node, place: index + 1, laps: 2, finishTick: 7000 + index});
  assert(room.recordFinish({...room.begin([], drivers), rows: [departed, first, second, third].map(row)}));
  assert(room.canPrepareNext([first, second, third]));
  assert(!room.canPrepareNext([first, second, third, replacement]));
  room.advance(1);
  assert(room.recordFinish({...room.begin([], [first, second, third]), rows: [first, second, third].map(row)}));
  assert.deepEqual(room.seriesResult.standings, [
    {node: first, points: 55}, {node: second, points: 45}, {node: third, points: 36}, {node: departed, points: 30},
  ]);
  assert(!room.canPrepareNext([first, departed]));
  assert(room.canPrepareNext([first, second]));
});

test('the expanded Tournament awards points to the eight positions in the EA table', () => {
  const room = createRoomTrackState(catalogue);
  room.propose({...event, entrants: 16});
  const nodes = Array.from({length: 16}, (_, index) => (index + 1).toString(16).padStart(12, '0'));
  const start = room.begin([], nodes);
  const rows = nodes.map((node, index) => ({node, place: index + 1, laps: 2, finishTick: 7000 + index}));
  assert(room.recordFinish({...start, rows}));
  assert.deepEqual(room.seriesResult.standings.map(row => row.points),
    [30, 25, 20, 16, 12, 8, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0]);
});

test('a Tournament published by a lone creator starts with the first admitted grid', () => {
  const room = createRoomTrackState(catalogue);
  const plan = room.propose({...event, entrants: 1});
  const creator = {};
  const host = {};
  const guest = {};
  const driver = '020000000001';
  const invited = '020000000002';
  assert(room.witness(creator, plan));
  assert(room.witness(host, plan));
  assert(!room.canStartRoster([driver]));
  assert.throws(() => room.begin([host, creator], [driver]), /admitted drivers/);
  assert.throws(() => room.begin([host, creator, guest], [driver, invited]), /still being prepared/);
  assert(room.witness(guest, plan));
  assert(room.canStartRoster([driver, invited]));
  assert(!room.canStartRoster(Array.from({length: 8}, (_, i) => (i + 1).toString(16).padStart(12, '0'))));
  const round = room.begin([host, creator, guest], [driver, invited]);
  assert.equal(round.planId, plan.planId);
  assert.equal(round.current.id, stock.id);
  assert(!room.canStartRoster([driver, '020000000003']));
  assert.throws(() => resolveRoomEvent(catalogue, {mode: 2, entrants: 1, rounds: [stock]}),
    /Invalid event plan/);
});

test('Knockout advances only the participants qualified by the native classification', () => {
  const room = createRoomTrackState(catalogue);
  room.propose({mode: 2, entrants: 3, rounds: [addon, stock]});
  const [first, second, last] = ['000000000001', '000000000002', '000000000003'];
  assert.throws(() => room.begin([], [first, second]), /qualified native participants/);
  const start = room.begin([], [first, second, last]);
  const row = (node, place) => ({node, place, laps: 2, finishTick: 7000 + place});
  assert(room.recordFinish({...start, rows: [row(second, 1), row(first, 2), row(last, 3)]}));
  assert.equal(room.seriesResult.eliminated, last);
  assert.deepEqual(room.seriesResult.qualifiers, [second, first]);
  assert(room.canPrepareNext([first, second, last]));
  assert(!room.canPrepareNext([first, last]));
  room.advance(1);
  assert(!room.canStartRoster([first, second, last]));
  assert(room.canStartRoster([first, second]));
  assert.throws(() => room.begin([], [first, last]), /qualified native participants/);
  assert.throws(() => room.begin([], [first]), /qualified native participants/);
  const next = room.begin([], [first, second]);
  assert(room.recordFinish({...next, rows: [row(first, 1), row(second, 2)]}));
  assert.equal(room.seriesResult.eliminated, second);
  assert.deepEqual(room.seriesResult.qualifiers, [first]);
  assert.equal(room.hasNext, false);
});

test('a full Knockout bracket resolves fifteen mixed rounds and never readmits an eliminated node', () => {
  const room = createRoomTrackState(catalogue);
  const rounds = Array.from({length: 15}, (_, index) => index % 2 ? stock : addon);
  const entrants = Array.from({length: 16}, (_, index) => (index + 1).toString(16).padStart(12, '0'));
  const host = {};
  let remaining = entrants;
  room.propose({mode: 2, entrants: entrants.length, rounds});
  for (const [index, expected] of rounds.entries()) {
    const preparation = room.preparationFrame;
    assert.equal(preparation.index, index);
    assert(!room.ready([host]));
    assert(room.witness(host, preparation));
    const start = room.begin([host], remaining);
    assert.equal(start.current.id, expected.id);
    const rows = remaining.map((node, place) => ({node, place: place + 1, laps: 2, finishTick: 7000 + place}));
    assert(room.recordFinish({...start, rows}));
    const eliminated = remaining.at(-1);
    remaining = remaining.slice(0, -1);
    assert.equal(room.seriesResult.eliminated, eliminated);
    assert.deepEqual(room.seriesResult.qualifiers, remaining);
    if (index + 1 < rounds.length) {
      assert(room.canPrepareNext(remaining));
      room.advance(index + 1);
      assert(!room.witness(host, preparation));
      assert(!room.canStartRoster([...remaining.slice(1), eliminated]));
    }
  }
  assert.deepEqual(remaining, [entrants[0]]);
  assert(!room.hasNext);
});

test('a named room gates native Start on asset preparation while preserving the original Start packet', async () => {
  const single = {mode: 0, entrants: 2, rounds: [addon]};
  let launch;
  const messages = [];
  const peers = new Map([['creator', {id: '020000000001'}], ['host', {id: '020000000002'}]]);
  const rooms = createNamedRooms((_, options) => {
    launch = options;
    return new Promise(() => {});
  }, () => {}, {trackCatalogue: catalogue});
  const send = (client, packet) => rooms.receive(client, packet, peers, (target, output) =>
    messages.push({target, output}));
  send('creator', Buffer.from([0x17, 0x41, 5, 1, 0, ...Buffer.from('Test')]));
  await new Promise(setImmediate);
  send('host', Buffer.from([0x17, 0x41, 0, ...Buffer.from(launch.roomKey, 'hex')]));
  const creatorNode = Buffer.from(peers.get('creator').id, 'hex');
  send('host', Buffer.from([0x17, 0x41, 17, 2, 4, ...creatorNode]));
  send('creator', encodeFrame(wire.propose, event));
  const solo = messages.filter(message => decodeFrame(message.output)?.op === wire.prepare);
  assert.deepEqual(solo.map(message => message.target), ['creator', 'host']);
  for (const {target, output} of solo) {
    const plan = decodeFrame(output).data;
    assert.equal(plan.entrants, 1);
    assert.equal(plan.mode, 1);
    assert.deepEqual(plan.rounds.map(round => round.id), event.rounds.map(round => round.id));
    send(target, encodeFrame(wire.received, plan));
  }
  send('creator', Buffer.from([0x17, 0x41, 4, 2, 0]));
  assert.deepEqual(messages.at(-1), {target: 'creator', output: Buffer.from([0x17, 0x41, 20, 2, 2])});
  messages.length = 0;
  send('host', encodeFrame(wire.propose, single));
  assert(!messages.some(message => decodeFrame(message.output)?.op === wire.prepare));
  send('creator', encodeFrame(wire.propose, single));
  const prepared = messages.filter(message => decodeFrame(message.output)?.op === wire.prepare);
  assert.deepEqual(prepared.map(message => message.target), ['creator', 'host']);
  const {planId, index, preparation} = decodeFrame(prepared[0].output).data;
  const receipt = {planId, index, preparation};
  send('creator', encodeFrame(wire.received, receipt));
  const start = Buffer.from([0x17, 0x41, 4, 3, 0]);
  send('creator', start);
  assert.deepEqual(messages.at(-1), {target: 'creator', output: Buffer.from([0x17, 0x41, 20, 3, 2])});
  send('host', encodeFrame(wire.received, receipt));
  send('creator', start);
  assert.deepEqual(messages.at(-1), {target: 'host', output: Buffer.concat([start, creatorNode])});
  const accepted = Buffer.from([0x17, 0x41, 20, 3, 5, ...creatorNode]);
  send('creator', accepted);
  assert(!messages.some(message => decodeFrame(message.output)?.op === wire.round));
  send('host', accepted);
  const roundAt = messages.findIndex(message => message.target === 'creator' &&
    decodeFrame(message.output)?.op === wire.round);
  const startAt = messages.findIndex(message => message.target === 'creator' &&
    message.output.equals(accepted.subarray(0, 5)));
  assert(roundAt >= 0 && roundAt < startAt);
  assert.deepEqual(decodeFrame(messages[roundAt].output).data.current, decodeFrame(prepared[0].output).data.rounds[0]);
});

test('the dedicated HOST receives its Conversion grid before native Start is forwarded', async () => {
  const sockets = Object.fromEntries(['creator', 'guest', 'host', 'other'].map(name => [name, {name}]));
  const peers = new Map(Object.values(sockets).map((socket, index) =>
    [socket, {id: `02000000000${index + 1}`}]));
  const identity = name => peers.get(sockets[name]).id;
  const node = name => Buffer.from(identity(name), 'hex');
  const sent = [];
  const output = (socket, frame) => sent.push({socket: socket.name, frame});
  let launch;
  const rooms = createNamedRooms((_, options) => {
    launch = options;
    return new Promise(() => {});
  }, () => {}, {trackCatalogue: catalogue, conversion: true, lobbyTraffic: true, roomRestart: true});
  const receive = (name, frame) => rooms.receive(sockets[name], frame, peers, output);
  const control = (op, id, value, suffix = []) => Buffer.from([0x17, 0x41, op, id, value, ...suffix]);
  const datagram = (length, kind, destination) => {
    const packet = Buffer.alloc(11 + length);
    node(destination).copy(packet);
    packet.writeUInt16BE(0x4000, 6);
    packet.writeUInt16BE(0x4000, 8);
    packet.writeUInt32BE(kind, 11);
    return packet;
  };
  receive('creator', control(5, 1, 0, Buffer.from('Conversion')));
  await new Promise(setImmediate);
  receive('host', Buffer.from([0x17, 0x41, 0, ...Buffer.from(launch.roomKey, 'hex')]));
  receive('host', control(17, 1, 2, node('creator')));
  receive('creator', encodeFrame(wire.propose, {mode: conversionMode, entrants: 2, rounds: [stock]}));
  const join = datagram(140, 0xea616464, 'host');
  join.writeUInt32BE(1, 15);
  node('host').copy(join, 23);
  node('guest').copy(join, 59);
  rooms.beforeNative(sockets.guest, join, peers, output);
  const acceptedJoin = datagram(36, 0xea727370, 'guest');
  acceptedJoin.writeUInt32BE(1, 15);
  acceptedJoin.writeUInt32BE(1, 39);
  assert(rooms.allowNative(sockets.host, sockets.guest, acceptedJoin, output));
  const profile = datagram(106, 0xea646174, 'host');
  profile[15] = 0xfe;
  profile[16] = 96;
  profile.writeUInt32LE(3, 21);
  rooms.beforeNative(sockets.guest, profile, peers, output);
  const preparations = sent.filter(({frame}) => decodeFrame(frame)?.op === wire.prepare);
  assert.deepEqual(preparations.map(({socket}) => socket), ['creator', 'host', 'guest']);
  for (const {socket, frame} of preparations)
    receive(socket, encodeFrame(wire.received, decodeFrame(frame).data));

  receive('creator', control(41, 2, 4));
  receive('creator', control(4, 3, 0));
  assert.deepEqual(sent.at(-1), {socket: 'creator', frame: control(20, 3, 2)});
  assert(!sent.some(({frame}) => decodeFrame(frame)?.op === wire.conversionStart));
  receive('host', control(57, 2, 0x84, node('creator')));

  receive('creator', control(4, 4, 0));
  const initial = decodeFrame(sent.at(-2).frame);
  assert.equal(sent.at(-2).socket, 'host');
  assert.equal(initial.op, wire.conversionStart);
  assert.deepEqual(sent.at(-1), {socket: 'host', frame: control(4, 4, 0, node('creator'))});
  assert(!sent.some(({frame}) => decodeFrame(frame)?.op === wire.round));
  receive('host', control(20, 4, 6, node('creator')));
  assert(!sent.some(({frame}) => decodeFrame(frame)?.op === wire.round));

  receive('creator', control(4, 5, 0));
  const {creator, request, ...reserved} = decodeFrame(sent.at(-2).frame).data;
  assert.equal(request, 5);
  assert.equal(creator, identity('creator'));
  assert(reserved.attempt > initial.data.attempt);
  assert.deepEqual(reserved.conversion.nodes, ['creator', 'guest'].map(identity));
  assert(reserved.conversion.nodes.includes(reserved.conversion.initialOfficer));
  assert.equal(reserved.conversion.laps, 2);
  receive('guest', control(20, 5, 5, node('creator')));
  assert(!sent.some(({frame}) => decodeFrame(frame)?.op === wire.round));
  const machines = [...reserved.conversion.nodes].reverse();
  const assignments = [[6, 59], [38, 62]];
  const witness = {creator, request, attempt: reserved.attempt, planId: reserved.planId, machines, assignments};
  receive('host', encodeFrame(wire.conversionRoster, witness));
  receive('guest', encodeFrame(wire.conversionRoster, {...witness, assignments: [...assignments].reverse()}));
  receive('host', encodeFrame(wire.conversionRoster, {...witness, assignments: [[6, 256], [38, 62]]}));
  receive('host', control(20, 5, 5, node('creator')));
  const rounds = sent.filter(({frame}) => decodeFrame(frame)?.op === wire.round);
  assert.deepEqual(rounds.map(({socket}) => socket), ['creator', 'host', 'guest']);
  for (const {frame} of rounds) assert.deepEqual(decodeFrame(frame).data, {...reserved, machines, assignments});
  const nativeReply = sent.findIndex(({socket, frame}) => socket === 'creator' && frame.equals(control(20, 5, 5)));
  assert(nativeReply > sent.indexOf(rounds.at(-1)));

  const step = {attempt: reserved.attempt, tick: 512, fines: []};
  receive('guest', encodeFrame(wire.conversionStep, step));
  receive('host', encodeFrame(wire.conversionStep, {...step, attempt: initial.data.attempt}));
  assert(!sent.some(({frame}) => decodeFrame(frame)?.op === wire.conversionStep));
  receive('host', encodeFrame(wire.conversionStep, step));
  receive('host', encodeFrame(wire.conversionStep, step));
  receive('host', encodeFrame(wire.conversionStep, {...step, tick: 514}));
  receive('host', encodeFrame(wire.conversionStep, {...step, tick: 513, fines: [{officer: 2, runner: 2}]}));
  const next = {...step, tick: 513, fines: [{officer: 2, runner: 1}]};
  receive('host', encodeFrame(wire.conversionStep, next));
  const steps = sent.filter(({frame}) => decodeFrame(frame)?.op === wire.conversionStep);
  assert.deepEqual(steps.map(({socket}) => socket), ['creator','host','guest','creator','host','guest']);
  assert.deepEqual(steps.map(({frame}) => decodeFrame(frame).data), [step, step, step, next, next, next]);

  const announcedRounds = () => sent.filter(({frame}) => decodeFrame(frame)?.op === wire.round);
  receive('host', control(24, 12, 5, node('creator')));
  receive('guest', control(8, 12, 0));
  assert.equal(announcedRounds().length, 3);
  receive('creator', control(8, 13, 0));
  assert.deepEqual(sent.at(-1), {socket: 'host', frame: control(8, 13, 0, node('creator'))});
  receive('host', control(24, 13, 6, node('creator')));
  receive('host', control(24, 13, 5, node('creator')));
  assert.equal(announcedRounds().length, 3);
  receive('creator', control(8, 14, 0));
  receive('host', control(24, 14, 5, node('creator')));
  const restarted = announcedRounds().slice(3);
  assert.deepEqual(restarted.map(({socket}) => socket), ['creator','host','guest']);
  for (const {frame} of restarted) assert.deepEqual(decodeFrame(frame).data,
    {...reserved, machines, assignments, attempt: reserved.attempt + 1, previousAttempt: reserved.attempt});
  assert.deepEqual(sent.at(-1), {socket: 'creator', frame: control(24, 14, 5)});
});
