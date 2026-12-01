'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const web = path.join(__dirname, '../web');
const registry = fs.readFileSync(path.join(web, 'race-audio-shortcuts.json'), 'utf8');
const source = fs.readFileSync(path.join(web, 'touch-controls.js'), 'utf8');
const bind = vm.runInNewContext(`const nfsRaceAudioShortcuts = ${registry};\n${source}\nbindNfsRaceAudio;`);

class Element {
  constructor() { this.attributes = new Map(); }
  querySelector() { return new Element(); }
  addEventListener() {}
  toggleAttribute(name, present) { if (present) this.setAttribute(name, ''); else this.removeAttribute(name); }
  setAttribute(name, value) { this.attributes.set(name, value); }
  getAttribute(name) { return this.attributes.get(name); }
  removeAttribute(name) { this.attributes.delete(name); }
}

const handlers = new Map();
const buttons = new Map();
const calls = [];
const win = {addEventListener: (name, handler) => handlers.set(name, handler), setTimeout() {}, clearTimeout() {}};
const doc = {};
const stage = {querySelector(selector) {
  if (!buttons.has(selector)) buttons.set(selector, new Element());
  return buttons.get(selector);
}};
let phase = 0xe1, online = true;
const voice = {
  voiceState: () => ({available: true, connected: true}),
  toggleMicrophone: () => calls.push('microphone'),
  toggleListening: () => calls.push('speaker'),
};
bind({win, doc, stage, state: () => phase, audio: {
  voice: () => voice, online: () => online, watchVoice() {},
  volume: value => { calls.push(value); return true; },
}});

function key(type, code, overrides = {}) {
  const event = {code, isTrusted: true, preventDefault() { this.prevented = true; },
    stopImmediatePropagation() { this.consumed = true; }, ...overrides};
  handlers.get(type)(event);
  return event;
}
function press(code, overrides) {
  const down = key('keydown', code, overrides);
  const up = key('keyup', code);
  assert.equal(up.consumed, down.consumed);
  return down.consumed;
}

assert.equal(press('KeyN'), true);
assert.equal(press('KeyO'), true);
for (let i = 0; i < 7; ++i) assert.equal(press('KeyV'), true);
assert.deepEqual(calls.splice(0), ['microphone', 'speaker', 0, 20, 40, 60, 80, 100, 0]);

for (const [code, bit] of [['KeyN', 32], ['KeyO', 64], ['KeyV', 128]]) {
  phase = 0xe1 & ~bit;
  assert.equal(press(code), undefined);
}
assert.deepEqual(calls, []);

phase = 0xe0;
assert.equal(press('KeyV'), undefined);
phase = 0xe1;
assert.equal(press('KeyO', {ctrlKey: true}), undefined);
assert.equal(press('KeyN', {target: {closest: () => true}}), undefined);
key('keydown', 'KeyN');
key('keydown', 'KeyN', {repeat: true});
key('keyup', 'KeyN');
assert.deepEqual(calls.splice(0), ['microphone']);

online = false;
assert.equal(press('KeyN'), undefined);
assert.equal(press('KeyO'), undefined);
assert.equal(press('KeyV'), true);
assert.deepEqual(calls, [20]);
console.log('PASS web controls race audio actions, phases, repeat, text focus and EA binding priority');
