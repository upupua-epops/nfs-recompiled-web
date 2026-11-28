const assert = require('node:assert/strict');
const test = require('node:test');
const {nfsMenuPoint, bindNfsMenuMouse} = require('../web/menu-mouse.js');

function target() {
  const listeners = new Map();
  return {
    addEventListener(type, fn) { listeners.set(type, fn); },
    emit(type, fields = {}) { listeners.get(type)?.({type, ...fields}); },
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

test('drops early mouse and touch calls, including a press completed after readiness', () => {
  const doc = target();
  const canvas = Object.assign(target(), {width: 640, height: 480,
    getBoundingClientRect: () => ({left: 0, top: 0, width: 320, height: 240})});
  const received = [];
  let ready = false;
  bindNfsMenuMouse(doc, canvas, (...args) => received.push(args), () => ready);
  const point = {isTrusted: true, button: 0, detail: 1, clientX: 160, clientY: 120};
  canvas.emit('pointermove', {...point, pointerType: 'mouse'});
  canvas.emit('blur');
  doc.emit('fullscreenchange');
  canvas.emit('pointerdown', {...point, pointerType: 'touch'});
  ready = true;
  canvas.emit('click', point);
  assert.deepEqual(received, []);
  canvas.emit('pointerdown', {...point, pointerType: 'touch'});
  canvas.emit('click', point);
  assert.deepEqual(received, [[320, 240, 1]]);
});

test('a native car-list swipe moves by rows and suppresses the release click', () => {
  const doc = target();
  const canvas = Object.assign(target(), {width: 640, height: 480,
    getBoundingClientRect: () => ({left: 20, top: 10, width: 320, height: 240})});
  const received = [], steps = [];
  bindNfsMenuMouse(doc, canvas, (...args) => received.push(args), undefined, undefined, {
    begin: (x, y) => x >= 100 && x < 220 && y >= 80 && y < 220 ? {token:7, step:0} : null,
    move: (token, count) => { steps.push([token,count]); return true; },
  });
  const press = {identifier:2,clientX:100,clientY:95};
  const send = (type, ...touches) => {
    let consumed = false;
    canvas.emit(type,{isTrusted:true,cancelable:true,touches,changedTouches:touches,
      preventDefault() { consumed = true; }});
    assert(consumed);
  };
  send('touchstart', press);
  send('touchmove', {...press,clientY:71});
  send('touchend', {...press,clientY:71});
  assert.deepEqual(steps, [[7,3]]);
  assert.deepEqual(received, []);
  send('touchstart', press);
  send('touchend', press);
  assert.deepEqual(received, [[160,170,1]]);
});

test('a native arrow tap queues one step and never reaches row selection', () => {
  const doc = target();
  const canvas = Object.assign(target(), {width: 640, height: 480,
    getBoundingClientRect: () => ({left: 20, top: 10, width: 320, height: 240})});
  const clicks = [], steps = [];
  let token = 7;
  bindNfsMenuMouse(doc, canvas, (...args) => clicks.push(args), undefined, undefined, {
    begin: (x, y) => x < 120 ? {token, step:y < 100 ? -1 : 1} : {token, step:0},
    move: (token, count) => { steps.push([token,count]); return true; },
  });
  const press = {identifier:2,clientX:76,clientY:115};
  const send = type => canvas.emit(type,
    {isTrusted:true,cancelable:true,touches:[press],changedTouches:[press],preventDefault() {}});
  send('touchstart');
  send('touchend');
  assert.deepEqual(steps, [[7,1]]);
  send('touchstart');
  token++;
  send('touchend');
  assert.deepEqual(steps, [[7,1]]);
  assert.deepEqual(clicks, []);
});

test('wheel and trackpad accumulate rows only over the open list', () => {
  const doc = target();
  const canvas = Object.assign(target(), {width: 640, height: 480,
    getBoundingClientRect: () => ({left: 20, top: 10, width: 320, height: 240})});
  const steps = [];
  bindNfsMenuMouse(doc, canvas, () => assert.fail('wheel generated a click'), undefined, undefined, {
    begin: (x, y) => y >= 160 && y < 240 ? {token:7, step:0} : null,
    move: (token, count) => { steps.push([token,count]); return true; },
  });
  const wheel = (deltaY, clientY=100) => {
    let prevented = false;
    canvas.emit('wheel', {isTrusted:true,deltaY,deltaX:0,deltaMode:0,clientX:100,clientY,
      preventDefault() { prevented=true; }});
    return prevented;
  };
  assert(wheel(14));
  assert(wheel(19));
  assert(!wheel(140,50));
  assert(wheel(-96));
  assert.deepEqual(steps, [[7,1],[7,-3]]);
});

test('touching a row cancels queued scroll and ignores a row that moved meanwhile', () => {
  const doc = target();
  const canvas = Object.assign(target(), {width:640,height:480,
    getBoundingClientRect:()=>({left:0,top:0,width:640,height:480})});
  const clicks = [], cancelled = [];
  let first = 2;
  bindNfsMenuMouse(doc, canvas, (...args)=>clicks.push(args), undefined, undefined, {
    begin:()=>({token:7,step:0,first}),
    cancel:token=>cancelled.push(token)
  });
  const touch = {identifier:1,clientX:175,clientY:112};
  const send = type => canvas.emit(type,{
    isTrusted:true,cancelable:true,touches:[touch],changedTouches:[touch],preventDefault(){}
  });
  send('touchstart');
  first++;
  send('touchend');
  assert.deepEqual(clicks, []);
  send('touchstart');
  send('touchend');
  assert.deepEqual(clicks, [[175,112,1]]);
  assert.deepEqual(cancelled, [7,7]);
});
