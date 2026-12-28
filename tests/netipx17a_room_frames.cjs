'use strict';

// The room control messages are separate from Windows IPX datagrams. Only the
// dedicated loopback fixture passes these frames to this handler.
const trafficRequest = 41;
const trafficResult = trafficRequest + 16;
const trafficState = trafficResult + 1;

function createRoomFrames(token, log, startHost = null,
                          {nativeOptions = false, lobbyTraffic = false, roomRestart = false, opponentNumber = false, ownerChanged = null} = {}) {
  const secret = Buffer.from(token, 'hex');
  if (secret.length !== 16 || token !== secret.toString('hex')) throw Error('Invalid room host key');
  let host;
  let starting = false;
  // The reservation outlives the IPX socket until the native HOST exits.
  let reservation = null;
  let creatorAdmitted = false;
  let trafficLevel = 0;
  let pendingTraffic;
  const roomState = (output, client, status) => output(client, Buffer.from([0x17, 0x41, 22, 0, status]));
  const publish = (output, peers, status) => {
    for (const client of peers.keys()) if (client !== host) roomState(output, client, status);
  };
  const panels = new Set();
  const publishTraffic = (output, client) => {
    if (lobbyTraffic) output(client, Buffer.from([0x17, 0x41, trafficState, 0, trafficLevel]));
  };
  return {
    publishTraffic,
    joinable: () => Boolean(host && creatorAdmitted && !starting),
    returnToLobby(peers, output) {
      if (!host || !starting) return;
      starting = false;
      pendingTraffic = undefined;
      publish(output, peers, 2);
      log({ event: 'room-controls-resumed' });
    },
    receive(client, packet, peers, output, beforeStart, beforeRestart) {
      if (packet[0] !== 0x17 || packet[1] !== 0x41) return false;
      const op = packet[2], id = packet[3], value = packet[4];
      const peer = peers.get(client);
      if (!peer) return true;
      if (startHost && op === 5 && packet.length === 5 && id && value === 0 && client !== host) {
        if (reservation) {
          roomState(output, client, reservation.creator === client && !host ? 1 : 2);
          return true;
        }
        const pending = { creator: client, node: peer.id };
        reservation = pending;
        creatorAdmitted = false;
        publish(output, peers, 1);
        log({ event: 'room-create-request', node: pending.node });
        Promise.resolve().then(() => startHost(pending.node)).catch(error => {
          log({ event: 'room-host-process-error', message: error.message });
        }).finally(() => {
          if (reservation !== pending) return;
          reservation = null;
          creatorAdmitted = false;
          host = undefined;
          starting = false;
          trafficLevel = 0;
          pendingTraffic = undefined;
          panels.clear();
          publish(output, peers, 0);
        });
      } else if (startHost && !host && op === 1 && packet.length === 5 && id && value === 0) {
        roomState(output, client, reservation ? 1 : 0);
      } else if (op === 0 && packet.length === 19 && !host &&
                 (!startHost || reservation) && secret.equals(packet.subarray(3))) {
        host = client;
        log({ event: 'room-host-bound', node: peer.id });
        if (startHost) publish(output, peers, 2);
        if (reservation) publishTraffic(output, reservation.creator);
      } else if (startHost && (op === 7 || roomRestart && op === 8 || op === 10) && client !== host && packet.length === 5 && id && value === 0) {
        if (!host || !starting) output(client, Buffer.from([0x17, 0x41, op + 16, id, 6]));
        else if (reservation?.creator !== client) output(client, Buffer.from([0x17, 0x41, op + 16, id, 1]));
        else {
          if (op === 8) beforeRestart?.(id, peer.id);
          output(host, Buffer.concat([packet, Buffer.from(peer.id, 'hex')]));
        }
        log({ event: op === 7 ? 'room-end-request' : op === 8 ? 'room-restart-request' : 'room-return-request', node: peer.id, id,
              creator: reservation?.creator === client });
      } else if (client !== host && packet.length === 5 && id &&
                 (op >= 1 && op <= 4 || nativeOptions && op >= 32 && op <= 39 ||
                  lobbyTraffic && op === trafficRequest || opponentNumber && op === 43 ||
                  nativeOptions && (op === 45 || op === 46))) {
        if (starting) output(client, Buffer.from([0x17, 0x41, 21, 0, 3]));
        else if (pendingTraffic && (op === 4 || op === trafficRequest && client === reservation?.creator)) {
          // Admit Start only after the dedicated HOST has answered and the
          // accepted level has been sent to all admitted clients on their WS.
          output(client, Buffer.from([0x17, 0x41, op + 16, id, 2]));
        } else if (host) {
          if (op === 4 && beforeStart && !beforeStart(host)) {
            output(client, Buffer.from([0x17, 0x41, op + 16, id, 2]));
            return true;
          }
          if (op === trafficRequest && client === reservation?.creator)
            pendingTraffic = { id, node: peer.id, value };
          panels.add(client);
          output(host, Buffer.concat([packet, Buffer.from(peer.id, 'hex')]));
          if (op !== 1) log({ event: 'room-request', node: peer.id, op, id, value });
        } else output(client, Buffer.from([0x17, 0x41, op + 16, id, 0]));
      } else if (client === host && packet.length === 11 && id &&
                 (op >= 17 && op <= 20 || (startHost && starting && (op === 23 || roomRestart && op === 24 || op === 26)) ||
                  nativeOptions && op >= 48 && op <= 56 || lobbyTraffic && op === trafficResult ||
                  opponentNumber && op === 59 || nativeOptions && (op === 61 || op === 62))) {
        const node = packet.subarray(5).toString('hex');
        if (op === trafficResult && pendingTraffic?.node === node && pendingTraffic.id === id) {
          if (pendingTraffic.value < 5 && value === (0x80 | pendingTraffic.value)) {
            trafficLevel = pendingTraffic.value;
            for (const member of peers.keys()) if (member !== host) publishTraffic(output, member);
            log({ event: 'room-traffic-confirmed', node, level: trafficLevel });
          }
          pendingTraffic = undefined;
        }
        const destination = [...peers].find(([, peer]) => peer.id === node)?.[0];
        // Authority comes from the authenticated native HOST's lobby poll,
        // never from a WebSocket's arrival order or its permanent relay ID.
        if (startHost && creatorAdmitted && !starting && reservation && destination &&
            destination !== host && destination !== reservation.creator && op === 17 &&
            [2, 4, 7, 8, 10].includes(value)) {
          const previous = reservation.node;
          reservation.creator = destination;
          reservation.node = node;
          pendingTraffic = undefined;
          ownerChanged?.(destination, node);
          log({event: 'room-owner-migrated', previous, node});
        }
        if (destination && destination !== host) output(destination, packet.subarray(0, 5));
        if (startHost && !creatorAdmitted && op === 17 && (value === 2 || value === 4)
            && destination === reservation?.creator) {
          creatorAdmitted = true;
          log({ event: 'room-creator-native-admission', node });
        }
        if (op !== 17 && op !== 56) log({ event: 'room-result', node, op: op - 16, id, value });
        if (op === 20 && value === 5 && !starting) {
          starting = true;
          for (const panel of panels) output(panel, Buffer.from([0x17, 0x41, 21, 0, 3]));
          log({ event: 'room-controls-stopped', panels: panels.size });
          panels.clear();
        }
      }
      return true;
    },
    allowNative(source, destination) {
      if (!startHost || !host || creatorAdmitted) return true;
      // Only the reserved creator can exchange EA discovery/Join with this
      // HOST until a live native roster confirms that the creator joined.
      return source === host ? destination === reservation?.creator
        : destination !== host || source === reservation?.creator;
    },
    close(client) {
      panels.delete(client);
      if (client === host) {
        host = undefined;
        starting = false;
        pendingTraffic = undefined;
        panels.clear();
      }
    },
  };
}

module.exports = { createRoomFrames };
