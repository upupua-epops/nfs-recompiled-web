const assert = require('node:assert/strict');
const test = require('node:test');
const {bindNfsTouch, nfsTouchAxis, nfsTouchKeys} = require('../web/touch-controls.js');

function fixture({hasSelector = true, coarse = false, fine = false, points = 0} = {}) {
  function target() {
    const handlers = new Map();
    const captured = new Set();
    return {
      hidden: true, style: {setProperty(){}}, dataset: {},
      setAttribute(){}, removeAttribute(){},
      addEventListener(type, cb) { handlers.set(type, cb); },
      emit(type, event) { handlers.get(type)?.(event); },
      hasPointerCapture(id) { return captured.has(id); },
      setPointerCapture(id) { captured.add(id); },
      releasePointerCapture(id) { captured.delete(id); },
      getBoundingClientRect() { return {left:0, top:0, width:100, height:100}; }
    };
  }
  let state = 0;
  const events = [];
  const axes = [];
  const output = [];
  const doc = target(), canvas = target(), win = target(), mode = target();
  doc.hidden = false;
  const top=target(), right=target(), stick=target();
  const buttons=Object.fromEntries(['handbrake','horn','pursuit','spikes','shiftUp','shiftDown','camera','pause','recover','accelerator','brake']
    .map(action => [action, {...target(), dataset:{touch:action}}]));
  top.querySelector=name=>buttons[name.includes('recover')?'recover':'pause'];
  canvas.dispatchEvent = e => {events.push([e.type, e.code]); win.emit(e.type, e);};
  win.KeyboardEvent = class { constructor(type, data) { this.type=type; Object.assign(this,data); } };
  win.requestAnimationFrame = fn => { win.frame=fn; return 1; };
  win.cancelAnimationFrame = () => { win.frame=null; };
  mode.value = 'auto';
  win.navigator = {maxTouchPoints: points};
  win.matchMedia = query => ({matches: query === '(pointer: coarse)' ? coarse : fine});
  const stage = {querySelector: name => ({'.touch-top':top,'.touch-right':right,'.touch-stick':stick})[name],
    querySelectorAll: () => Object.values(buttons), classList:{toggle(){}}};
  bindNfsTouch({window:win,document:doc,canvas,stage,mode:hasSelector ? mode : undefined,state:()=>state,steering:axis=>axes.push(axis),audit:keys=>output.push(keys)});
  const pointer = (pointerId, clientX=50, clientY=50) => ({pointerId, button:0, clientX, clientY,
    isTrusted:true, pointerType:'touch', preventDefault(){}});
  return {doc,canvas,win,mode,stick,buttons,events,axes,output,pointer,
    state(value){state=value; win.frame?.();}};
}

test('Auto follows trusted touch and native phase, role and transmission', () => {
  const f=fixture();
  f.state(1);
  assert.equal(f.stick.hidden, true);
  f.doc.emit('pointerdown', {...f.pointer(1), isTrusted:false});
  assert.equal(f.stick.hidden, true);
  f.doc.emit('pointerdown', f.pointer(1));
  assert.equal(f.stick.hidden, false);
  assert.equal(f.buttons.horn.hidden, false);
  assert.equal(f.buttons.spikes.hidden, true);
  assert.equal(f.buttons.shiftUp.hidden, true);
  f.state(7);
  assert.equal(f.buttons.horn.hidden, true);
  assert.equal(f.buttons.pursuit.hidden, false);
  assert.equal(f.buttons.spikes.hidden, false);
  assert.equal(f.buttons.shiftDown.hidden, false);
  assert.equal(nfsTouchKeys.horn[0], 'KeyH');
  assert.equal(nfsTouchKeys.pursuit[0], 'KeyH');
  assert.equal(nfsTouchKeys.spikes[0], 'KeyS');
  f.mode.value='hide'; f.mode.emit('change');
  assert.equal(f.stick.hidden, true);
  f.mode.value='show'; f.mode.emit('change');
  assert.equal(f.stick.hidden, false);
  f.state(0);
  assert.equal(f.stick.hidden, true);
});

test('production enables touch automatically on tablets and after real touch on hybrids', () => {
  const tablet = fixture({hasSelector:false, coarse:true, points:5});
  tablet.state(1);
  assert.equal(tablet.stick.hidden,false);
  const hybrid = fixture({hasSelector:false, fine:true, points:10});
  hybrid.state(1);
  assert.equal(hybrid.stick.hidden,true);
  hybrid.doc.emit('pointerdown',{...hybrid.pointer(1),pointerType:'mouse'});
  assert.equal(hybrid.stick.hidden,true);
  hybrid.doc.emit('pointerdown',hybrid.pointer(2));
  assert.equal(hybrid.stick.hidden,false);
});

test('each touch owns a pedal, handbrake or steering independently', () => {
  const f=fixture(); f.mode.value='show'; f.mode.emit('change'); f.state(1);
  f.stick.emit('pointerdown', f.pointer(1,25));
  f.buttons.accelerator.emit('pointerdown', f.pointer(2));
  f.buttons.handbrake.emit('pointerdown', f.pointer(3));
  assert.deepEqual(f.output.at(-1), ['Steer:-57','ArrowUp','Space']);
  f.buttons.handbrake.emit('pointerup', f.pointer(3));
  assert.deepEqual(f.output.at(-1), ['Steer:-57','ArrowUp']);
  f.buttons.accelerator.emit('pointercancel', f.pointer(2));
  assert.deepEqual(f.output.at(-1), ['Steer:-57']);
  f.buttons.brake.emit('pointerdown', f.pointer(4));
  assert.deepEqual(f.output.at(-1), ['Steer:-57','ArrowDown']);
  f.canvas.emit('blur');
  assert.deepEqual(f.output.at(-1), []);
  assert.deepEqual(f.axes, [-57,0]);
});

test('horizontal steering has a dead zone and proportional native values', () => {
  assert.equal(nfsTouchAxis(3, 50).value, 0);
  assert.equal(nfsTouchAxis(-25, 50).value, -57);
  assert.equal(nfsTouchAxis(25, 50).value, 56);
  assert.equal(nfsTouchAxis(-90, 50).value, -128);
  assert.equal(nfsTouchAxis(90, 50).value, 127);
});

test('the same touch steers through centre while the accelerator stays down', () => {
  const f=fixture(); f.mode.value='show'; f.mode.emit('change'); f.state(1);
  f.buttons.accelerator.emit('pointerdown', f.pointer(1));
  f.stick.emit('pointerdown', f.pointer(2,25));
  f.stick.emit('pointermove', f.pointer(2,50));
  assert.deepEqual(f.output.at(-1), ['ArrowUp']);
  f.stick.emit('pointermove', f.pointer(2,75));
  assert.deepEqual(f.output.at(-1), ['Steer:56','ArrowUp']);
  f.stick.emit('pointerup', f.pointer(2));
  assert.deepEqual(f.output.at(-1), ['ArrowUp']);
  assert.deepEqual(f.axes, [-57,0,56,0]);
  assert.deepEqual(f.events, [['keydown','ArrowUp']]);
});

test('pause releases driving while preserving the native Escape sample', () => {
  const f=fixture(); f.mode.value='show'; f.mode.emit('change'); f.state(1);
  f.stick.emit('pointerdown', f.pointer(1,25));
  f.buttons.accelerator.emit('pointerdown', f.pointer(2));
  f.buttons.pause.emit('pointerdown', f.pointer(3));
  assert.deepEqual(f.events.slice(-2), [['keyup','ArrowUp'],['keydown','Escape']]);
  assert.deepEqual(f.axes, [-57,0]);
  f.buttons.pause.emit('pointerup', f.pointer(3));
  f.state(1);
  assert.deepEqual(f.events.at(-1), ['keydown','Escape']);
  f.state(9);
  assert.deepEqual(f.events.at(-1), ['keyup','Escape']);
  const count = f.events.length;
  f.state(0);
  assert.equal(f.events.length, count);
  f.state(1);
  f.buttons.pause.emit('pointerdown', f.pointer(4));
  f.canvas.emit('blur');
  assert.deepEqual(f.events.slice(-2), [['keydown','Escape'],['keyup','Escape']]);
});

test('release preserves the same pedal key held by the physical keyboard', () => {
  const f=fixture(); f.mode.value='show'; f.mode.emit('change'); f.state(1);
  f.win.emit('keydown',{isTrusted:true,code:'ArrowUp'});
  f.buttons.accelerator.emit('pointerdown',f.pointer(1));
  f.buttons.accelerator.emit('pointerup',f.pointer(1));
  assert.deepEqual(f.events, []);
  f.buttons.accelerator.emit('pointerdown',f.pointer(1));
  let prevented = false;
  f.win.emit('keyup',{isTrusted:true,code:'ArrowUp',stopImmediatePropagation(){prevented=true;}});
  assert(prevented);
  f.buttons.accelerator.emit('pointerup',f.pointer(1));
  assert.deepEqual(f.events, [['keyup','ArrowUp']]);
});

test('recovery uses the native R key for one sample in a supported race', () => {
  const f=fixture(); f.mode.value='show'; f.mode.emit('change');
  f.state(1);
  assert.equal(f.buttons.recover.hidden, true);
  f.state(17 | (12 << 8));
  assert.equal(f.buttons.recover.hidden, false);
  f.buttons.recover.emit('pointerdown', f.pointer(1));
  f.buttons.recover.emit('pointerup', f.pointer(1));
  assert.deepEqual(f.events, [['keydown','KeyR']]);
  f.state(17 | (13 << 8));
  assert.deepEqual(f.events, [['keydown','KeyR'],['keyup','KeyR']]);
});
