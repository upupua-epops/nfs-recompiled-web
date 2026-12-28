'use strict';

const assert = require('node:assert/strict');
const { test } = require('node:test');
const { createRoomFrames } = require('./netipx17a_room_frames.cjs');

test('native options, track variants and the HOST assists value travel through the opt-in room transport', () => {
  const key = '0123456789abcdef0123456789abcdef';
  const host = {}, creator = {};
  const creatorNode = Buffer.from('020000000002', 'hex');
  const peers = new Map([[host, {id: '020000000001'}], [creator, {id: creatorNode.toString('hex')}]]);
  for (const nativeOptions of [false, true]) {
    const frames = createRoomFrames(key, () => {}, null, {nativeOptions});
    const seen = [];
    const receive = (peer, bytes) => frames.receive(peer, Buffer.from(bytes), peers,
      (target, payload) => seen.push([target, [...payload]]));
    receive(host, [0x17, 0x41, 0, ...Buffer.from(key, 'hex')]);
    for (const [request, response, value] of [[34, 56, 1], [45, 61, 0x81], [46, 62, 0x81]]) {
      const option = [0x17, 0x41, request, 1, 1];
      const state = [0x17, 0x41, response, 1, value];
      receive(creator, option);
      receive(host, [...state, ...creatorNode]);
      assert.deepEqual(seen.splice(0), nativeOptions
        ? [[host, [...option, ...creatorNode]], [creator, state]] : []);
    }
  }
});

test('room requests use the sender connection identity and only the bound host can reply', () => {
  const key = '0123456789abcdef0123456789abcdef';
  const frames = createRoomFrames(key, () => {});
  const host = {}, creator = {}, guest = {};
  const peers = new Map([[host, {id: '020000000001'}], [creator, {id: '020000000002'}],
    [guest, {id: '020000000003'}]]);
  const seen = [];
  const receive = (peer, bytes) => frames.receive(peer, Buffer.from(bytes), peers,
    (destination, packet) => seen.push([destination, [...packet]]));
  const request = [0x17, 0x41, 3, 1, 1];
  assert.equal(receive(guest, [2, 0, 0, 0, 0, 2, 64, 0, 64, 0, 0, 1]), false);
  assert.equal(receive(guest, [0x17, 0x41, 0, ...Buffer.alloc(16)]), true);
  receive(creator, request);
  assert.deepEqual(seen.pop(), [creator, [0x17, 0x41, 19, 1, 0]]);
  receive(host, [0x17, 0x41, 0, ...Buffer.from(key, 'hex')]);
  receive(guest, [...request, 2, 0, 0, 0, 0, 2]);
  assert.equal(seen.length, 0);
  receive(guest, request);
  assert.deepEqual(seen.pop(), [host, [...request, 2, 0, 0, 0, 0, 3]]);
  const reply = [0x17, 0x41, 19, 1, 1];
  receive(guest, [...reply, 2, 0, 0, 0, 0, 2]);
  assert.equal(seen.length, 0);
  receive(host, [...reply, 2, 0, 0, 0, 0, 3]);
  assert.deepEqual(seen.pop(), [guest, reply]);
  const start = [0x17, 0x41, 20, 2, 5];
  receive(host, [...start, 2, 0, 0, 0, 0, 3]);
  assert.deepEqual(seen.splice(0), [[guest, start], [guest, [0x17, 0x41, 21, 0, 3]]]);
  receive(creator, request);
  assert.deepEqual(seen.pop(), [creator, [0x17, 0x41, 21, 0, 3]]);
  frames.close(host);
  receive(creator, request);
  assert.deepEqual(seen.pop(), [creator, [0x17, 0x41, 19, 1, 0]]);
});

test('on-demand Create reserves the actual sender and admits it before any guest', async () => {
  const key = '0123456789abcdef0123456789abcdef';
  const creator = {}, guest = {}, host = {};
  const peers = new Map([[creator, {id: '020000000002'}], [guest, {id: '020000000003'}]]);
  const calls = [], sent = [], finish = [];
  const frames = createRoomFrames(key, () => {}, node => {
    calls.push(node);
    return new Promise(resolve => finish.push(resolve));
  });
  const send = (client, op, id = 1, value = 0, ...rest) => frames.receive(client,
    Buffer.from([0x17, 0x41, op, id, value, ...rest]), peers,
    (target, packet) => sent.push([target, ...packet.subarray(2)]));
  send(guest, 1);
  assert.deepEqual(sent.pop(), [guest, 22, 0, 0]);
  assert.deepEqual(calls, []);
  send(creator, 5);
  send(guest, 5);
  send(guest, 5, 1, 0, ...Buffer.from('020000000002', 'hex'));
  await new Promise(setImmediate);
  assert.deepEqual(calls, ['020000000002']);
  peers.set(host, {id: '020000000004'});
  const [first, second, ...rest] = Buffer.from(key, 'hex');
  send(host, 0, first, second, ...rest);
  assert.equal(frames.allowNative(creator, host), true);
  assert.equal(frames.allowNative(host, guest), false);
  assert.equal(frames.allowNative(guest, host), false);

  send(guest, 17, 1, 2, ...Buffer.from('020000000002', 'hex'));
  assert.equal(frames.allowNative(host, guest), false);
  send(host, 17, 1, 2, ...Buffer.from('020000000002', 'hex'));
  assert.equal(frames.allowNative(host, guest), true);

  send(creator, 7, 2);
  assert.deepEqual(sent.pop(), [creator, 23, 2, 6]);
  send(host, 20, 3, 5, ...Buffer.from('020000000002', 'hex'));
  assert.deepEqual(sent.pop(), [creator, 20, 3, 5]);
  send(guest, 7, 4);
  assert.deepEqual(sent.pop(), [guest, 23, 4, 1]);
  const count = sent.length;
  send(guest, 7, 5, 0, ...Buffer.from('020000000002', 'hex'));
  assert.equal(sent.length, count);
  send(creator, 7, 6);
  assert.deepEqual(sent.pop(), [host, 7, 6, 0, ...Buffer.from('020000000002', 'hex')]);
  send(host, 23, 6, 5, ...Buffer.from('020000000002', 'hex'));
  assert.deepEqual(sent.pop(), [creator, 23, 6, 5]);

  frames.close(host);
  peers.delete(host);
  send(guest, 5);
  assert.equal(calls.length, 1);
  finish[0]();
  await new Promise(setImmediate);
  assert.deepEqual(sent.pop(), [guest, 22, 0, 0]);
  send(guest, 5);
  await new Promise(setImmediate);
  assert.deepEqual(calls, ['020000000002', '020000000003']);
  finish[1]();
});

test('successive native lobby owners inherit controls and traffic without changing reservation lifetime', async () => {
  const key = '0123456789abcdef0123456789abcdef';
  const host = {}, a = {}, b = {}, c = {};
  const peers = new Map([[a,{id:'020000000002'}],[b,{id:'020000000003'}],[c,{id:'020000000004'}]]);
  const sent = [], moved = [], events = [];
  let finish;
  const frames = createRoomFrames(key, e => events.push(e), () => new Promise(r => finish=r),
    {lobbyTraffic:true, roomRestart:true, ownerChanged:(client,node)=>moved.push([client,node])});
  const send = (client, op, id=1, value=0, node) => frames.receive(client,
    Buffer.concat([Buffer.from([0x17,0x41,op,id,value]),node?Buffer.from(node,'hex'):Buffer.alloc(0)]),peers,
    (target,packet)=>sent.push([target,...packet.subarray(2)]));
  send(a,5);await new Promise(setImmediate);
  peers.set(host,{id:'020000000001'});
  frames.receive(host,Buffer.concat([Buffer.from([0x17,0x41,0]),Buffer.from(key,'hex')]),peers,()=>{});
  send(host,17,1,2,peers.get(a).id);
  assert.equal(frames.joinable(),true);
  send(a,41,2,3);send(host,57,2,0x83,peers.get(a).id);
  // A plain disconnect or a reply forged by a client grants no authority.
  frames.close(a);peers.delete(a);
  send(c,17,3,2,peers.get(c).id);
  assert.deepEqual(moved,[]);
  send(host,17,3,1,peers.get(c).id);
  assert.deepEqual(moved,[]);
  send(host,17,4,2,peers.get(b).id);
  assert.deepEqual(moved,[[b,'020000000003']]);
  sent.length=0;frames.publishTraffic((target,p)=>sent.push([target,...p.subarray(2)]),b);
  assert.deepEqual(sent.pop(),[b,58,0,3]);
  send(b,41,5,4);send(host,57,5,0x84,peers.get(b).id);
  frames.close(b);peers.delete(b);
  send(host,17,6,4,peers.get(c).id);
  assert.deepEqual(moved,[[b,'020000000003'],[c,'020000000004']]);
  send(host,20,7,5,peers.get(c).id);
  send(c,8,8);assert.deepEqual(sent.pop(),[host,8,8,0,2,0,0,0,0,4]);
  peers.set(b,{id:'020000000003'});
  send(host,17,9,2,peers.get(b).id); // No migration during a race.
  assert.equal(moved.length,2);
  send(b,7,10);assert.deepEqual(sent.pop(),[b,23,10,1]);
  finish();await new Promise(setImmediate);
  assert.equal(frames.joinable(),false);
  assert.equal(events.filter(e=>e.event==='room-owner-migrated').length,2);
});
