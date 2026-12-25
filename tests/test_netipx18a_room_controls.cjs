'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const test = require('node:test');
const vm = require('node:vm');

const source = fs.readFileSync(new URL('../experiments/netipx1/browser.js', `file://${__filename}`), 'utf8');

test('The native Join preview accepts its dedicated loopback endpoint', async () => {
  let socket;
  const url = 'ws://127.0.0.1:8077/netipx1/ipx17b';
  const context = vm.createContext({
    URL, ArrayBuffer, setTimeout() {}, clearTimeout() {},
    WebSocket: class {
      constructor(endpoint) {
        assert.equal(endpoint, url);
        socket = this;
      }
    },
  });
  vm.runInContext(source, context);
  const module = {
    _nfs_ipx17a_lobby_capacity_enable: () => 1,
    _nfs_ipx_buffer: () => 0,
    _nfs_ipx_output_buffer: () => 6,
    _nfs_ipx_input: size => assert.equal(size, 6),
    HEAPU8: new Uint8Array(6),
  };
  const connected = context.connectNetIpx(module, url, () => {});
  assert.ok(socket);
  socket.onmessage({data: Uint8Array.of(2, 0, 0, 0, 0, 1).buffer});
  assert.equal(typeof await connected, 'function');
});

test('The proxied IPX drain runs only after the current input call returns', async () => {
  let socket;
  const sent = [];
  const callbacks = [];
  const context = vm.createContext({
    URL, ArrayBuffer, setTimeout() {}, clearTimeout() {},
    queueMicrotask: callback => callbacks.push(callback),
    WebSocket: class {
      static OPEN = 1;
      readyState = 1;
      bufferedAmount = 0;
      constructor() { socket = this; }
      send(packet) { sent.push(Array.from(packet)); }
    },
  });
  vm.runInContext(source, context);

  const receiveBuffer = 0;
  const sendBuffer = 32;
  const pending = [[1, 2, 3], [4, 5, 6]];
  let inInput = false;
  const module = {
    _nfs_ipx17a_lobby_capacity_enable: () => 1,
    _nfs_ipx_buffer: () => receiveBuffer,
    _nfs_ipx_output_buffer: () => sendBuffer,
    _nfs_ipx_input: size => {
      if (size === 6) return;
      inInput = true;
      module.netIpxDrain();
      assert.deepEqual(sent, []);
      inInput = false;
    },
    _nfs_ipx_pop: () => {
      assert.equal(inInput, false);
      const packet = pending.shift();
      if (!packet) return 0;
      module.HEAPU8.set(packet, sendBuffer);
      return packet.length;
    },
    HEAPU8: new Uint8Array(64),
  };
  const connected = context.connectNetIpx(module, 'ws://127.0.0.1:8077/netipx1/ipx17b', () => {});
  socket.onmessage({data: Uint8Array.of(2, 0, 0, 0, 0, 1).buffer});
  await connected;
  socket.onmessage({data: new Uint8Array(14).buffer});
  assert.deepEqual(sent, []);
  assert.equal(callbacks.length, 1);
  callbacks.shift()();
  assert.deepEqual(sent, [[1, 2, 3], [4, 5, 6]]);
});

test('Hot Pursuit gives actionable lobby feedback and enables Start only on approval', () => {
  const elements = new Map();
  const panel = { querySelector(selector) {
    if (!elements.has(selector)) elements.set(selector, {});
    return elements.get(selector);
  } };
  const context = vm.createContext({
    document: {createElement: () => panel},
    clearTimeout() {}, clearInterval() {},
  });
  vm.runInContext(source, context);
  const room = context.createIpxRoomControls({}, {append() {}}, () => {}, true, false);
  const status = panel.querySelector('#room-status');
  const start = panel.querySelector('#room-start');
  const mode = panel.querySelector('#room-mode');
  const reply = (op, result) => room.receive(Uint8Array.of(0x17, 0x41, op, 1, result));

  reply(17, 7);
  assert.match(status.textContent, /Open Player Car.*choose an interceptor/);
  assert.equal(start.disabled, true);
  assert.equal(mode.disabled, false);

  reply(17, 8);
  assert.match(status.textContent, /Each player must choose an interceptor/);
  assert.equal(start.disabled, true);
  assert.equal(mode.disabled, false);

  reply(17, 9);
  assert.match(status.textContent, /Open Player Car.*choose an interceptor/);
  assert.equal(start.disabled, true);
  assert.equal(mode.disabled, true);

  reply(17, 4);
  assert.equal(start.disabled, false);
  reply(20, 8);
  assert.match(status.textContent, /Each player must choose an interceptor/);
  reply(17, 2);
  assert.equal(status.textContent, 'Waiting for players to be ready.');
  assert.equal(start.disabled, true);
});

function verifyNamedRoomLifecycle(nativeJoin) {
  const elements = [];
  const context = vm.createContext({
    document: {createElement() {
      const selectors = new Map();
      const element = {
        append() {},
        querySelector(selector) {
          if (!selectors.has(selector)) selectors.set(selector, {style: {}});
          return selectors.get(selector);
        },
      };
      elements.push(element);
      return element;
    }},
    setInterval() {}, clearInterval() {}, clearTimeout() {},
  });
  vm.runInContext(source, context);
  const statuses = [], assists = [], traffic = [], restartOwner = [], outgoing = [], joinModes = [];
  const module = {
    _nfs_ipx17d_named_room_frontend: value => { joinModes.push(value); return 1; },
    _nfs_ipx17d_select_room() {},
    _nfs_ipx18b_lobby_status: status => statuses.push(status),
    _nfs_ipx18b_lobby_assists: status => assists.push(status),
    _nfs_ipx18b_enable_lobby_traffic: () => 1,
    _nfs_ipx18b_lobby_traffic: level => traffic.push(level),
    _nfs_ipx18b_restart_owner: value => restartOwner.push(value),
  };
  const room = context.createIpxRoomControls(module, {append() {}}, () => {}, true, true, true, true, nativeJoin);
  assert.deepEqual(joinModes, [Number(nativeJoin)]);
  assert.equal(elements.some(element => element.id === 'room-join-dialog'), !nativeJoin);
  assert.equal(typeof module.showIpxRoomChoices === 'function', !nativeJoin);
  const panel = elements[0];
  assert.doesNotMatch(panel.innerHTML, /id="room-(track|mode|start)"/);
  assert.match(panel.innerHTML, /id="room-create"/);
  assert.match(panel.innerHTML, /id="room-end"/);
  room.open(bytes => outgoing.push(Array.from(bytes).slice(2)));
  const name = Buffer.alloc(12);
  name.write('Lobbytest', 'ascii');
  const words = [0, 4, 8].map(offset => name.readUInt32LE(offset));
  module.createNativeIpxRoom(63, 0, 0);
  module.createNativeIpxRoom(...words);
  module.createNativeIpxRoom(...words);
  room.receive(Uint8Array.of(0x17, 0x41, 22, 0, 2));
  room.receive(Uint8Array.of(0x17, 0x41, 17, 1, 4));
  room.receive(Uint8Array.of(0x17, 0x41, 56, 1, 1));
  room.receive(Uint8Array.of(0x17, 0x41, 56, 1, 64));
  module.requestNativeRoomSetting(3, 1);
  module.requestNativeRoomSetting(2, 3);
  module.requestNativeRoomSetting(32, 1);
  module.requestNativeRoomSetting(33, 54);
  module.requestNativeRoomSetting(34, 1);
  module.requestNativeRoomSetting(41, 5);
  module.requestNativeRoomSetting(41, 4);
  module.requestNativeRoomSetting(8, 0);
  room.receive(Uint8Array.of(0x17, 0x41, 57, 7, 0x84));
  assert.deepEqual(traffic, []);
  room.receive(Uint8Array.of(0x17, 0x41, 58, 0, 4));
  module.requestNativeRoomSetting(4, 0);
  room.receive(Uint8Array.of(0x17, 0x41, 20, 8, 5));
  module.requestNativeRoomSetting(8, 0);
  room.receive(Uint8Array.of(0x17, 0x41, 24, 9, 5));
  assert.equal(panel.querySelector('#room-status').textContent, 'Restarting the race.');
  room.receive(Uint8Array.of(0x17, 0x41, 58, 0, 1));
  assert.deepEqual(traffic, [4]);
  module.requestNativeRoomSetting(3, 0);
  room.receive(Uint8Array.of(0x17, 0x41, 22, 0, 0));
  room.close();
  assert.deepEqual(outgoing, [[1, 1, 0], [5, 2, 0, ...name.subarray(0, 9)], [3, 3, 1],
    [2, 4, 3], [32, 5, 1], [34, 6, 1], [41, 7, 4], [4, 8, 0], [8, 9, 0]]);
  assert.deepEqual(statuses, [0, 4, 0, 0, 0]);
  assert.deepEqual(assists, [1]);
  assert.deepEqual(traffic, [4, 0]);
  assert.deepEqual(restartOwner, [0, 1, 0, 0]);
}

for (const nativeJoin of [false, true]) {
  test(`The named lobby keeps its lifecycle with ${nativeJoin ? 'native' : 'web'} Join`,
    () => verifyNamedRoomLifecycle(nativeJoin));
}

test('Created-room assignment settles only the outstanding native attempt', () => {
  const selectors = new Map();
  const panel = { querySelector(key) {
    if (!selectors.has(key)) selectors.set(key, {style: {}});
    return selectors.get(key);
  } };
  const context = vm.createContext({
    document: {createElement: () => panel},
    setInterval() {}, clearInterval() {}, clearTimeout() {},
  });
  vm.runInContext(source, context);
  const assigned = [], canceled = [], sent = [];
  let current = 31;
  const module = {
    _nfs_ipx17d_named_room_frontend: () => 1,
    _nfs_ipx18b_lobby_status() {},
    _nfs_ipx17d_cancel_created_room: attempt => canceled.push(attempt),
    _nfs_ipx17d_assign_created_room(attempt, first, last) {
      assigned.push([attempt, first, last]);
      return Number(attempt === current);
    },
    _nfs_ipx17d_select_room() {},
  };
  const room = context.createIpxRoomControls(module, {append() {}}, () => {}, true, true, false, false, true);
  room.open(bytes => sent.push([...bytes]));
  const ack = Uint8Array.of(0x17, 0x41, 24, 0, 0, 2, 0, 0, 0, 0, 4);
  const name = Buffer.alloc(12);
  name.write('Lobbytest', 'ascii');
  const words = [0, 4, 8].map(offset => name.readUInt32LE(offset));
  room.receive(ack);
  assert.deepEqual(assigned, []);
  module.createNativeIpxRoom(...words, current);
  assert.equal(sent.filter(bytes => bytes[2]===5).length, 1);
  current = 32; // The old menu exited before its HOST was assigned.
  module.createNativeIpxRoom(...words, current);
  assert.deepEqual(canceled, [32]);
  assert.equal(sent.filter(bytes => bytes[2]===5).length, 1);
  room.receive(ack);
  room.receive(ack);
  assert.deepEqual(assigned, [[31,2,0x400]]);
  assert.notEqual(panel.querySelector('#room-status').textContent, 'Joining the created room.');
  room.receive(Uint8Array.of(0x17,0x41,22,0,2));
  room.receive(Uint8Array.of(0x17,0x41,22,0,0));
  current = 33;
  module.createNativeIpxRoom(...words,current);
  room.receive(ack);
  room.receive(ack);
  assert.deepEqual(assigned, [[31,2,0x400],[33,2,0x400]]);
  assert.equal(panel.querySelector('#room-status').textContent, 'Joining the created room.');
  room.close();
});

test('production native rooms remove duplicate lobby controls and keep the creator race actions', () => {
  const elements = new Map();
  const panel = {
    querySelector(selector) {
      if (!elements.has(selector)) elements.set(selector, {hidden:true});
      return elements.get(selector);
    },
  };
  const context = vm.createContext({
    document: {createElement: tag => tag === 'button' ? {style:{}} : panel},
    clearTimeout() {}, clearInterval() {},
  });
  vm.runInContext(source, context);
  const nativeStatuses = [];
  const module = {
    _nfs_ipx17d_named_room_frontend: () => 1,
    _nfs_ipx18b_lobby_status: value => nativeStatuses.push(value),
    _nfs_ipx18b_enable_lobby_traffic: () => 1,
    _nfs_ipx18b_restart_owner() {},
  };
  const room = context.createIpxRoomControls(module, {append() {}}, null, true, true, true, true, true, null, true, true);
  assert.equal(panel.id, 'player-room-actions');
  assert.doesNotMatch(panel.innerHTML, /<legend>|room-create|room-start/);
  room.receive(Uint8Array.of(0x17, 0x41, 25, 1, 2));
  room.receive(Uint8Array.of(0x17, 0x41, 22, 0, 0));
  assert.equal(panel.hidden,false);
  assert.match(panel.querySelector('#room-status').textContent,/try again in a moment/i);
  room.receive(Uint8Array.of(0x17, 0x41, 22, 0, 1));
  assert.equal(panel.hidden,true);
  assert.equal(panel.querySelector('#room-status').textContent,'');
  room.receive(Uint8Array.of(0x17, 0x41, 17, 1, 4));
  assert.deepEqual(nativeStatuses,[0,4]);
  assert.equal(panel.hidden,true);
  room.receive(Uint8Array.of(0x17, 0x41, 20, 1, 5));
  assert.equal(panel.hidden,false);
  assert.equal(panel.querySelector('#room-end').hidden,false);
});
