'use strict';

// Laboratory participant for the stock Corvette Client-Server fixture.
// Reference: 51453e, 51c7c0/4f4780, 4a68d0, 4a6a10, and 4c60c0.
const {performance} = require('node:perf_hooks');
const {createHash} = require('node:crypto');

const gamePort = 0x4000;
const sapPort = 0x0452;
const broadcast = Buffer.alloc(6, 0xff);
// 4c6485 primes the per-player ring with four neutral entries before phase 6.
const initialInputEntries = 4;
const dataPrefix = Buffer.from('ea646174', 'hex');
const clock = () => performance.timeOrigin + performance.now();

function checksum(bytes) {
  let crc = 0xfbea;
  for (const byte of bytes) {
    crc ^= byte;
    for (let bit = 0; bit < 8; bit++) crc = (crc >>> 1) ^ ((crc & 1) ? 0xa001 : 0);
  }
  return crc;
}

function encode(payload, sequence, lastReceived) {
  const frame = Buffer.alloc(10 + payload.length);
  dataPrefix.copy(frame);
  frame[4] = 0xfe;
  frame[5] = payload.length;
  frame[6] = sequence;
  frame[7] = lastReceived;
  payload.copy(frame, 10);
  frame.writeUInt16BE(checksum(frame.subarray(4)), 8);
  return frame;
}

function decode(frame) {
  if (frame.length < 10 || !frame.subarray(0, 4).equals(dataPrefix) ||
      frame[4] !== 0xfe || frame[5] !== frame.length - 10) throw Error('invalid EA frame');
  const body = Buffer.from(frame.subarray(4));
  const received = body.readUInt16BE(4);
  body.writeUInt16BE(0, 4);
  if (checksum(body) !== received) throw Error('invalid EA checksum');
  return {sequence: frame[6], ack: frame[7], payload: frame.subarray(10)};
}

function connectRequest(host, own) {
  const bytes = Buffer.alloc(140);
  bytes.set([0xea, 0x61, 0x64, 0x64]);
  bytes.writeUInt32BE(1, 4);
  host.copy(bytes, 12);
  bytes.writeUInt16BE(gamePort, 18);
  own.copy(bytes, 48);
  bytes.writeUInt16BE(gamePort, 54);
  bytes.write('ME.1', 136, 'ascii');
  return bytes;
}

// Local stock-car profile fields verified against 8C. No session IDs,
// addresses, readiness, sequence numbers or timed messages come from a trace.
function playerRecord(slot, name, ready) {
  const record = Buffer.alloc(96);
  record.writeUInt32LE(3);
  record.writeUInt32LE(slot, 4);
  record[8] = Number(ready);
  record.write(name, 9, 11, 'ascii');
  record[20] = 1;
  record[21] = 1;
  record[25] = 19;
  record.write('Chevrolet', 41, 'ascii');
  record.write('Corvette', 57, 'ascii');
  Buffer.from('70000077000000420000000775973fa5392b3f24031a40', 'hex').copy(record, 73);
  return record;
}

class Client {
  constructor(name, port, players) {
    this.name = name;
    this.players = players;
    this.expanded = [8067, 8076].includes(port) && process.env.NFS_IPX17B_PLAYERS === String(players);
    this.restartTrial = this.expanded && port === 8076;
    this.wideLobby = this.expanded || port === 8064 && process.env.NFS_IPX17A_WIDE_LOBBY === '1';
    this.lobbyMigration = this.wideLobby && process.env.NFS_IPX_LOBBY_MIGRATION === '1';
    this.deferredReady = this.wideLobby || players === 9 || process.env.NFS_IPX16C === '1';
    this.state = 'discover';
    this.lastReceived = 0;
    this.lastAckSent = 0;
    this.sequence = 1;
    this.pending = [];
    this.roster = new Map();
    this.phases = [];
    this.credit = 0;
    this.commandCount = 0;
    this.stimulus = players === 2 ? 278 + 24 : Infinity;
    this.config = [];
    this.lastSend = performance.now();
    this.deadline = this.lastSend + 240_000;
    const nineEndpoint = port === 8060 && Number(process.env.NFS_IPX_TEST_CAPACITY ?? players) === 9;
    const path = this.expanded ? 'ipx17b' : this.wideLobby ? 'ipx17a' : nineEndpoint ? 'ipx9' : 'ipx2';
    this.socket = new WebSocket(`ws://127.0.0.1:${port}/netipx1/${path}`);
    this.socket.binaryType = 'arraybuffer';
    this.socket.addEventListener('message', ({data}) => this.run(() => this.receive(Buffer.from(data))));
    this.socket.addEventListener('error', () => this.fail(Error('WebSocket error')));
    this.socket.addEventListener('close', () => {
      clearInterval(this.timer);
      this.log('closed', {state: this.state, credits: this.credit});
      if (this.state !== 'finished') process.exitCode = 1;
    });
    this.timer = setInterval(() => this.run(() => this.poll(performance.now())), 5);
    if (players !== 2) {
      require('node:readline').createInterface({input: process.stdin}).on('line', (line) => this.run(() => {
        if (line === 'ready' && this.deferredReady && this.state === 'lobby' && this.slot !== undefined && !this.sentLobbyReady) {
          this.sentLobbyReady = true;
          this.data(playerRecord(this.slot, this.name, true));
          return;
        }
        if (line === 'expect-close' && this.wideLobby && this.state === 'lobby' && this.ready &&
            !this.expectingClose && (this.awaiting === 3 || !this.expected)) {
          this.expectingClose = true;
          this.log('expecting-close', {slot: this.slot});
          return;
        }
        if (line !== 'stimulus' || this.state !== 'race' || Number.isFinite(this.stimulus))
          throw Error('unexpected harness stimulus request');
        this.stimulus = this.credit + 12 + 12 * this.slot;
        this.log('stimulus', {firstCredit: this.stimulus});
      }));
    }
  }

  log(event, fields = {}) {
    console.log(JSON.stringify({event, at: clock(), client: this.name, ...fields}));
  }

  run(action) {
    if (this.failed) return;
    try { action(); } catch (error) { this.fail(error); }
  }

  fail(error) {
    if (this.failed) return;
    this.failed = true;
    clearInterval(this.timer);
    process.exitCode = 1;
    this.log('failed', {state: this.state, message: error.message});
    this.socket.close();
  }

  send(payload, destination = this.host, destinationPort = gamePort) {
    const packet = Buffer.alloc(11 + payload.length);
    destination.copy(packet);
    packet.writeUInt16BE(gamePort, 6);
    packet.writeUInt16BE(destinationPort, 8);
    payload.copy(packet, 11);
    this.socket.send(packet);
    this.lastSend = performance.now();
  }

  data(payload) {
    if (this.pending.length >= 64) {
      if (payload.length === 6 && payload[0] === 6) {
        this.suppressed = (this.suppressed ?? 0) + 1;
        return;
      }
      throw Error('EA transmit window exhausted');
    }
    const seq = this.sequence;
    this.sequence = (this.sequence + 1) & 127;
    const frame = encode(payload, seq, this.lastReceived);
    this.pending.push({seq, frame, sent: performance.now()});
    this.send(frame);
    this.lastAckSent = this.lastReceived;
  }

  receive(packet) {
    if (!this.node) {
      if (packet.length !== 6) throw Error('missing relay node');
      this.node = packet;
      this.log('node', {node: packet.toString('hex')});
      this.send(Buffer.from('000108be', 'hex'), broadcast, sapPort);
      return;
    }
    if (packet.length < 15) return;
    const sender = packet.subarray(0, 6);
    const sourcePort = packet.readUInt16BE(6);
    const destinationPort = packet.readUInt16BE(8);
    const raw = packet.subarray(11);
    if (this.state === 'discover' && sourcePort === sapPort && destinationPort === gamePort &&
        raw.length === 66 && raw.readUInt32BE(0) === 0x000208be &&
        raw.subarray(56, 62).equals(sender) && raw.readUInt16BE(62) === gamePort) {
      const service = raw.subarray(4, 46).toString('ascii');
      if (!/^EAGAME(?:\.[0-9a-f]{8}){4}$/i.test(service)) throw Error('unexpected SAP service');
      this.host = Buffer.from(sender);
      this.service = service;
      this.state = 'service';
      this.send(Buffer.concat([Buffer.from('ea737276', 'hex'), Buffer.from(service + '\0', 'ascii')]));
      return;
    }
    if (!this.host?.equals(sender) || sourcePort !== gamePort || destinationPort !== gamePort) return;
    const kind = raw.readUInt32BE(0);
    if (kind === 0xea646563 && this.state === 'service') {
      if (raw.length !== 176 || !raw.subarray(12, 18).equals(sender)) throw Error('unexpected service descriptor');
      this.state = 'connect';
      this.send(connectRequest(this.host, this.node));
      return;
    }
    if (kind === 0xea727370 && this.state === 'connect') {
      if (raw.length !== 36 || raw.readUInt32BE(4) !== 1 ||
          !raw.subarray(12, 18).equals(sender) || raw.readUInt32BE(28) !== 1)
        throw Error('HOST refused the link');
      this.state = 'lobby';
      this.send(encode(Buffer.alloc(0), 0xfb, this.lastReceived));
      return;
    }
    if (kind === 0xea6f6c61) return;
    if (kind === 0xea627965 && this.state === 'finished') return;
    if (kind !== 0xea646174 || ['discover', 'service', 'connect'].includes(this.state)) return;
    const {sequence, ack, payload} = decode(raw);
    const index = this.pending.findIndex(({seq}) => seq === ack);
    if (index >= 0) this.pending.splice(0, index + 1);
    if (!payload.length) return;
    if (sequence !== ((this.lastReceived + 1) & 127)) return;
    this.lastReceived = sequence;
    this.application(payload);
  }

  application(body) {
    switch (body[0]) {
      case 0:
        if (body.length !== 41 || body.subarray(1, 9).toString('ascii') !== '27, 2.0\0')
          throw Error('unexpected compatibility record');
        break;
      case 1: {
        if (body.length !== 124 && !(this.expanded && body.length === 138))
          throw Error('invalid session roster');
        const total = body.readUInt16LE(98);
        const assigned = body.readUInt16LE(100);
        if (total < 2 || total > this.players + Number(this.wideLobby) || assigned < 1 || assigned >= total)
          throw Error('invalid machine assignment');
        const slots = total - Number(this.wideLobby);
        const machines = Array.from({length: slots}, (_, slot) =>
          body.readInt16LE(slot < 9 ? 102 + slot * 2 : 124 + (slot - 9) * 2));
        const slot = machines.indexOf(assigned);
        if (new Set(machines).size !== slots || slot < Number(!this.wideLobby) ||
            (this.wideLobby && machines.some(machine => machine < 1 || machine >= total)) ||
            (this.slot !== undefined && this.slot !== slot &&
             !(this.lobbyMigration && this.state === 'lobby')))
          throw Error('unexpected layout of EA slots');
        const changed = this.lobbyMigration && this.state === 'lobby' &&
          (this.slot !== slot || this.total !== total || this.machine !== assigned);
        this.slot = slot;
        this.total = total;
        this.machine = assigned;
        if (changed) this.roster.clear();
        if (this.wideLobby) this.log('roster', {assigned, slot, total, machines});
        if (!this.sentReady || changed) {
          this.sentReady = true;
          this.data(playerRecord(this.slot, this.name, this.sentLobbyReady || !this.deferredReady));
          this.log('join', {machine: assigned, slot, total, host: this.host.toString('hex')});
        }
        break;
      }
      case 2:
        if (body.length !== 40) throw Error('invalid race options');
        this.options = Buffer.from(body);
        break;
      case 3: {
        if (body.length !== 96) throw Error('invalid player record');
        const slot = body.readUInt32LE(4);
        const name = body.subarray(9, 20).toString('ascii').split('\0')[0];
        this.roster.set(slot, {name, ready: body[8] === 1, car: body[20]});
        if (!this.ready && slot === this.slot && name === this.name && body[8] === 1) {
          this.ready = true;
          this.log('ready', {slot, total: this.total});
        }
        break;
      }
      case 4:
        this.barrier(body);
        break;
      case 5:
        if (this.awaiting !== 4 || this.config.length === 11 || body.length < 2)
          throw Error('unexpected race-configuration chunk');
        this.config.push(Buffer.from(body.subarray(1)));
        break;
      case 6: {
        const rows = this.total - Number(this.wideLobby);
        if (this.state !== 'race' || body.length !== (1 + 4 * Math.max(rows, 8)))
          throw Error(`unexpected aggregate (${body.length} bytes, ${this.total} players, ${this.state})`);
        this.aggregate = Array.from({length: rows}, (_, slot) => body.readUInt32LE(1 + 4 * slot));
        this.credit++;
        const own = this.aggregate[this.slot] & 0xffff;
        if (own !== (this.previousAggregateAxes ?? 0)) {
          this.log('applied', {slot: this.slot, credit: this.credit, axes: own,
                               aggregate: this.aggregate});
          this.previousAggregateAxes = own;
        }
        if (this.credit === 1 || this.credit === 256 || this.credit % 128 === 0)
          this.log('credit', {slot: this.slot, count: this.credit, aggregate: this.aggregate,
                              commands: this.commandCount, suppressed: this.suppressed ?? 0});
        break;
      }
      case 8:
        if (this.state !== 'race' || body.length !== 12 || body.readUInt32LE(4) !== 0)
          throw Error(`unsupported runtime coordination: ${body.toString('hex')}`);
        this.pauseTarget = body.readUInt32LE(8);
        if (!this.pauseTarget) throw Error('missing HOST pause cursor');
        this.log('pause-target', {target: this.pauseTarget, credit: this.credit});
        break;
      case 14: {
        // 49ecf0 publishes the machine gates, with only its reliable frame ACK.
        const gateWords = this.expanded && this.total > 10 ? this.total : 8;
        if (!this.wideLobby || this.state !== 'pause' || body.length !== 2 + gateWords * 2)
          throw Error(`unsupported retirement publication: ${body.toString('hex')}`);
        const gates = Array.from({length: gateWords}, (_, machine) => body.readUInt16LE(2 + 2 * machine));
        const retired = gates.flatMap((gate, machine) => gate === 2 ? [machine] : []);
        if (gates[0] || gates[this.slot + 1] || gates.some((gate) => gate > 2) || !retired.length)
          throw Error(`unexpected native retirement gates: ${gates}`);
        this.receivedRetirement = true;
        this.log('retirement', {gates, retired});
        break;
      }
      default:
        throw Error(`unimplemented original message tag ${body[0]} (length ${body.length})`);
    }
  }

  barrier(body) {
    if (body.length !== 4) throw Error('invalid phase request');
    const phase = body.readUInt16LE(2);
    if (!this.ready || !this.options) throw Error('barrier before Join and Ready');
    if (phase === 12 && this.expectingClose) {
      // 4a6611 publishes the HOST's closing notification. The next native
      // operation closes its links, without waiting for an application ACK.
      this.expectingClose = false;
      this.state = 'finished';
      this.log('session-close', {phase, slot: this.slot});
      return;
    }
    if (!this.expected) {
      const rows = this.total - Number(this.wideLobby);
      if (rows !== this.players ||
          [...this.roster.values()].some((record) => record.car !== 1))
        throw Error('Start outside the stock-car ready fixture');
      this.expected = [1, 1, ...Array.from({length: rows}, (_, i) => i < 8 ? 15 + i : i === 8 ? 36 : 38 + i - 9),
                       ...Array.from({length: rows}, (_, i) => i < 8 ? 23 + i : i === 8 ? 37 : 45 + i - 9),
                       31, 13, 3, 4, 5, 6, 8, 32, 7];
      this.awaiting = this.expected[0];
    }
    if (this.wideLobby && this.receivedRetirement && this.state === 'pause' && phase === 9 && this.awaiting === 32) {
      // Native Continue may follow a CLIENT departure instead of HOST Quit.
      this.expected.unshift(9, 1, 8);
      this.awaiting = this.expected[0];
    }
    if (this.restartTrial && this.state === 'pause' && phase === 10 && this.awaiting === 32) {
      this.expected.unshift(10, 5, 6, 8);
      this.awaiting = this.expected[0];
    }
    if (phase !== this.awaiting) throw Error(`phase ${phase} while waiting for ${this.awaiting}`);
    if (phase === 1 && this.phases.length === 0)
      this.data(playerRecord(this.slot, this.name, true));
    // A late joiner may receive only changed records in the lobby. The
    // first phase 1 prompts each participant to republish its Ready record.
    if (phase === 15 && (this.roster.size !== this.total - Number(this.wideLobby) ||
        [...this.roster.values()].some((record) => !record.ready || record.car !== 1)))
      throw Error(`incomplete stock Ready roster after phase 1: ${JSON.stringify([...this.roster])}`);
    if (phase === 8 && (!this.pauseTarget || initialInputEntries + this.credit < this.pauseTarget))
      throw Error(`pause request precedes the delivered cursor (target=${this.pauseTarget}, credit=${this.credit})`);
    if (phase === 4) {
      const config = Buffer.concat(this.config);
      if (config.length !== 2192) throw Error(`partial race configuration: ${config.length} bytes`);
      this.log('config', {bytes: config.length, sha256: createHash('sha256').update(config).digest('hex')});
    }
    const response = Buffer.from([4, 0, 0, 0]);
    response.writeUInt16LE(phase, 2);
    this.data(response);
    this.expected.shift();
    this.awaiting = this.expected[0];
    this.phases.push(phase);
    this.log('phase', {phase, credits: this.credit});
    if (phase === 10) {
      // The native restart rejoins the prefill and phase 5/6 path. Keep
      // this socket, its reliable sequences, roster and configuration.
      this.state = 'restart';
      this.credit = 0;
      this.pauseTarget = 0;
      this.previousAggregateAxes = 0;
    }
    if (phase === 6) {
      this.state = 'race';
      this.nextCommand = performance.now() + 31.25;
    }
    if (phase === 8) {
      this.state = 'pause';
      this.log('pause', {target: this.pauseTarget, deliveredCursor: initialInputEntries + this.credit});
    }
    if (phase === 1 && this.state === 'pause' && this.phases.at(-2) === 9) {
      this.state = 'race';
      this.pauseTarget = 0;
      this.nextCommand = performance.now() + 31.25;
      this.log('continued', {credit: this.credit});
    }
    if (phase === 7) {
      this.state = 'finished';
      this.log('finish', {slot: this.slot, credits: this.credit, commands: this.commandCount,
                          suppressed: this.suppressed ?? 0, retransmissions: this.retransmissions ?? 0,
                          phases: this.phases});
    }
  }

  poll(now) {
    if (now > this.deadline && this.state !== 'finished') throw Error('laboratory deadline reached');
    if (!this.host || ['service', 'connect'].includes(this.state)) return;
    if (this.state === 'race' && now >= this.nextCommand &&
        (!this.pauseTarget || initialInputEntries + this.credit < this.pauseTarget)) {
      const ordinal = this.credit - this.stimulus;
      const axes = ordinal >= 0 && ordinal < 34 ? (ordinal >= 12 && ordinal < 23 ? 0xfe81 : 0xfe00) : 0;
      const command = Buffer.from([6, 0, 0, 0, 0, 0]);
      command.writeUInt32LE(axes, 2);
      this.data(command);
      this.nextCommand += 31.25 * (1 + Math.floor((now - this.nextCommand) / 31.25));
      this.commandCount++;
      if (axes !== (this.previousAxes ?? 0)) {
        this.log('command', {slot: this.slot, axes, credit: this.credit});
        this.previousAxes = axes;
      }
    }
    if (now - this.lastSend >= (this.lastReceived !== this.lastAckSent ? 45 : 250)) {
      this.send(encode(Buffer.alloc(0), 0xfb, this.lastReceived));
      this.lastAckSent = this.lastReceived;
    }
    for (const record of this.pending) {
      if (now - record.sent < 250) continue;
      this.send(record.frame);
      record.sent = now;
      this.retransmissions = (this.retransmissions ?? 0) + 1;
    }
  }
}

if (require.main === module) {
  const [name, port, players] = process.argv.slice(2);
  const testPort = Number(process.env.NFS_IPX_TEST_PORT ?? 8058);
  const wider = process.env.NFS_IPX17A_WIDE_LOBBY === '1';
  const expanded = [8067, 8076].includes(testPort) && process.env.NFS_IPX17B_PLAYERS === players;
  const validExpanded = expanded && [8, 9, 10, 12, 16].includes(Number(players)) &&
    /^Bot(?:[1-9]|1[0-6])$/.test(name ?? '') && Number(name.slice(3)) <= Number(players) && Number(port) === testPort;
  if (!validExpanded && (wider ? !/^Bot[1-9]$/.test(name ?? '') || testPort !== 8064 || Number(port) !== testPort || Number(players) !== 9
      : !/^Bot[2-8]$/.test(name ?? '') || ![8058, 8060].includes(testPort) ||
      Number(port) !== testPort || !(testPort === 8060 ? [8, 9] : [2, 4, 8]).includes(Number(players))))
    throw Error('Usage: netipx8d_client.cjs Bot2…Bot8 <isolated test port> 2|4|8|9');
  new Client(name, Number(port), Number(players));
}
module.exports = {encode, decode, connectRequest, playerRecord};
