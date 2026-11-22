'use strict';

const BROADCAST = Buffer.alloc(6, 255);

// One private LAN per relay instance. Game roles belong exclusively to EA.
function createSession({ name, output }) {
  if (!/^[a-z0-9-]{1,40}$/.test(name)) throw Error('Invalid IPX session name');
  const peers = new Map();
  let nextNode = 1;
  return {
    path: '/netipx1/' + name,
    open(client) {
      if (nextNode > 0xffffffff) throw Error('IPX node space exhausted');
      const node = Buffer.from([2, 0, 0, 0, 0, 0]);
      node.writeUInt32BE(nextNode++, 2);
      peers.set(client, node);
      output(client, node);
    },
    close(client) { peers.delete(client); },
    message(client, packet) {
      if (packet.length < 11 || packet.length > 1477 || !packet.readUInt16BE(6) ||
          !packet.readUInt16BE(8) || packet[10] !== 0) throw Error('Invalid IPX datagram');
      const destination = packet.subarray(0, 6);
      const broadcast = destination.equals(BROADCAST);
      const datagram = Buffer.from(packet);
      peers.get(client).copy(datagram, 0);
      datagram[10] = Number(broadcast);
      for (const [peer, node] of peers) {
        if (peer !== client && (broadcast || destination.equals(node))) output(peer, datagram);
      }
    },
  };
}
module.exports = { createSession };

if (require.main === module) {
  const name = process.argv[2] || 'preview';
  const port = Number(process.argv[3] || 8015);
  if (!Number.isInteger(port) || port < 1024 || port > 65535) throw Error('Invalid relay port');
  require('../net1/relay.cjs').createRelay({port, maxEndpoints: 4, experimental: true, ipxSession: name})
    .listen().then(bound => console.log(`[netipx1] ws://127.0.0.1:${bound}/netipx1/${name}, capacity=4`))
    .catch(error => { console.error(error); process.exitCode = 1; });
}
