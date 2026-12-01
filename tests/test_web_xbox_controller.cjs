'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');
const vm = require('node:vm');

const web = path.join(__dirname, '../web');
const read = name => fs.readFileSync(path.join(web, name), 'utf8');
const {bind, axes, clean} = vm.runInNewContext(read('touch-controls.js') + '\n' + read('xbox-controller.js') +
  '\n({ bind: bindNfsXbox, axes: nfsXboxAxes, clean: nfsXboxSettings });');
const values = value => Array.from(value);

function gamepad() {
  return {mapping: 'standard', connected: true, index: 0, axes: [0, 0],
    buttons: Array.from({length: 16}, () => ({pressed: false, value: 0}))};
}
function rig(binding) {
  let frame, now = 0, target = 'native', pad = gamepad();
  const win = new EventTarget();
  const doc = new EventTarget();
  win.navigator = {getGamepads: () => [pad]};
  win.requestAnimationFrame = callback => { frame = callback; };
  const settings = clean(null);
  const history = {keys: [], axes: [], actions: [], audio: [], status: []};
  bind({window: win, document: doc, settings: () => settings, context: () => target,
    axes: (...commands) => history.axes.push(commands),
    keys: keys => history.keys.push(values(keys).map(key => key[0])),
    menu: action => { history.actions.push(action); return false; },
    audio: (action, race) => history.audio.push([action, race]),
    binding,
    status: online => history.status.push(online)});
  function tick(duration = 16) { now += duration; frame(now); }
  function button(index, pressed) {
    pad.buttons[index] = {pressed, value: Number(pressed)};
    tick();
  }
  tick();
  return {win, doc, get pad() { return pad; }, settings, history, tick, button,
    context: mode => { target = mode; tick(); },
    device: next => { pad = next; tick(); }};
}

test('uses trigger pressure and full steering with a configurable response', () => {
  const pad = gamepad();
  const settings = clean(null);
  pad.axes[0] = .11;
  assert.deepEqual(values(axes(pad, settings)), [0, 0, 0]);
  pad.axes[0] = -.5;
  pad.buttons[7].value = .25;
  pad.buttons[6].value = .75;
  assert.deepEqual(values(axes(pad, settings)), [-55, 58, 189]);
  const high = axes(pad, {...settings, sensitivity: 150})[0];
  assert(high < -55 && high > -128);
  pad.axes[0] = -1;
  assert.equal(axes(pad, settings)[0], -128);
  pad.axes[0] = 1;
  assert.equal(axes(pad, settings)[0], 127);
  assert.equal(clean({...settings, buttons: Array(10).fill('horn')}).buttons[0], 'handbrake');
});

test('native navigation and race controls release on changes of context', () => {
  const {history, tick, button, context, pad, settings} = rig();
  button(0, true);
  assert.deepEqual(history.keys.at(-1), ['Enter']);
  context('race');
  assert.deepEqual(history.keys.at(-1), []);
  button(0, false);
  button(0, true);
  assert.deepEqual(history.keys.at(-1), ['Space']);
  settings.buttons[0] = 'shiftDown';
  tick();
  assert.deepEqual(history.keys.at(-1), ['KeyZ']);
  pad.buttons[7].value = .6;
  tick();
  assert.deepEqual(history.axes.at(-1), [0, 150, 0]);
  context('native');
  assert.deepEqual(history.axes.at(-1), [0, 0, 0]);
  assert.deepEqual(history.keys.at(-1), []);
});

test('focus and disconnect neutralize all input, including a reconnect with pressure', () => {
  const {history, tick, button, context, pad, win, device} = rig();
  context('race');
  pad.buttons[7].value = .6;
  button(4, true);
  win.dispatchEvent(new Event('blur'));
  assert.deepEqual(history.axes.at(-1), [0, 0, 0]);
  assert.deepEqual(history.keys.at(-1), []);
  win.dispatchEvent(new Event('focus'));
  tick();
  assert.deepEqual(history.axes.at(-1), [0, 0, 0]);
  assert.deepEqual(history.keys.at(-1), []);
  pad.buttons[7].value = 0;
  button(4, false);
  pad.buttons[7].value = .6;
  tick();
  assert.deepEqual(history.axes.at(-1), [0, 150, 0]);
  device(null);
  assert.deepEqual(history.axes.at(-1), [0, 0, 0]);
  assert.deepEqual(history.status, [true, false]);
});

test('View modifies the d-pad only, with one audio action per press', () => {
  const {history, tick, button, context} = rig();
  button(8, true);
  button(12, true);
  tick();
  assert.deepEqual(history.audio, [['microphone', false]]);
  assert.deepEqual(history.keys, []);
  button(12, false);
  button(8, false);
  context('race');
  button(8, true);
  button(13, true);
  assert.deepEqual(history.keys, []);
  button(13, false);
  button(15, true);
  assert.deepEqual(history.audio, [['microphone', false], ['speaker', true], ['music', true]]);
  button(15, false);
  button(8, false);
  button(13, true);
  assert.deepEqual(history.keys.at(-1), ['KeyL']);
});

test('Xbox actions use the current EA keyboard assignment', () => {
  const bindings = new Map([[4, 0x4a002404], [7, 0x43002e04], [9, 0x42003004]]);
  const {history, button, context} = rig(index => bindings.get(index) || 0);
  context('race');
  button(0, true);
  assert.deepEqual(history.keys.at(-1), ['KeyJ']);
  button(0, false);
  button(11, true);
  assert.deepEqual(history.keys.at(-1), ['KeyB']);
  button(11, false);
  bindings.set(7, 1);
  button(3, true);
  assert.deepEqual(history.keys.at(-1), []);
});
