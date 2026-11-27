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
  const { voice } = options;
  const rooms = new Map();
  const bySocket = new Map();
  const byNode = new Map();
  const byKey = new Map();
  const pending = new Map();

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
    const room = { creator: client, members: new Set(), admitted: false };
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
    }, options);
    rooms.set(key, room);
    byKey.set(token, room);
    attach(client, room);
    room.frames.receive(client, packet.subarray(0, 5), memberTable(room, peers), output);
  }

  return {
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
          output(room.creator, Buffer.concat([Buffer.from([0x17, 0x41, 24, 0, 0]),
            Buffer.from(room.hostNode, 'hex')]));
        }
        return true;
      }
      const room = currentRoom(client);
      if (room) {
        room.frames.receive(client, packet, memberTable(room, peers), output);
        if (voice && client === room.host && op === 17 && id && packet.length === 11) {
          // The authenticated HOST answers the existing roster status poll.
          // Guests also need the accepted native Join before becoming eligible.
          const node = packet.subarray(5).toString('hex');
          const target = [...room.members].find(socket => socket !== room.host && peers.get(socket)?.id === node);
          if (target && room.admitted && !pending.has(target) &&
              [1, 2, 4, 7, 8, 9].includes(packet[4])) voice.member(target, room, node, output);
          else if (target) voice.leave(target);
        }
      }
      else if (op === 1 && id && packet.length === 5) reply(output, client, 22, 0, 0);
      else if (op >= 2 && op <= 7 && id && packet.length === 5) reply(output, client, op + 16, id, 0);
      return true;
    },

    beforeNative(client, packet, peers, output) {
      if (!isNative(packet, 140, 0xea616464)) return;
      const node = peers.get(client)?.id;
      const destination = packet.subarray(0, 6).toString('hex');
      const room = byNode.get(destination);
      if (!node || !room?.admitted || currentRoom(client) ||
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
          room.admitted = false;
          voice?.closeRoom(room);
        }
      }
      detach(client);
    },
  };
}

module.exports = { createNamedRooms };
