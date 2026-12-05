const assert = require('node:assert/strict');
const {readFileSync} = require('node:fs');
const {test} = require('node:test');
const {runInNewContext} = require('node:vm');

const control = readFileSync('web/player-controls.js', 'utf8');
const bindVolume = runInNewContext(control + '\nbindNfsGameVolume');
const bindVisibility = runInNewContext(control + '\nbindNfsFullscreenVisibility');

function element() {
  return {
    events: new Map(), attributes: new Map(), disabled: true,
    setAttribute(name, value) { this.attributes.set(name, value); },
    removeAttribute(name) { this.attributes.delete(name); },
    toggleAttribute(name, force) { if (force) this.setAttribute(name, ''); else this.removeAttribute(name); },
    addEventListener(name, listener) { this.events.set(name, listener); }
  };
}

test('one game gain drives the slider, discrete shortcuts and stored preference', () => {
  const items = new Map([['nfs3.game-volume', '37']]);
  const win = {localStorage: {getItem: key => items.get(key) ?? null, setItem: (key, value) => items.set(key, value)}};
  const input = element(), output = {}, applied = [], rendered = [];
  const volume = bindVolume(win, input, output, value => { applied.push(value); return true; });
  volume.subscribe(value => rendered.push(value));
  assert.equal(input.disabled, true);
  assert.equal(output.value, '37%');
  volume.restore();
  assert.equal(input.disabled, false);
  assert.equal(volume.cycle(), true);
  assert.equal(input.value, '40');
  input.valueAsNumber = 73;
  input.events.get('input')();
  assert.deepEqual(applied, [37, 40, 73]);
  assert.deepEqual(rendered, [37, 40, 73]);
  assert.equal(items.get('nfs3.game-volume'), '73');
  assert.equal(bindVolume(win, element(), output, () => true).cycle(), true);
  assert.equal(output.value, '80%');
});

test('fullscreen reveals on interaction and hides again during a drive', () => {
  let driving = false, change, timer;
  const button = element(), canvas = element();
  const stage = {classList: {contains: () => driving}};
  const win = {
    MutationObserver: class { constructor(callback) { change = callback; } observe() {} },
    setTimeout(fn) { timer = fn; return 1; },
    clearTimeout() { timer = undefined; }
  };
  bindVisibility(win, stage, canvas, button);
  driving = true;
  change();
  assert(button.attributes.has('data-idle'));
  canvas.events.get('pointermove')({pointerType: 'mouse', buttons: 0});
  assert(!button.attributes.has('data-idle'));
  assert.equal(typeof timer, 'function');
  timer();
  assert(button.attributes.has('data-idle'));
  driving = false;
  change();
  assert(!button.attributes.has('data-idle'));
});
