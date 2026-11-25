'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const test = require('node:test');
const vm = require('node:vm');

const source = fs.readFileSync(new URL('../experiments/netipx1/browser.js', `file://${__filename}`), 'utf8');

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

test('The named native lobby removes the three settings and keeps the room lifecycle', () => {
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
  const statuses = [], assists = [], outgoing = [];
  const module = {
    _nfs_ipx17d_named_room_frontend() {},
    _nfs_ipx18b_lobby_status: status => statuses.push(status),
    _nfs_ipx18b_lobby_assists: status => assists.push(status),
  };
  const room = context.createIpxRoomControls(module, {append() {}}, () => {}, true, true);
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
  module.requestNativeRoomSetting(4, 0);
  room.receive(Uint8Array.of(0x17, 0x41, 20, 7, 5));
  module.requestNativeRoomSetting(3, 0);
  room.close();
  assert.deepEqual(outgoing, [[1, 1, 0], [5, 2, 0, ...name.subarray(0, 9)], [3, 3, 1],
    [2, 4, 3], [32, 5, 1], [34, 6, 1], [4, 7, 0]]);
  assert.deepEqual(statuses, [0, 4, 0, 0]);
  assert.deepEqual(assists, [1]);
});
