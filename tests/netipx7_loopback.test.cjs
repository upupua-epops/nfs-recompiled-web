'use strict';

const assert = require('node:assert/strict');
const { fork } = require('node:child_process');
const { randomBytes } = require('node:crypto');
const { once } = require('node:events');
const http = require('node:http');
const { setTimeout: wait } = require('node:timers/promises');
const { performance } = require('node:perf_hooks');
const { test } = require('node:test');
const { createLab } = require('./netipx7_loopback.cjs');

const deadline = () => ({ signal: AbortSignal.timeout(3000) });
async function endpoint(url) {
  const ws = new WebSocket(url);
  ws.binaryType = 'arraybuffer';
  const frames = [];
  const closed = once(ws, 'close');
  const first = once(ws, 'message', deadline());
  const node = Buffer.from((await first)[0].data);
  ws.addEventListener('message', event => frames.push(Buffer.from(event.data)));
  return { ws, node, frames, closed };
}

function send(peer, destination, sequence) {
  const datagram = Buffer.alloc(13);
  destination.copy(datagram);
  datagram.writeUInt16BE(0x4000, 6);
  datagram.writeUInt16BE(0x452, 8);
  datagram.writeUInt16BE(sequence, 11);
  peer.ws.send(datagram);
}
async function until(condition) {
  const end = performance.now() + 3000;
  while (!condition()) {
    assert.ok(performance.now() < end, 'Timed out waiting for observable transport state');
    await wait(2);
  }
}
async function rig(t, profile, deferred = false) {
  const events = [], routed = [];
  const relay = createLab({ profile, deferred, log: event => events.push(event),
                           trace: event => routed.push(event) });
  const port = await relay.listen();
  let open = true;
  const close = async () => { if (open) { open = false; await relay.close(); } };
  t.after(close);
  const url = `ws://127.0.0.1:${port}/netipx1/ipx2`;
  assert.equal(relay.server.address().address, '127.0.0.1');
  return { relay, url, events, routed, close };
}
const keyOf = (a,b) => a.node.toString('hex') + '>' + b.node.toString('hex');
const sequenceOf = frames => frames.map(frame => frame.readUInt16BE(11));

function rejectedUpgrade(port, path) {
  return new Promise((resolve, reject) => {
    const request = http.get({ host: '127.0.0.1', port, path, ...deadline(), headers: {
      Connection: 'Upgrade', Upgrade: 'websocket', 'Sec-WebSocket-Version': '13',
      'Sec-WebSocket-Key': randomBytes(16).toString('base64'),
    } }, response => { response.resume(); resolve(response.statusCode); });
    request.on('error', reject);
    request.on('upgrade', (_, socket) => { socket.destroy(); reject(Error('Unexpected upgrade')); });
  });
}

if (process.argv[2] === '--abrupt-endpoint') {
  endpoint(process.argv[3]).then(peer => {
    process.once('message', instruction => send(peer, Buffer.from(instruction, 'hex'), 1));
    process.send(peer.node.toString('hex'));
  }).catch(error => { console.error(error); process.exitCode = 1; });
} else {
  test('dedicated IPX transport has room for 10 endpoints on its own path', async t => {
    assert.throws(() => createLab({ maxEndpoints: 9, dedicatedIpx: true }), /isolated 10 endpoint/);
    assert.throws(() => createLab({ maxEndpoints: 10, dedicatedIpx: true, profile: 'loss' }), /control profile/);
    const relay = createLab({ maxEndpoints: 10, dedicatedIpx: true });
    const port = await relay.listen();
    t.after(relay.close);
    assert.equal(relay.server.address().address, '127.0.0.1');
    assert.equal(await rejectedUpgrade(port, '/netipx1/ipx9'), 403);
    const url = `ws://127.0.0.1:${port}/netipx1/ipx17a`;
    const peers = [];
    for (let index = 0; index < 10; ++index) peers.push(await endpoint(url));
    assert.equal(new Set(peers.map(peer => peer.node.toString('hex'))).size, 10);
    assert.equal(await rejectedUpgrade(port, '/netipx1/ipx17a'), 503);

    const [first] = peers, last = peers.at(-1);
    send(last, first.node, 1);
    send(last, first.node, 2);
    send(first, last.node, 3);
    await until(() => first.frames.length === 2 && last.frames.length === 1);
    assert.deepEqual(sequenceOf(first.frames), [1, 2]);
    assert.deepEqual(sequenceOf(last.frames), [3]);
    assert.ok(peers.slice(1, -1).every(peer => peer.frames.length === 0));

    last.ws.close(1000);
    await last.closed;
    await until(() => relay.snapshot().peers.length === 9);
    const replacement = await endpoint(url);
    assert.ok(!peers.some(peer => peer.node.equals(replacement.node)));
    send(replacement, first.node, 4);
    await until(() => first.frames.length === 3);
    assert.deepEqual(sequenceOf(first.frames), [1, 2, 4]);
  });
  test('isolated IPX9 endpoint capacity, routing and reuse', async t => {
    assert.throws(() => createLab({ maxEndpoints: 9 }), /capacity must be 2\.\.8/);
    assert.throws(() => createLab({ maxEndpoints: 10, ipxNine: true }), /isolated 8\/9/);
    const relay = createLab({ maxEndpoints: 9, ipxNine: true });
    const port = await relay.listen();
    t.after(relay.close);
    assert.equal(relay.server.address().address, '127.0.0.1');
    assert.equal(await rejectedUpgrade(port, '/netipx1/ipx2'), 403);
    const url = `ws://127.0.0.1:${port}/netipx1/ipx9`;
    const peers = [];
    for (let index = 0; index < 9; ++index) peers.push(await endpoint(url));
    const initialNodes = peers.map(peer => peer.node.toString('hex'));
    assert.equal(new Set(initialNodes).size, 9);
    assert.equal(await rejectedUpgrade(port, '/netipx1/ipx9'), 503);
    const host = peers[0], last = peers[8];
    send(last, host.node, 10);
    send(last, host.node, 11);
    send(host, last.node, 12);
    await until(() => host.frames.length === 2 && last.frames.length === 1);
    assert.deepEqual(sequenceOf(host.frames), [10, 11]);
    assert.deepEqual(sequenceOf(last.frames), [12]);
    assert.ok(peers.slice(1, 8).every(peer => peer.frames.length === 0));
    last.ws.close(1000);
    await last.closed;
    await until(() => relay.snapshot().peers.length === 8);
    const replacement = await endpoint(url);
    const newNode = replacement.node.toString('hex');
    assert.ok(!initialNodes.includes(newNode));
    send(replacement, host.node, 13);
    await until(() => host.frames.length === 3);
    assert.deepEqual(sequenceOf(host.frames), [10, 11, 13]);
    console.log(JSON.stringify({ initialNodes, rejectedTenth: 503, newNode, received: sequenceOf(host.frames) }));
  });
  for (const profile of ['control', 'fixed', 'jitter', 'loss', 'burst']) {
    test(profile, async t => {
      const { relay, url, routed } = await rig(t, profile);
      const host = await endpoint(url), client = await endpoint(url);
      const key = keyOf(client, host);
      const sequence = Array.from({ length: 128 }, (_, i) => i + 1);
      const omitted = profile === 'loss' ? [64, 128] : profile === 'burst' ? [9, 10, 11] : [];
      const expected = sequence.filter(n => !omitted.includes(n));
      for (const n of sequence) send(client, n % 2 ? host.node : Buffer.alloc(6, 255), n);
      send(host, client.node, 200);
      await until(() => host.frames.length === expected.length && client.frames.length === 1 &&
                        relay.snapshot().links[key].received === 128);
      assert.deepEqual(sequenceOf(host.frames), expected);
      assert.deepEqual(sequenceOf(client.frames), [200]);
      for (let i = 0; i < host.frames.length; i++) {
        const packet = host.frames[i];
        assert.deepEqual(packet.subarray(0, 6), client.node);
        assert.deepEqual([...packet.subarray(6, 11)], [0x40, 0, 4, 0x52, Number(expected[i] % 2 === 0)]);
        assert.equal(packet.length, 13);
      }
      const forward = routed.filter(row => row.key === key && row.event === 'forward');
      const stats = relay.snapshot();
      assert.deepEqual(routed.filter(row => row.key === key && row.event === 'drop').map(row => row.sequence), omitted);
      assert.equal(stats.links[key].pending, 0);
      assert.equal(stats.links[key].lost, omitted.length);
      assert.equal(stats.links[key].forwarded, expected.length);
      assert.deepEqual(stats.peers.map(peer => peer.received), [1, 128]);
      if (profile === 'fixed') assert.ok(forward.every(row => row.age >= 45 && row.delay === 45));
      if (profile === 'jitter') {
        assert.deepEqual(forward.slice(0, 5).map(row => row.delay), [21, 10, 25, 28, 33]);
        assert.ok(forward.every(row => row.age >= row.delay && row.delay >= 10 && row.delay <= 35));
      }
      console.log(JSON.stringify({ profile, ...stats,
        minAge: Math.min(...forward.map(row => row.age)), maxAge: Math.max(...forward.map(row => row.age)) }));
    });
  }
  test('abrupt CLIENT exit, no relay peer notice, fresh endpoint', async t => {
    const { relay, url, events } = await rig(t);
    const host = await endpoint(url);
    const client = fork(__filename, ['--abrupt-endpoint', url], { execArgv: [], stdio: ['ignore','ignore','inherit','ipc'] });
    t.after(() => { if (client.exitCode === null && !client.signalCode) client.kill(); });
    const [oldNode] = await once(client, 'message', deadline());
    client.send(host.node.toString('hex'));
    await until(() => host.frames.length === 1);
    const exited = once(client, 'exit', deadline());
    client.kill('SIGKILL');
    assert.equal((await exited)[1], 'SIGKILL');
    await until(() => relay.snapshot().peers.length === 1);
    send(host, Buffer.from(oldNode, 'hex'), 2);
    await until(() => relay.snapshot().peers[0].unroutable === 1);
    assert.equal(host.ws.readyState, WebSocket.OPEN);
    assert.deepEqual(sequenceOf(host.frames), [1]);
    assert.deepEqual(relay.snapshot().links, {});
    const replacement = await endpoint(url);
    assert.notEqual(replacement.node.toString('hex'), oldNode);
    send(replacement, host.node, 3);
    await until(() => host.frames.length === 2);
    assert.deepEqual(sequenceOf(host.frames), [1, 3]);
    console.log(JSON.stringify({ scenario: 'client-exit', events, ...relay.snapshot() }));
  });
  test('HOST closes normally, survivor stays connected and a new endpoint can route', async t => {
    const { relay, url, events } = await rig(t);
    const host = await endpoint(url), client = await endpoint(url);
    send(client, host.node, 1);
    await until(() => host.frames.length === 1);
    host.ws.close(1000);
    await until(() => host.ws.readyState === WebSocket.CLOSED && relay.snapshot().peers.length === 1);
    assert.equal((await host.closed)[0].code, 1000);
    assert.equal(client.ws.readyState, WebSocket.OPEN);
    send(client, host.node, 2);
    await until(() => relay.snapshot().peers[0].unroutable === 1);
    assert.deepEqual(relay.snapshot().links, {});
    const replacement = await endpoint(url);
    assert.notDeepEqual(replacement.node, host.node);
    send(client, replacement.node, 3);
    await until(() => replacement.frames.length === 1);
    assert.deepEqual(sequenceOf(replacement.frames), [3]);
    console.log(JSON.stringify({ scenario: 'host-exit', events, ...relay.snapshot() }));
  });
  test('relay stops with no active fault profile and both transports close', async t => {
    const { relay, url, close, events } = await rig(t);
    const host = await endpoint(url), client = await endpoint(url);
    send(client, host.node, 1);
    await until(() => host.frames.length === 1);
    await close();
    await until(() => relay.snapshot().peers.length === 0 &&
                      [host, client].every(peer => peer.ws.readyState === WebSocket.CLOSED));
    assert.deepEqual(relay.snapshot().links, {});
    const codes = await Promise.all([host.closed, client.closed]).then(rows => rows.map(row => row[0].code));
    assert.deepEqual(codes, [1006, 1006]);
    const fresh = await rig(t);
    const left = await endpoint(fresh.url), right = await endpoint(fresh.url);
    send(right, left.node, 2);
    await until(() => left.frames.length === 1);
    assert.deepEqual(sequenceOf(left.frames), [2]);
    console.log(JSON.stringify({ scenario: 'relay-stops', codes, events, ...relay.snapshot() }));
  });
  test('closing a destination purges a live queue and does not replay on replacement', async t => {
    const { relay, url, events } = await rig(t, 'fixed');
    const host = await endpoint(url), client = await endpoint(url);
    const key = keyOf(client, host);
    send(client, host.node, 10);
    await until(() => relay.snapshot().links[key]?.pending === 1);
    host.ws.close(1000);
    await until(() => events.some(event => event.event === 'link-close' && event.key === key));
    const ended = events.find(event => event.event === 'link-close' && event.key === key);
    assert.equal(ended.purged, 1);
    assert.equal(ended.pending, 0);
    const replacement = await endpoint(url);
    send(client, replacement.node, 11);
    await until(() => replacement.frames.length === 1);
    assert.deepEqual(sequenceOf(replacement.frames), [11]);
    assert.equal(host.frames.length, 0);
    console.log(JSON.stringify({ scenario: 'queue-cleanup', ...ended }));
  });
  test('a fresh pair reapplies the profile without reusing node identities', async t => {
    const { relay, url, routed } = await rig(t, 'fixed');
    const first = await endpoint(url), second = await endpoint(url);
    first.ws.close();
    second.ws.close();
    await until(() => relay.snapshot().peers.length === 0);
    const host = await endpoint(url), client = await endpoint(url);
    assert.equal(new Set([first, second, host, client].map(peer => peer.node.toString('hex'))).size, 4);
    assert.deepEqual(relay.snapshot().peers.map(peer => peer.slot), [1, 2]);
    send(client, host.node, 12);
    await until(() => host.frames.length === 1);
    assert.deepEqual(sequenceOf(host.frames), [12]);
    assert.equal(routed.length, 1);
    assert.equal(routed[0].sequence, 1);
    assert.ok(routed[0].age >= 45);
  });
  test('deferred burst passes all pre-arm traffic and starts its ordinal at arm', async t => {
    const { relay, url, routed } = await rig(t, 'burst', true);
    assert.equal(relay.arm(), false);
    const host = await endpoint(url), client = await endpoint(url);
    for (let n=1; n<=16; n++) send(client, host.node, n);
    await until(() => host.frames.length === 16);
    assert.equal(relay.arm(), true);
    assert.equal(relay.arm(), false);
    for (let n=17; n<=28; n++) send(client, host.node, n);
    await until(() => host.frames.length === 25);
    assert.deepEqual(routed.filter(e => e.event === 'drop').map(e => e.ordinal), [9, 10, 11]);
    assert.deepEqual(sequenceOf(host.frames), Array.from({length:28}, (_,i)=>i+1)
      .filter(n=>n<25||n>27));
  });
}
