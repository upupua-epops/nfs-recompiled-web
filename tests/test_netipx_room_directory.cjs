'use strict';

const assert = require('node:assert/strict');
const { test } = require('node:test');
const { createNamedRooms } = require('./netipx17d_named_rooms.cjs');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const vm = require('node:vm');

const control = (op, id, value, suffix = []) => Buffer.from([0x17, 0x41, op, id, value, ...suffix]);
const node = value => Buffer.from(value, 'hex');
const dirname = join(__dirname,'../experiments/netipx1');

test('directory requires an admitted live HOST and preserves identity across name reuse', async () => {
  const launch = [];
  const router = createNamedRooms((owner, settings) => new Promise(resolve => {
    launch.push({owner, settings, resolve});
  }), () => {}, {directory: true});
  const sockets = Object.fromEntries(['ownerA','ownerB','hostA','hostB','hostC','guest','observer']
    .map(name => [name, {}]));
  const peers = new Map(Object.entries(sockets).map(([name,socket],index) =>
    [socket,{id:'02000000000'+(index+1)}]));
  const id = name => peers.get(sockets[name]).id;
  const send = (name, packet) => router.receive(sockets[name], packet, peers, () => {});
  const flush = () => new Promise(setImmediate);
  const announce = (host, owner, name, attrs) => {
    const wire = Buffer.alloc(187);
    wire.writeUInt16BE(0x4000,6);
    wire.writeUInt16BE(0x4000,8);
    wire.writeUInt32BE(0xea646563,11);
    node(id(host)).copy(wire,23);
    wire.writeUInt16BE(0x4000,29);
    wire.write(name,55,'ascii');
    Buffer.from(attrs).copy(wire,87);
    assert(router.allowNative(sockets[host],sockets[owner],wire));
  };
  const create = async (owner, host, name, attrs) => {
    send(owner, control(5,1,0,Buffer.from(name)));
    await flush();
    send(host, Buffer.from([0x17,0x41,0,...node(launch.at(-1).settings.roomKey)]));
    assert(!router.listRooms().some(row => row.host===id(host)));
    announce(host,owner,name,attrs);
    assert(!router.listRooms().some(row => row.host===id(host)));
    send(host,control(17,7,2,node(id(owner))));
    const row = router.listRooms().find(row => row.host===id(host));
    assert.equal(row.name,name);
    assert.deepEqual(row.attributes,attrs);
    assert.match(row.id,/^[0-9a-f]{32}$/);
    assert.notEqual(row.id,launch.at(-1).settings.roomKey);
    return row;
  };

  const a = await create('ownerA','hostA','Alpha',[1,2,3,4]);
  const b = await create('ownerB','hostB','Bravo',[5,6,7,8]);
  assert.deepEqual(router.listRooms(),[a,b]);
  assert.deepEqual([a.humans,a.capacity],[1,16]);
  const join = Buffer.alloc(151);
  node(id('hostA')).copy(join,0);
  join.writeUInt16BE(0x4000,6);
  join.writeUInt16BE(0x4000,8);
  join.writeUInt32BE(0xea616464,11);
  join.writeUInt32BE(3,15);
  node(id('hostA')).copy(join,23);
  node(id('guest')).copy(join,59);
  router.beforeNative(sockets.guest,join,peers,()=>{});
  assert.deepEqual(router.listRooms(a.id),[a], 'a pending Join holds a slot without raising the count');
  join.writeUInt32BE(4,15);
  router.beforeNative(sockets.guest,join,peers,()=>{});
  assert.deepEqual(router.listRooms(a.id),[a], 'the retry reuses the pending slot');
  const accepted = Buffer.alloc(47);
  accepted.writeUInt16BE(0x4000,6);
  accepted.writeUInt16BE(0x4000,8);
  accepted.writeUInt32BE(0xea727370,11);
  accepted.writeUInt32BE(3,15);
  accepted.writeUInt32BE(1,39);
  assert(router.allowNative(sockets.hostA,sockets.guest,accepted));
  assert.deepEqual(router.listRooms(a.id),[a], 'the old response cannot accept the retry');
  accepted.writeUInt32BE(4,15);
  assert(router.allowNative(sockets.hostA,sockets.guest,accepted));
  assert.deepEqual(router.listRooms(a.id),[a], 'a late success is not a member until EA publishes its lobby profile');
  const profile = Buffer.alloc(117);
  node(id('hostA')).copy(profile);
  profile.writeUInt16BE(0x4000,6);
  profile.writeUInt16BE(0x4000,8);
  profile.writeUInt32BE(0xea646174,11);
  profile[15] = 0xfe;
  profile[16] = 96;
  profile.writeUInt32LE(3,21);
  profile.writeUInt32LE(1,25);
  profile.write('Guest',30,'ascii');
  router.beforeNative(sockets.guest,profile,peers,()=>{});
  assert.deepEqual(router.listRooms(a.id),[{...a,humans:2}]);
  const leave = Buffer.alloc(15);
  leave.writeUInt16BE(0x4000,6);
  leave.writeUInt16BE(0x4000,8);
  leave.writeUInt32BE(0xea6f7574,11);
  assert(router.allowNative(sockets.hostA,sockets.guest,leave));
  await flush();
  assert.deepEqual(router.listRooms(a.id),[a]);
  send('hostA',control(20,8,5,node(id('ownerA'))));
  assert.deepEqual(router.listRooms(),[b]);
  assert.deepEqual(router.listRooms(a.id),[]);
  router.close(sockets.hostA);
  launch[0].resolve();
  await flush();
  await flush();
  const replacement = await create('ownerA','hostC','Alpha',[1,2,3,4]);
  assert.notEqual(replacement.id,a.id);
  assert.deepEqual(router.listRooms(a.id),[]);
  assert.deepEqual(router.listRooms(b.id),[b]);
  launch.forEach(entry => entry.resolve());
});

test('browser sends expired joins to the exact ID and drops late menu results', async () => {
  const notices = {};
  let releaseFetch;
  const reports = [], paths = [];
  let active = true;
  const context = vm.createContext({
    document: {createElement:()=>({setAttribute(){}})},
    AbortController, setTimeout, clearTimeout, performance, TextEncoder,
    fetch(path) {
      paths.push(path);
      if (path === '/netipx1/rooms')
        return new Promise(resolve => { releaseFetch=resolve; });
      return Promise.resolve({ok:true,json:async()=>({rooms:[]})});
    },
  });
  vm.runInContext(readFileSync(join(dirname,'browser.js'),'utf8'),context);
  vm.runInContext(readFileSync(join(dirname,'room_directory.js'),'utf8'),context);
  const module = {
    _nfs_ipx_directory_enable(){},
    _nfs_ipx_directory_buffer:()=>0,
    _nfs_ipx_directory_result(generation,count) {
      reports.push({generation,count,active});
      return Number(active);
    },
    _nfs_ipx_directory_join_result(ticket,allowed) {
      reports.push({ticket,allowed});
      return 1;
    },
  };
  context.installRoomDirectory(module,{append:status=>{notices.status=status;}},()=>{});
  const pending=module.readRoomDirectory(8);
  active=false;
  releaseFetch({ok:true,json:async()=>({rooms:[]})});
  await pending;
  assert.deepEqual(reports,[{generation:8,count:0,active:false}]);
  assert.equal(notices.status.hidden,true);
  await module.checkRoomDirectoryJoin(9,0xadbeedfe,0,0,0,2,0x300);
  assert.equal(paths.at(-1),'/netipx1/rooms/feedbead000000000000000000000000');
  assert.deepEqual(reports.at(-1),{ticket:9,allowed:0});
  assert.match(notices.status.textContent,/no longer available/);
});

test('native readiness and the SAP fallback notify only the assigned creator before admission', async () => {
  const launches = [], messages = [], events = [];
  const peers = new Map(['ownerA','ownerB','hostA','hostB'].map((key,index) =>
    [key,{id:'02000000000'+(index+1)}]));
  const router = createNamedRooms((owner,settings) => new Promise(resolve =>
    launches.push({owner,settings,resolve})), event=>events.push(event),
  {directory:true,directCreate:true});
  const output = (socket,packet) => messages.push([socket,packet]);
  const send = (socket,packet) => router.receive(socket,packet,peers,output);
  const nativeReady = control(28,0,0);
  send('ownerA',control(5,9,0,Buffer.from('Alpha')));
  send('ownerB',control(5,4,0,Buffer.from('Bravo')));
  await new Promise(setImmediate);
  for (const [index, owner, host, request] of [[0,'ownerA','hostA',9],[1,'ownerB','hostB',4]]) {
    const hostNode = node(peers.get(host).id);
    const beforeAssignment = messages.length;
    send(host,nativeReady);
    assert.equal(messages.length,beforeAssignment);
    send(host,Buffer.from([0x17,0x41,0,...node(launches[index].settings.roomKey)]));
    const assignment = messages.find(([target,packet]) => target===owner && packet[2]===24)[1];
    assert.equal(assignment.length,27);
    assert.equal(assignment[3],request);
    assert(assignment.subarray(5,11).equals(hostNode));
    assert.notEqual(assignment.subarray(11).toString('hex'),launches[index].settings.roomKey);
    const sap = Buffer.alloc(77);
    sap.fill(0xff,0,6);
    sap.writeUInt16BE(0x0452,6);
    sap.writeUInt16BE(0x0452,8);
    // The client sends zero here. The relay marks broadcasts on delivery.
    sap.writeUInt32BE(0x000208be,11);
    sap.write('EAGAME.',15,'ascii');
    hostNode.copy(sap,67);
    sap.writeUInt16BE(0x4000,73);
    const count=messages.length;
    send(owner,nativeReady);
    send(host,control(28,0,1));
    assert.equal(messages.length,count);
    router.beforeNative(owner,sap,peers,output);
    assert.equal(messages.length,count);
    sap[73]=0;
    router.beforeNative(host,sap,peers,output);
    assert.equal(messages.length,count);
    sap[73]=0x40;
    if (index === 0) {
      send(host,nativeReady);
      assert.equal(messages.length,count+1);
      send(host,nativeReady);
      assert.equal(messages.length,count+1);
    }
    router.beforeNative(host,sap,peers,output);
    router.beforeNative(host,sap,peers,output);
    assert.equal(messages.length,count+1);
    const [target,ready]=messages.at(-1);
    assert.equal(target,owner);
    assert(ready.equals(Buffer.concat([Buffer.from([0x17,0x41,27,request,0]),assignment.subarray(5)])));
    assert.deepEqual(router.listRooms(assignment.subarray(11).toString('hex')),[]);
    send(host,control(17,7,2,node(peers.get(owner).id)));
    const row=router.listRooms(assignment.subarray(11).toString('hex'))[0];
    assert.equal(row.host,peers.get(host).id);
    assert.equal(row.name,index===0?'Alpha':'Bravo');
  }
  assert.deepEqual(events.filter(event=>event.event==='created-room-accepting').map(event=>event.source),
    ['native-create','sap']);
  launches.forEach(entry=>entry.resolve());
});
