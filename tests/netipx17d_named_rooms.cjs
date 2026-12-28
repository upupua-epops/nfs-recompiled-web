'use strict';

const { receiveNativeVoice } = require('../experiments/netipx1/voice/native-voice-bridge.cjs');
const { randomBytes } = require('node:crypto');
const { performance } = require('node:perf_hooks');
const { createRoomFrames } = require('./netipx17a_room_frames.cjs');
const trackControl = require('../experiments/netipx1/voice/custom-track-room.cjs');

const tag = Buffer.from([0x17, 0x41]);
const servicePort = 0x0452;
const gamePort = 0x4000;

function isNative(packet, size, kind, source = gamePort, destination = gamePort) {
  return packet.length === 11 + size && packet.readUInt32BE(11) === kind &&
    packet.readUInt16BE(6) === source && packet.readUInt16BE(8) === destination;
}

function createNamedRooms(startHost, log, options = {}) {
  const { voice, directory = false, directCreate = false, playerCapacity = 16, trackCatalogue,
    conversion = false } = options;
  const rooms = new Map();
  const bySocket = new Map();
  const byNode = new Map();
  const byKey = new Map();
  const pending = new Map();
  const lastJoinSequence = new Map();
  const pingFrames = new WeakMap();
  const pingProfiles = new WeakMap();

  function reply(output, client, op, id, value) {
    output(client, Buffer.from([0x17, 0x41, op, id, value]));
  }

  function memberTable(room, peers) {
    return {
      get: client => room.members.has(client) ? peers.get(client) : undefined,
      *keys() {
        for (const client of room.members) if (peers.has(client)) yield client;
      },
      *[Symbol.iterator]() {
        for (const client of this.keys()) yield [client, peers.get(client)];
      },
    };
  }

  function attach(client, room) {
    bySocket.set(client, room);
    room.members.add(client);
  }

  function detach(client) {
    bySocket.get(client)?.frames.close(client);
    bySocket.get(client)?.event?.retire(client);
    voice?.leave(client);
    bySocket.get(client)?.members.delete(client);
    bySocket.delete(client);
    pending.delete(client);
    lastJoinSequence.delete(client);
    pingProfiles.delete(client);
  }

  function currentRoom(client) {
    const lease = pending.get(client);
    if (lease && performance.now() > lease.expires) detach(client);
    return bySocket.get(client);
  }

  function confirmNativeJoin(client, room, output) {
    const lease = pending.get(client);
    if (!lease?.response || !lease.profile || bySocket.get(client) !== room) return;
    pending.delete(client);
    if (room.event?.selection)
      output(client, trackControl.encodeFrame(trackControl.wire.prepare, room.event.preparationFrame));
  }

  function create(client, packet, peers, output) {
    const id = packet[3];
    const raw = packet.subarray(5);
    const name = raw.toString('latin1');
    const key = name.toLowerCase();
    if (!/^[A-Za-z0-9][A-Za-z0-9 _-]{0,10}$/.test(name) || name.trim() !== name) {
      reply(output, client, 25, id, 1);
      return;
    }
    const reason = currentRoom(client) ? 'already-in-room' : rooms.has(key) ? 'name-in-use'
      : rooms.size >= 2 ? 'room-capacity' : null;
    if (reason) {
      log({ event: 'room-create-rejected', room: name, node: peers.get(client).id, id, reason });
      reply(output, client, 25, id, 2);
      return;
    }
    const token = randomBytes(16).toString('hex');
    const room = { id: directory ? randomBytes(16).toString('hex') : undefined,
      name, creator: client, request: id, members: new Set(), admitted: false };
    if (trackCatalogue)
      room.event = trackControl.createRoomTrackState(trackCatalogue, {conversion});
    const closeRoom = () => {
      rooms.delete(key);
      byKey.delete(token);
      if (room.hostNode) byNode.delete(room.hostNode);
      for (const member of room.members) detach(member);
    };
    room.frames = createRoomFrames(token, row => {
      if (row.event === 'room-creator-native-admission') room.admitted = true;
      if (row.event === 'room-controls-stopped') voice?.startAccepted(room);
      log({ room: name, ...row });
    }, async owner => {
      try {
        await startHost(owner, { roomName: name, roomKey: token });
      } finally {
        // Let the per-room handler deliver the idle state before removing routes.
        setImmediate(closeRoom);
      }
    }, {...options, ownerChanged: client => {
      room.creator = client;
      voice?.ownerChanged(room);
    }});
    rooms.set(key, room);
    byKey.set(token, room);
    attach(client, room);
    room.frames.receive(client, packet.subarray(0, 5), memberTable(room, peers), output);
  }

  function joinable(room) {
    return Boolean(room?.host && room.admitted && (room.description || room.creatorReady) &&
      !room.trackStart && !room.event?.inSeries && room.frames.joinable() && room.members.size - 1 < playerCapacity);
  }

  function creatorReady(room, host, peers, output, source) {
    if (!directCreate || !room || room.host !== host || room.creatorReady || room.admitted ||
        !peers.has(room.creator) || bySocket.get(room.creator) !== room) return;
    room.creatorReady = true;
    output(room.creator, Buffer.concat([
      Buffer.from([0x17, 0x41, 27, room.request, 0]),
      Buffer.from(room.hostNode, 'hex'), Buffer.from(room.id, 'hex'),
    ]));
    log({event: 'created-room-accepting', room: room.name, id: room.id, host: room.hostNode,
      node: peers.get(room.creator).id, request: room.request, source});
  }

  function trackMembers(room, peers) {
    return [...room.members].filter(client => peers.has(client) && !pending.has(client));
  }

  function trackPlayerNodes(room, peers, members) {
    return members.filter(member => member !== room.host).map(member => peers.get(member).id);
  }

  function broadcastTrack(room, peers, output, op, data) {
    const packet = trackControl.encodeFrame(op, data);
    for (const member of trackMembers(room, peers)) output(member, packet);
  }

  function receiveTrackControl(client, packet, peers, output) {
    const room = currentRoom(client);
    if (!peers.has(client) || !room?.event || !room.admitted || pending.has(client))
      return;
    const message = trackControl.decodeFrame(packet);
    if (!message)
      return;
    const {propose, prepare, received, rejected, clear, finish, results, conversionRoster,
      conversionStep} = trackControl.wire;
    const broadcast = (op, data) => broadcastTrack(room, peers, output, op, data);
    try {
      if (message.op === propose && client === room.creator && !room.trackStart && room.frames.joinable()) {
        const spec = message.data;
        const entrants = trackMembers(room, peers).length - 1;
        if (spec?.mode === 2 && spec.entrants !== entrants)
          throw Error('Select one Knockout round fewer than the number of drivers');
        broadcast(prepare, room.event.propose(spec?.mode === 1 ? {...spec, entrants} : spec));
      }
      if (message.op === received)
        room.event.witness(client, message.data);
      if (message.op === conversionRoster && client === room.host && room.trackStart?.conversion) {
        const {id, node, conversion: grid} = room.trackStart;
        const {request, creator, attempt, planId, machines, assignments} = message.data ?? {};
        if (request === id && creator === node && attempt === grid.attempt && planId === grid.planId &&
            Array.isArray(machines) && trackControl.conversionMachine(grid, machines) &&
            trackControl.validConversionAssignments(assignments, machines.length)) {
          room.trackStart.conversionWitness = {machines, assignments};
        }
      }
      if (message.op === conversionStep && client === room.host && !room.frames.joinable() &&
          room.event.recordConversionStep(message.data))
        broadcast(conversionStep, message.data);
      if (message.op === finish && client === room.host && !room.frames.joinable() &&
          room.event.recordFinish(message.data)) {
        const series = room.event.seriesResult;
        if (series) broadcast(results, series);
        log({event: 'native-track-finish-accepted', room: room.name, planId: message.data.planId,
          attempt: message.data.attempt, index: message.data.index, players: message.data.rows.length});
      }
      if (message.op === rejected && !room.trackStart && client === room.host &&
          room.event.matchesPreparation(message.data)) {
        room.event.clear();
        broadcast(clear, {});
        output(room.creator, trackControl.encodeFrame(rejected, {message: message.data.message}));
      }
      if (message.op === clear && !room.trackStart && (client === room.host ||
          (client === room.creator && room.frames.joinable()))) {
        room.event.clear();
        broadcast(clear, {});
      }
    } catch (error) {
      output(client, trackControl.encodeFrame(rejected, {message: error.message}));
    }
  }

  return {
    publishPing(peers, output) {
      const now = performance.now();
      for (const room of rooms.values()) {
        if (!room.admitted || !room.host || !room.frames.joinable()) continue;
        const players = [...room.members].filter(client =>
          client !== room.host && !pending.has(client) && peers.has(client));
        const profiles = players.filter(client => pingProfiles.has(client));
        const frame = Buffer.alloc(3 + profiles.length * 14);
        frame.set([0x17, 0x43, profiles.length]);
        for (const [row, client] of profiles.entries()) {
          const offset = 3 + row * 14;
          const profile = pingProfiles.get(client);
          frame[offset] = profile.slot;
          profile.name.copy(frame, offset + 1);
          frame.writeUInt16BE(client.latency?.() ?? 0, offset + 12);
        }
        for (const client of players) client.probe?.();
        const signature = frame.toString('hex');
        for (const client of players) {
          const previous = pingFrames.get(client);
          if (!client.lobbyUi || (previous?.signature === signature && now - previous.at < 12000)) continue;
          output(client, frame);
          pingFrames.set(client, {signature, at: now});
        }
      }
    },
    listRooms(id) {
      return [...rooms.values()].filter(room => (!id || id === room.id) && joinable(room))
        .map(room => ({id: room.id, name: room.name, host: room.hostNode,
          attributes: room.description ?? [0, 0, 0, 0],
          humans: [...room.members].filter(socket => socket !== room.host && !pending.has(socket)).length,
          capacity: playerCapacity}));
    },
    receive(client, packet, peers, output) {
      if (trackCatalogue && packet.subarray(0, 2).equals(trackControl.tag)) {
        receiveTrackControl(client, packet, peers, output);
        return true;
      }
      if (voice && peers.has(client) && packet[0] === 0x17 && packet[1] === 0x42) {
        if (packet[2] === 16 || packet[2] === 17) {
          const room = bySocket.get(client);
          if (room?.host === client && receiveNativeVoice(voice, room, packet) && packet[2] === 16) {
            if (packet[3] === 2) {
              if (room.event?.selection) {
                const players = trackPlayerNodes(room, peers, trackMembers(room, peers));
                if (room.event.canPrepareNext(players)) {
                  room.event.advance(room.event.index + 1);
                  broadcastTrack(room, peers, output, trackControl.wire.prepare,
                    room.event.preparationFrame);
                  log({event: 'native-track-next-round', room: room.name,
                    planId: room.event.selection.planId, index: room.event.index});
                } else {
                  const result = room.event.seriesResult;
                  const completedPlan = result && result.index + 1 === result.total ? result.planId : undefined;
                  room.event.clear();
                  broadcastTrack(room, peers, output, trackControl.wire.clear, {completedPlan});
                }
              }
              room.frames.returnToLobby(memberTable(room, peers), output);
            }
            if (packet[3] === 5) {
              // The authenticated HOST witnessed EA remove this participant.
              // Release just this routing membership. A surviving race keeps
              // its HOST, reservation, and voice channel.
              const node = packet.subarray(6, 12).toString('hex');
              const departed = [...room.members].find(socket => socket !== client && peers.get(socket)?.id === node);
              if (departed) {
                detach(departed);
                reply(output, departed, 22, 0, 0);
                log({ event: 'room-member-retired', node, host: room.hostNode });
              }
            }
          }
        } else voice.receive(client, packet, output);
        return true;
      }
      if (!packet.subarray(0, 2).equals(tag)) return false;
      if (!peers.has(client)) return true;
      const op = packet[2], id = packet[3];
      if (op === 5 && id && packet[4] === 0) {
        create(client, packet, peers, output);
        return true;
      }
      if (op === 0 && packet.length === 19 && !currentRoom(client)) {
        const room = byKey.get(packet.subarray(3).toString('hex'));
        if (room && !room.host) {
          room.host = client;
          room.hostNode = peers.get(client).id;
          attach(client, room);
          byNode.set(room.hostNode, room);
          room.frames.receive(client, packet, memberTable(room, peers), output);
          const assignment = [Buffer.from([0x17, 0x41, 24, directCreate ? room.request : 0, 0]),
            Buffer.from(room.hostNode, 'hex')];
          if (directCreate) assignment.push(Buffer.from(room.id, 'hex'));
          output(room.creator, Buffer.concat(assignment));
        }
        return true;
      }
      const room = currentRoom(client);
      if (op === 28 && packet.length === 5 && id === 0 && packet[4] === 0) {
        creatorReady(room, client, peers, output, 'native-create');
        return true;
      }
      if (room) {
        let beforeStart;
        if (room.event?.selection && client === room.creator && id && packet.length === 5 && (op === 1 || op === 4)) {
          const members = trackMembers(room, peers);
          const nodes = trackPlayerNodes(room, peers, members);
          if (room.trackStart || !room.event.ready(members) || members.length !== room.members.size ||
              !room.event.canStartRoster(nodes)) {
            reply(output, client, op + 16, id, 2);
            return true;
          }
          if (op === 4) {
            beforeStart = host => {
              const request = {id, node: peers.get(client).id, members, nodes};
              if (room.event.selection.mode === trackControl.conversionMode) {
                if (host !== room.host || !members.includes(host)) return false;
                request.conversion = room.event.reserveConversion(members, nodes);
                // The HOST sees the exact grid before the existing native
                // Start request. Clients see it only after native acceptance.
                output(host, trackControl.encodeFrame(trackControl.wire.conversionStart,
                  {...request.conversion, request: id, creator: request.node}));
              }
              room.trackStart = request;
              return true;
            };
          }
        }
        if (client === room.host && op === 20 && packet.length === 11 &&
            room.trackStart?.id === id && room.trackStart.node === packet.subarray(5).toString('hex')) {
          const {members, nodes, conversion: grid, conversionWitness} = room.trackStart;
          room.trackStart = undefined;
          if (packet[4] === 5) {
            if (grid) {
              const committed = room.event.commitConversion(grid, conversionWitness?.machines, conversionWitness?.assignments);
              if (!committed) {
                log({event: 'conversion-grid-order-missing', room: room.name, attempt: grid.attempt});
                reply(output, room.creator, 20, id, 6);
                return true;
              }
              broadcastTrack(room, peers, output, trackControl.wire.round, committed);
            } else {
              const present = members.filter(member => room.members.has(member));
              const start = room.event.begin(present, nodes);
              broadcastTrack(room, peers, output, trackControl.wire.round, start);
            }
          }
        }
        if (client === room.host && op === 24 && packet.length === 11 && room.trackRestart?.id === id &&
            packet.subarray(5).toString('hex') === room.trackRestart.node) {
          const {attempt} = room.trackRestart;
          room.trackRestart = undefined;
          const restarted = packet[4] === 5 && room.event?.restartConversion(attempt);
          if (restarted) {
            // Queue the new Conversion attempt before releasing EA's accepted pause action.
            broadcastTrack(room, peers, output, trackControl.wire.round, restarted);
            log({event: 'conversion-restart-accepted', room: room.name, attempt: restarted.attempt});
          }
        }
        room.frames.receive(client, packet, memberTable(room, peers), output, beforeStart, (id, node) => {
          const attempt = room.event?.conversionAttempt;
          if (attempt) room.trackRestart = {id, node, attempt};
        });
        if (voice && client === room.host && op === 17 && id && packet.length === 11) {
          // The authenticated HOST answers the existing roster status poll.
          // Guests also need the accepted native Join before becoming eligible.
          const node = packet.subarray(5).toString('hex');
          const target = [...room.members].find(socket => socket !== room.host && peers.get(socket)?.id === node);
          if (target && room.admitted && !pending.has(target) &&
              [1, 2, 4, 7, 8, 9, 10].includes(packet[4])) voice.member(target, room, node, output);
          else if (target) voice.leave(target);
        }
      }
      else if (op === 1 && id && packet.length === 5) reply(output, client, 22, 0, 0);
      else if (op >= 2 && op <= 7 && id && packet.length === 5) reply(output, client, op + 16, id, 0);
      return true;
    },

    beforeNative(client, packet, peers, output) {
      // The authenticated socket already forwards EA's type-3 lobby profile
      // to this room's dedicated HOST. Read its row and name for display only.
      const profileRoom = bySocket.get(client);
      if (profileRoom && profileRoom.host !== client && profileRoom.hostNode &&
          isNative(packet, 106, 0xea646174) && packet[15] === 0xfe && packet[16] === 96 &&
          packet.readUInt32LE(21) === 3 &&
          packet.subarray(0, 6).toString('hex') === profileRoom.hostNode) {
        const slot = packet.readUInt32LE(25);
        if (slot < playerCapacity) {
          const name = Buffer.alloc(11);
          const bytes = packet.subarray(30, 41);
          bytes.copy(name, 0, 0, bytes.indexOf(0) < 0 ? 11 : bytes.indexOf(0));
          pingProfiles.set(client, {slot, name});
          const lease = pending.get(client);
          if (lease) {
            lease.profile = true;
            confirmNativeJoin(client, profileRoom, output);
          }
        }
      }
      const ownerRoom = directCreate ? currentRoom(client) : undefined;
      if (ownerRoom?.host === client && !ownerRoom.creatorReady && !ownerRoom.admitted &&
          peers.has(ownerRoom.creator) && isNative(packet, 66, 0x000208be, servicePort, servicePort) &&
          packet.subarray(0, 6).equals(Buffer.from('ffffffffffff', 'hex')) && packet[10] === 0 &&
          packet.subarray(67, 73).toString('hex') === ownerRoom.hostNode &&
          packet.readUInt16BE(73) === gamePort && packet.subarray(15, 22).toString('ascii') === 'EAGAME.') {
        creatorReady(ownerRoom, client, peers, output, 'sap');
      }
      if (!isNative(packet, 140, 0xea616464)) return;
      const node = peers.get(client)?.id;
      const destination = packet.subarray(0, 6).toString('hex');
      const room = byNode.get(destination);
      const attached = currentRoom(client);
      if (!node || !room?.admitted || (directory && !joinable(room) && attached !== room) ||
          (attached && attached !== room) ||
          packet.subarray(23, 29).toString('hex') !== destination ||
          packet.subarray(59, 65).toString('hex') !== node)
        return;
      const sequence = packet.readUInt32BE(15);
      if (attached && lastJoinSequence.get(client) === sequence) return;
      if (!attached) attach(client, room);
      // EA increments this native request number for each new Join from the
      // same game instance and the HOST echoes it in the response.
      lastJoinSequence.set(client, sequence);
      pending.set(client, { sequence, expires: performance.now() + 15000 });
      room.frames.publishTraffic(output, client);
    },

    allowNative(source, destination, packet, output) {
      const from = currentRoom(source);
      const to = currentRoom(destination);
      if (directory && source === from?.host && from === to && isNative(packet, 176, 0xea646563)) {
        const payload = packet.subarray(11);
        const label = payload.subarray(44, 76);
        const end = label.indexOf(0);
        if (payload.subarray(12, 18).toString('hex') === from.hostNode &&
            payload.readUInt16BE(18) === gamePort && end >= 1 &&
            label.subarray(0, end).toString('ascii') === from.name)
          from.description = Array.from(payload.subarray(76, 80));
      }
      if (from && from === to && from.host) {
        const allowed = from.frames.allowNative(source, destination);
        const lease = pending.get(destination);
        if (allowed && source === from.host && lease && isNative(packet, 36, 0xea727370)) {
          const sequence = packet.readUInt32BE(15);
          const status = packet.readUInt32BE(39);
          const matched = sequence === lease.sequence;
          log({ event: 'room-join-response', host: from.hostNode, sequence,
            requested: lease.sequence, status, matched });
          if (matched) {
            if (status === 1) {
              // The HOST can answer after the joining EA client has timed out.
              // Only that client's native lobby profile confirms admission.
              lease.response = true;
              lease.expires = performance.now() + 15000;
              confirmNativeJoin(destination, from, output);
            }
            else detach(destination);
          }
        }
        if (allowed && directory && source === from.host && destination !== from.host && !lease &&
            from.frames.joinable() && isNative(packet, 4, 0xea6f7574)) {
          // EA's HOST sends OUT to the retiring lobby peer. Forward it through
          // the existing route before releasing the associated reservation.
          queueMicrotask(() => {
            if (bySocket.get(destination) !== from || pending.has(destination)) return;
            detach(destination);
            log({event: 'room-lobby-member-retired', host: from.hostNode});
          });
        }
        return allowed;
      }
      if (!from && to?.admitted && destination === to.host)
        return isNative(packet, 4, 0x000108be, gamePort, servicePort) ||
          isNative(packet, 47, 0xea737276);
      if (!to && from?.admitted && source === from.host)
        return isNative(packet, 66, 0x000208be, servicePort, gamePort) ||
          isNative(packet, 176, 0xea646563);
      return false;
    },

    close(client) {
      const room = bySocket.get(client);
      if (room) {
        if (client === room.host) {
          byNode.delete(room.hostNode);
          room.host = undefined;
          room.description = undefined;
          room.creatorReady = false;
          room.admitted = false;
          voice?.closeRoom(room);
        }
      }
      detach(client);
    },
  };
}

module.exports = { createNamedRooms };
