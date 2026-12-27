'use strict';

// Test-only wrapper around the existing WebSocket server and IPX session.
const { performance } = require('node:perf_hooks');
const { createRelay } = require('../experiments/net1/relay.cjs');
const ipxPath = require.resolve('../experiments/netipx1/relay.cjs');
const nativeIpx = require(ipxPath);
const profiles = {
  control: () => ({ delay: 0 }),
  fixed: () => ({ delay: 45 }),
  jitter(sequence) {
    const sample = ((Math.imul(sequence, 2654435761) ^ 20261122) >>> 0);
    return { delay: 10 + sample % 26 };
  },
  loss: sequence => ({ delay: 0, drop: sequence % 64 === 0 }),
  burst: sequence => ({ delay: 0, drop: sequence >= 9 && sequence <= 11 }),
};

function createLab({ profile = 'control', port = 0, deferred = false, origins = [undefined], log = () => {},
                     trace = () => {}, observe = null, maxEndpoints = 2, ipxNine = false,
                     dedicatedIpx = false, expandedIpx = false, roomFrames = null, vehicleData = null, packaged = false, diagnostics = true,
                     onlineChat = null } = {}) {
  if (!Object.hasOwn(profiles, profile)) throw Error('Unknown IPX test profile');
  if (dedicatedIpx && (ipxNine || profile !== 'control' || deferred))
    throw Error('Dedicated IPX requires the loopback control profile');
  const instrumentTraffic = diagnostics || profile !== 'control' || Boolean(observe);
  const peers = new Map();
  const links = new Map();
  let assigned = 0;
  let armed = !deferred;
  let publishPing;

  function instrument({ name, output }) {
    if (packaged) publishPing = () => roomFrames?.publishPing?.(peers, output);
    const session = nativeIpx.createSession({ name, output(destination, packet) {
      if (packet.length === 6) {
        const id = packet.toString('hex');
        peers.set(destination, { id, slot: ++assigned, received: 0, unroutable: 0 });
        output(destination, packet);
        if (diagnostics) log({ event: 'node', id, slot: assigned });
        return;
      }
      const sender = peers.get(source);
      const receiver = peers.get(destination);
      if (roomFrames?.allowNative && !roomFrames.allowNative(source, destination, packet, output))
        return;
      if (!instrumentTraffic) {
        output(destination, packet);
        return;
      }
      routes++;
      const key = sender.id + '>' + receiver.id;
      let link = links.get(key);
      if (!link) {
        link = { sender, receiver, queue: [], received: 0, affected: 0, forwarded: 0, lost: 0,
                 purged: 0, peak: 0, maxAgeMs: 0, timer: null };
        links.set(key, link);
      }

      const sequence = ++link.received;
      // The fixture opens HOST first. These slots never assign roles in EA.
      const affected = armed && sender.slot === 2 && receiver.slot === 1;
      const ordinal = affected ? ++link.affected : 0;
      const { delay, drop } = affected ? profiles[profile](ordinal) : profiles.control();
      const now = performance.now();
      if (drop) {
        link.lost++;
        trace({ event: 'drop', key, sequence, ordinal });
      } else if (!delay) {
        output(destination, packet);
        link.forwarded++;
        if (observe) observe(key, packet, now, performance.now());
        trace({ event: 'forward', key, sequence, age: 0, delay });
      } else {
        if (link.queue.length >= 256) throw Error('IPX lab queue bound reached');
        const due = Math.max(now + delay, link.queue.at(-1)?.due ?? 0);
        link.queue.push({ destination, packet, due, now, sequence, delay });
        link.peak = Math.max(link.peak, link.queue.length);
        schedule(link, key);
      }
    }});

    let source;
    let routes = 0;
    function schedule(link, key) {
      if (link.timer || !link.queue.length) return;
      link.timer = setTimeout(() => {
        link.timer = null;
        while (link.queue.length && performance.now() >= link.queue[0].due) {
          const item = link.queue.shift();
          output(item.destination, item.packet);
          link.forwarded++;
          const age = performance.now() - item.now;
          link.maxAgeMs = Math.max(link.maxAgeMs, age);
          trace({ event: 'forward', key, sequence: item.sequence,
                  age, delay: item.delay });
        }
        schedule(link, key);
      }, Math.ceil(Math.max(0, link.queue[0].due - performance.now())));
    }

    return {
      ...session,
      message(client, packet) {
        if (roomFrames?.receive(client, packet, peers, output)) return;
        roomFrames?.beforeNative?.(client, packet, peers, output);
        source = client;
        routes = 0;
        try {
          session.message(client, packet);
          if (instrumentTraffic) {
            const peer = peers.get(client);
            peer.received++;
            if (!routes) peer.unroutable++;
          }
        } finally {
          source = undefined;
        }
      },
      close(client) {
        const peer = peers.get(client);
        roomFrames?.close(client);
        session.close(client);
        peers.delete(client);
        for (const [key, link] of links) {
          if (link.sender !== peer && link.receiver !== peer) continue;
          clearTimeout(link.timer);
          link.purged += link.queue.length;
          link.queue.length = 0;
          log({ event: 'link-close', key, ...linkStats(link) });
          links.delete(key);
        }
        if (diagnostics) log({ event: 'close', ...peer });
        if (!peers.size) {
          assigned = 0;
          armed = !deferred;
        }
      },
    };
  }

  function linkStats({ received, affected, forwarded, lost, purged, peak, maxAgeMs, queue }) {
    return { received, affected, forwarded, lost, purged, peak, maxAgeMs, pending: queue.length };
  }

  // createRelay resolves this module synchronously. Restore its original
  // exports before returning, so the wrapper affects only this lab instance.
  const entry = require.cache[ipxPath];
  entry.exports = { ...nativeIpx, createSession: instrument };
  let relay;
  try {
    relay = createRelay({ port, origins, maxEndpoints, experimental: true, ipxNine, vehicleData, packaged,
                          onlineChat,
                          ipxSession: expandedIpx ? 'ipx17b' : dedicatedIpx ? 'ipx17a' : ipxNine ? 'ipx9' : 'ipx2',
                          log: error => log({ event: 'error', error }) });
  } finally {
    entry.exports = nativeIpx;
  }
  return { ...relay, publishPing, arm() {
    if (!deferred || armed || peers.size !== maxEndpoints) return false;
    if ([...peers.values()].some((peer, index) => peer.slot !== index + 1)) return false;
    armed = true;
    log({ event: 'armed', profile, nodes: [...peers.values()].map(peer => peer.id) });
    return true;
  }, snapshot: () => ({
    profile, armed,
    peers: Array.from(peers.values(), peer => ({ ...peer })),
    links: Object.fromEntries(Array.from(links, ([key, link]) => [key, linkStats(link)])),
  }) };
}

module.exports = { createLab };
