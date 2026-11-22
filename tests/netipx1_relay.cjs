'use strict';

const assert = require('node:assert/strict');
const { once } = require('node:events');
const { test } = require('node:test');
const { createRelay } = require('../experiments/net1/relay.cjs');

const wait = () => ({ signal: AbortSignal.timeout(3000) });

async function lan(t, name) {
  const server = createRelay({ port: 0, origins: [undefined], experimental: true, maxEndpoints: 4, ipxSession: name });
  const port = await server.listen();
  t.after(() => server.close());
  return { url: `ws://127.0.0.1:${port}/netipx1/${name}`, port };
}
async function join(url) {
  const ws = new WebSocket(url);
  ws.binaryType = 'arraybuffer';
  // Register the first receiver before opening. Relay assignment is immediate.
  const first = once(ws, 'message', wait());
  const closed = once(ws, 'close');
  const [message] = await first;
  const node = Buffer.from(message.data);
  return {
    ws, node, closed,
    next: async () => Buffer.from((await once(ws, 'message', wait()))[0].data),
    send(destination, sequence, size = 2) {
      const request = Buffer.alloc(11 + size, sequence);
      destination.copy(request);
      request.writeUInt16BE(0x4000, 6);
      request.writeUInt16BE(0x452, 8);
      request[10] = 0;
      ws.send(request);
    }
  };
}
test('IPX relay routes whole datagrams by node, preserves order, and isolates private LANs', async t => {
  const a = await lan(t, 'one');
  const b = await lan(t, 'two');
  const left = await join(a.url);
  const right = await join(a.url);
  const third = await join(a.url);
  const fourth = await join(a.url);
  const isolated = await join(b.url);
  assert.equal(new Set([left, right, third, fourth].map(peer => peer.node.toString('hex'))).size, 4);
  const fifth = new WebSocket(a.url);
  await once(fifth, 'error', wait());
  const wrong = new WebSocket(a.url.replace(/one$/, 'two'));
  await once(wrong, 'error', wait());
  const none = [];
  isolated.ws.addEventListener('message', event => none.push(event));
  left.ws.addEventListener('message', event => none.push(event));
  const fanout = [right.next(), third.next(), fourth.next()];
  left.send(Buffer.alloc(6, 255), 3);
  for (const packet of await Promise.all(fanout)) {
    assert.deepEqual(packet.subarray(0,6), left.node);
    assert.deepEqual([...packet.subarray(6)], [0x40,0,4,0x52,1,3,3]);
  }
  const order = [];
  third.ws.addEventListener('message', event => order.push(Buffer.from(event.data)));
  const unexpected = [];
  right.ws.addEventListener('message', event => unexpected.push(event));
  fourth.ws.addEventListener('message', event => unexpected.push(event));
  left.send(third.node, 5);
  left.send(third.node, 7, 1466);
  await new Promise((resolve, reject) => {
    const { signal } = wait();
    signal.addEventListener('abort', () => reject(signal.reason), {once: true});
    third.ws.addEventListener('message', () => { if (order.length === 2) resolve(); });
  });
  assert.deepEqual(order.map(packet => [packet[10], packet.at(-1), packet.length]), [[0,5,13],[0,7,1477]]);
  fourth.ws.close();
  await fourth.closed;
  const replacement = await join(a.url);
  assert.notDeepEqual(replacement.node, fourth.node);
  const next = replacement.next();
  left.send(replacement.node, 19);
  assert.equal((await next).at(-1), 19);
  assert.equal(none.length, 0);
  assert.equal(unexpected.length, 0);
});
