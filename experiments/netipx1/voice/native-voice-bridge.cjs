'use strict';

const header = [0x17, 0x42, 16];
const phases = new Set([1, 2, 3, 4, 5, 6]);
const validKind = (phase, kind) => phase === 1 ? kind >= 0 && kind <= 2 : kind === (phase === 6 ? 2 : 0);
const positionOp = 17;
const sampleHeaderSize = 20;
const positionSize = 18;

function attachNativeVoice(runtime, send) {
  let current, latest = 0;
  function flush() {
    if (current.rows.length !== current.count) return;
    const packet = Buffer.alloc(6 + 7 * current.count);
    packet.set([...header, current.phase, current.kind, current.count]);
    for (const [index, row] of current.rows.entries()) {
      const offset = 6 + 7 * index;
      packet.writeUInt32BE(row.high, offset);
      packet.writeUInt16BE(row.low, offset + 4);
      packet[offset + 6] = row.role;
    }
    send(packet);
    current = undefined;
  }
  runtime.beginNativeVoice = (batch, phase, kind, count) => {
    batch >>>= 0;
    if (batch <= latest || !phases.has(phase) || !validKind(phase, kind) ||
        !Number.isInteger(count) || count < 0 || count > 16) return;
    latest = batch;
    current = { batch, phase, kind, count, rows: [] };
    flush();
  };
  runtime.appendNativeVoice = (batch, high, low, role) => {
    if (!current || (batch >>> 0) !== current.batch || !Number.isInteger(role) || role < 0 || role > 2) return;
    current.rows.push({ high: high >>> 0, low: low & 0xffff, role });
    flush();
  };
  let position, latestPosition = 0;
  function flushPositions() {
    if (position.count !== position.written) return;
    send(position.packet);
    position = undefined;
  }
  runtime.beginVoicePositions = (seq, tick, at, count) => {
    seq >>>= 0;
    if (seq <= latestPosition || !Number.isFinite(at) || !Number.isInteger(count) || count < 0 || count > 16)
      return;
    latestPosition = seq;
    const packet = Buffer.alloc(sampleHeaderSize + positionSize * count);
    packet.set([0x17, 0x42, positionOp, count]);
    packet.writeUInt32BE(seq, 4);
    packet.writeUInt32BE(tick >>> 0, 8);
    packet.writeDoubleBE(at, 12);
    position = { seq, count, packet, written: 0 };
    flushPositions();
  };
  runtime.appendVoicePosition = (seq, high, low, x, y, z) => {
    if (!position || (seq >>> 0) !== position.seq || ![x, y, z].every(Number.isFinite)) return;
    const offset = sampleHeaderSize + position.written++ * positionSize;
    position.packet.writeUInt32BE(high >>> 0, offset);
    position.packet.writeUInt16BE(low & 0xffff, offset + 4);
    position.packet.writeFloatBE(x, offset + 6);
    position.packet.writeFloatBE(y, offset + 10);
    position.packet.writeFloatBE(z, offset + 14);
    flushPositions();
  };
}

function receivePositions(voice, room, packet) {
  const count = packet[3];
  if (packet.length < sampleHeaderSize || count > 16 || packet.length !== sampleHeaderSize + positionSize * count)
    return false;
  const seq = packet.readUInt32BE(4), tick = packet.readUInt32BE(8), measuredAt = packet.readDoubleBE(12);
  if (!seq || !Number.isFinite(measuredAt)) return false;
  const rows = [];
  for (let index = 0; index < count; index++) {
    const offset = sampleHeaderSize + positionSize * index;
    const node = packet.subarray(offset, offset + 6).toString('hex');
    const xyz = [6, 10, 14].map(delta => packet.readFloatBE(offset + delta));
    if (node === '000000000000' || !xyz.every(Number.isFinite) || rows.some(row => row.node === node)) return false;
    rows.push({ node, xyz });
  }
  return voice.racePositions(room, { seq, tick, measuredAt, rows });
}

// Call only after the named-room relay has authenticated the sending HOST.
function receiveNativeVoice(voice, room, packet) {
  if (packet[0] === 0x17 && packet[1] === 0x42 && packet[2] === positionOp)
    return receivePositions(voice, room, packet);
  const phase = packet[3], kind = packet[4], count = packet[5];
  if (!packet.subarray(0, 3).equals(Buffer.from(header)) || !phases.has(phase) ||
      count > 16 || packet.length !== 6 + count * 7 || !validKind(phase, kind))
    return false;
  const roster = [];
  for (let i = 0; i < count; i++) {
    const offset = 6 + i * 7;
    const node = packet.subarray(offset, offset + 6).toString('hex');
    const role = packet[offset + 6];
    if (node === '000000000000' || roster.some(entry => entry.node === node) ||
        (kind === 0 ? role !== 0 : role !== 1 && role !== 2))
      return false;
    roster.push({ node, role: ['driver', 'runner', 'interceptor'][role] });
  }
  if (phase === 1) return voice.raceConfirmed(room, ['normal', 'pursuit', 'conversion'][kind], roster);
  if (phase === 6) return voice.raceRoles(room, roster);
  const nodes = roster.map(row => row.node);
  if (phase === 2) return voice.lobbyConfirmed(room, nodes);
  if (phase === 3) return voice.racePresence(room, nodes);
  if (phase === 5) return count === 1 && voice.raceRetired(room, nodes[0]);
  if (count !== 0) return false;
  voice.closeRoom(room);
  return true;
}

module.exports = { attachNativeVoice, receiveNativeVoice };
