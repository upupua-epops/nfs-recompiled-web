'use strict';

const { receiveNativeVoice } = require('../experiments/netipx1/voice/native-voice-bridge.cjs');
const { randomBytes } = require('node:crypto');
const { performance } = require('node:perf_hooks');
const { createRoomFrames } = require('./netipx17a_room_frames.cjs');

const tag = Buffer.from([0x17, 0x41]);
const servicePort = 0x0452;
const gamePort = 0x4000;

function isNative(packet, size, kind, source = gamePort, destination = gamePort) {
  return packet.length === 11 + size && packet.readUInt32BE(11) === kind &&
    packet.readUInt16BE(6) === source && packet.readUInt16BE(8) === destination;
}

function createNamedRooms(startHost, log, options = {}) {
  const { voice, directory = false, directCreate = false, playerCapacity = 16 } = options;
  const rooms = new Map();
  const bySocket = new Map();
  const byNode = new Map();
  const byKey = new Map();
  const pending = new Map();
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
    voice?.leave(client);
    bySocket.get(client)?.members.delete(client);
    bySocket.delete(client);
    pending.delete(client);
    pingProfiles.delete(client);
  }

  function currentRoom(client) {
    const lease = pending.get(client);
    if (lease && performance.now() > lease.expires) detach(client);
    return bySocket.get(client);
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
      room.frames.joinable() && room.members.size - 1 < playerCapacity);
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
      if (voice && peers.has(client) && packet[0] === 0x17 && packet[1] === 0x42) {
        if (packet[2] === 16 || packet[2] === 17) {
          const room = bySocket.get(client);
          if (room?.host === client && receiveNativeVoice(voice, room, packet) && packet[2] === 16) {
            if (packet[3] === 2) room.frames.returnToLobby(memberTable(room, peers), output);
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
        room.frames.receive(client, packet, memberTable(room, peers), output);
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
      if (!node || !room?.admitted || (directory && !joinable(room)) || currentRoom(client) ||
          packet.subarray(23, 29).toString('hex') !== destination ||
          packet.subarray(59, 65).toString('hex') !== node)
        return;
      attach(client, room);
      // EA increments this native request number for each new Join from the
      // same game instance and the HOST echoes it in the response.
      pending.set(client, { sequence: packet.readUInt32BE(15), expires: performance.now() + 15000 });
      room.frames.publishTraffic(output, client);
    },

    allowNative(source, destination, packet) {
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
            if (status === 1) pending.delete(destination);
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
