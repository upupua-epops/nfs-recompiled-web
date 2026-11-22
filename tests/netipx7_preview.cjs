'use strict';

// Local MEMFS launcher using the archived, already validated C binaries.
const { createHash } = require('node:crypto');
const { createReadStream, readFileSync, statSync } = require('node:fs');
const path = require('node:path');
const { performance } = require('node:perf_hooks');
const { createLab } = require('./netipx7_loopback.cjs');

const profile = process.argv[2] ?? 'control';
const deferred = process.argv[3] === '--arm-in-race';
if (process.argv.length > 4 || (process.argv[3] && !deferred))
  throw Error('Usage: netipx7_preview.cjs [profile] [--arm-in-race]');
const port = 8027;
const origin = `http://127.0.0.1:${port}`;
const id = 'nfs3-glide3-fullhd-ipx-host-range-phase-20261122T011211Z';
const directory = path.resolve(__dirname, '../build/web-modern-texture-clamp/glide3-game-preview', id);
const manifest = JSON.parse(readFileSync(path.join(directory, 'build-info.json')));
const types = {
  'nfs3hp.html': 'text/html; charset=utf-8',
  'nfs3hp.js': 'text/javascript',
  'nfs3hp.wasm': 'application/wasm',
  'nfs3hp.data': 'application/octet-stream',
  'nfs3hp.html.symbols': 'text/plain',
};
const log = event => console.log(JSON.stringify({
  at: new Date().toISOString(), monotonicMs: performance.now(), ...event,
}));

async function main() {
  if (manifest.id !== id || manifest.storage !== 'temporary-MEMFS-only' || manifest.storageRoot !== null)
    throw Error('Expected the validated C MEMFS manifest');
  for (const name of Object.keys(types)) {
    const file = path.join(directory, name);
    const hash = createHash('sha256');
    for await (const chunk of createReadStream(file)) hash.update(chunk);
    if (statSync(file).size !== manifest.artifacts[name].size ||
        hash.digest('hex') !== manifest.artifacts[name].sha256) throw Error('Artifact mismatch: ' + name);
  }

  const relay = createLab({ profile, port, deferred, origins: [origin], log,
    trace: event => { if (event.event === 'drop') log(event); } });
  manifest.netIpx1.url = `ws://127.0.0.1:${port}/netipx1/ipx2`;
  manifest.netIpx1.capacity = 2;
  const info = Buffer.from(JSON.stringify(manifest));
  relay.server.removeAllListeners('request');
  relay.server.on('request', (request, response) => {
    const name = request.url.split('?', 1)[0].slice(1);
    const metadata = name === 'build-info.json';
    if (!['GET', 'HEAD'].includes(request.method) ||
        (!metadata && !Object.hasOwn(types, name))) {
      response.writeHead(404).end();
      return;
    }
    response.writeHead(200, {
      'Content-Type': metadata ? 'application/json' : types[name],
      'Content-Length': metadata ? info.length : manifest.artifacts[name].size,
      'Cache-Control': 'no-store',
      'Cross-Origin-Opener-Policy': 'same-origin',
      'Cross-Origin-Embedder-Policy': 'require-corp',
      'Cross-Origin-Resource-Policy': 'same-origin',
      'X-NFS-Build-ID': id,
    });
    if (request.method === 'HEAD') response.end();
    else if (metadata) response.end(info);
    else createReadStream(path.join(directory, name)).on('error', () => response.destroy()).pipe(response);
  });

  await relay.listen();
  log({ event: 'listen', profile, deferred, id, url: origin + '/nfs3hp.html' });
  if (deferred) process.on('SIGUSR2', () => {
    if (!relay.arm()) log({ event: 'arm-rejected', profile });
  });
  const timer = setInterval(() => {
    const snapshot = relay.snapshot();
    if (snapshot.peers.length) log({ event: 'summary', ...snapshot });
  }, 2000);
  async function stop() {
    clearInterval(timer);
    await relay.close();
    log({ event: 'stopped', ...relay.snapshot() });
  }
  process.once('SIGTERM', stop);
  process.once('SIGINT', stop);
}

main().catch(error => { console.error(error); process.exitCode = 1; });
