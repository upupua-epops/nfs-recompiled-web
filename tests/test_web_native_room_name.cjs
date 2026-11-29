'use strict';

const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { test } = require('node:test');
const { runInNewContext } = require('node:vm');

const source = readFileSync(join(__dirname, '../web/touch-launcher.js'), 'utf8');

function dialog() {
  const element = () => {
    const listeners = new Map();
    return {
      style: {}, value: '', setAttribute() {}, removeAttribute() {},
      blur() {},
      getBoundingClientRect() { return {left: 0, top: 0, right: 50, bottom: 25}; },
      addEventListener(type, fn) { listeners.set(type, fn); },
      fire(type, details = {}) { listeners.get(type)?.({ preventDefault() {}, stopImmediatePropagation() {}, ...details }); },
    };
  };
  const form = element(), input = element(), canvas = element(), window = element();
  window.setTimeout = setTimeout;
  const confirm = Object.assign(element(), { type: 'submit', dataset: { nameAction: 'confirm' } });
  const cancel = Object.assign(element(), { type: 'button', dataset: { nameAction: 'cancel' } });
  form.querySelectorAll = () => [confirm, cancel];
  const document = { querySelector: id => id === '#native-name-form' ? form : input };
  canvas.focus = () => { document.activeElement = canvas; };
  let frame;
  window.requestAnimationFrame = next => { frame = next; };
  const heap = new Uint8Array(256);
  const view = new DataView(heap.buffer);
  const player = 'Player1';
  const calls = [];
  const seed = (token, name) => {
    for (const [i, entry] of [token, 2, 10, name.length].entries()) view.setUint32(4*i, entry, true);
    for (const [i, entry] of [259,224,381,244].entries()) view.setFloat32(16+4*i, entry, true);
    for (const [i, entry] of [288,270,304,300,339,270,380,300].entries()) view.setInt32(32+4*i, entry, true);
    heap.set(Buffer.from(name), 64);
  };
  seed(1, player);
  const module = {
    HEAPU8: heap, _nfs_touch_name_view: () => 0, _nfs_touch_name_buffer: () => 128,
    _nfs_touch_name_action(token, action, length) {
      calls.push({token, action, value: Buffer.from(heap.subarray(128, 128+length)).toString()});
      return true;
    },
  };
  runInNewContext(source + '\nbindNfsNativeName')(window, document, canvas, module, () => true);
  frame();
  return {
    input, form, confirm, cancel, calls, frame: () => frame(), seed,
    edit(value) {
      document.activeElement = input;
      input.fire('focus');
      input.value = value;
      input.fire('input');
      frame();
    },
  };
}

test('Done forwards the exact edited room name and consumes duplicate events once', () => {
  for (const action of [
    d => d.input.fire('beforeinput', {inputType: 'insertLineBreak'}),
    d => d.form.fire('submit'),
  ]) {
    const d = dialog();
    assert.equal(d.input.value, 'Player1');
    d.edit('iPad Test');
    action(d);
    d.form.fire('submit');
    assert.deepEqual(d.calls, [{token: 1, action: 1, value: 'iPad Test'}]);
  }
});

test('native OK retains the draft after blur and Cancel sends only a cancellation', () => {
  const d = dialog();
  assert.equal(d.confirm.hidden, true);
  d.edit('iPad Test');
  d.input.fire('blur');
  assert.equal(d.confirm.hidden, false);
  d.confirm.fire('click', {detail: 1});
  assert.deepEqual(d.calls, [{token: 1, action: 1, value: 'iPad Test'}]);
  d.seed(2, 'Player1');
  d.frame();
  d.edit('Discard');
  d.cancel.fire('click', {detail: 1});
  assert.deepEqual(d.calls.at(-1), {token: 2, action: 2, value: ''});
});

test('a late submit cannot confirm a new native dialog', () => {
  const d = dialog();
  d.edit('iPad Test');
  d.seed(2, 'Player1');
  d.form.fire('submit');
  assert.deepEqual(d.calls, []);
});

test('first OK release confirms the live field, even with a compatibility click', () => {
  const d = dialog();
  d.edit('Lobby');
  const point = {button: 0, pointerId: 1, clientX: 20, clientY: 12};
  d.confirm.fire('pointerdown', point);
  d.confirm.fire('pointerup', point);
  d.confirm.fire('click', {detail: 1});
  d.form.fire('submit');
  assert.deepEqual(d.calls, [{token: 1, action: 1, value: 'Lobby'}]);
});

test('an explicit OK during composition waits for the committed text', async () => {
  const d = dialog();
  d.edit('Lo');
  d.input.fire('compositionstart');
  d.confirm.fire('click', {detail: 1});
  d.input.fire('compositionend');
  d.input.value = 'Lobby';
  await new Promise(resolve => setTimeout(resolve, 10));
  assert.deepEqual(d.calls, [{token: 1, action: 1, value: 'Lobby'}]);
});
