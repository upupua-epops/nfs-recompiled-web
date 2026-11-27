const assert = require('node:assert/strict');
const test = require('node:test');
const {nfsMenuPoint, bindNfsMenuMouse} = require('../web/menu-mouse.js');

function target() {
  const listeners = new Map();
  return {
    addEventListener(type, fn) { listeners.set(type, fn); },
    emit(type, fields = {}) { listeners.get(type)?.(fields); },
  };
}

test('maps viewport coordinates into the current backing image', () => {
  let rect = {left: 136, top: 95, width: 800, height: 600};
  const canvas = {width: 640, height: 480, getBoundingClientRect: () => rect};
  assert.deepEqual(nfsMenuPoint(canvas, 536, 395), [320, 240]);
  assert.deepEqual(nfsMenuPoint(canvas, 136, 95), [0, 0]);
  assert.equal(nfsMenuPoint(canvas, 135, 395), null);
  assert.equal(nfsMenuPoint(canvas, 936, 395), null);
  assert.equal(nfsMenuPoint(canvas, 536, 695), null);
  rect = {left: 50, top: 220, width: 1440, height: 810};
  Object.assign(canvas, {width: 1920, height: 1080});
  assert.deepEqual(nfsMenuPoint(canvas, 770, 625), [960, 540]);
  assert.equal(nfsMenuPoint(canvas, 770, 219), null);
  rect.width = 0;
  assert.equal(nfsMenuPoint(canvas, 50, 625), null);
});

test('a primary trusted mouse click submits once and rejects the bands', () => {
  const doc = target();
  const canvas = Object.assign(target(), {width: 640, height: 480,
    getBoundingClientRect: () => ({left: 60, top: 0, width: 320, height: 240})});
  const received = [];
  bindNfsMenuMouse(doc, canvas, (...args) => received.push(args));
  const click = {isTrusted: true, button: 0, detail: 1, clientX: 220, clientY: 120};
  canvas.emit('pointerdown', click);
  canvas.emit('pointerup', click);
  canvas.emit('click', click);
  canvas.emit('dblclick', click);
  canvas.emit('click', {...click, detail: 0});
  canvas.emit('click', {...click, button: 2});
  canvas.emit('click', {...click, isTrusted: false});
  canvas.emit('click', {...click, clientX: 59});
  canvas.emit('pointermove', {...click, pointerType: 'touch'});
  canvas.emit('pointermove', {...click, pointerType: 'mouse'});
  doc.hidden = true;
  canvas.emit('click', click);
  doc.emit('visibilitychange');
  assert.deepEqual(received, [[320, 240, 1], [320, 240, 0], [0, 0, -1]]);
});
