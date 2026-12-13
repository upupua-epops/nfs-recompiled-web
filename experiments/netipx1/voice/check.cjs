'use strict';

// Run from a clean, stopped package. Owns all the processes and sockets it starts.
const assert = require('node:assert/strict');
const { promisify } = require('node:util');
const { execFile } = require('node:child_process');
const http = require('node:http');
const net = require('node:net');
const dgram = require('node:dgram');
const fs = require('node:fs');
const path = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');

const run = promisify(execFile);
const root = __dirname;
const settings = JSON.parse(fs.readFileSync(path.join(root, 'settings.json')));
const endpoint = '127.0.0.1';
const service = (action) => run(process.execPath, [path.join(root, 'service.cjs'), action],
                                 { cwd: root, timeout: 50000 });
const status = async () => JSON.parse((await service('status')).stdout);
const close = server => new Promise(resolve => server.close(resolve));
function listen(server, port) {
  return new Promise((resolve, reject) => {
    server.once('error', reject);
    server.listen(port, endpoint, () => { server.off('error', reject); resolve(); });
  });
}

async function until(check, label, ms = 7000) {
  const deadline = performance.now() + ms;
  do {
    const evidence = await check();
    if (evidence) return evidence;
    await delay(100);
  } while (performance.now() < deadline);
  throw Error(label);
}

async function portsFree(skipLivekit = false) {
  for (const port of [settings.mainPort, ...(skipLivekit ? [] : [settings.livekitHttpPort])]) {
    const socket = net.createServer();
    await listen(socket, port);
    await close(socket);
  }
  const udp = dgram.createSocket('udp4');
  await new Promise((resolve, reject) => {
    udp.once('error', reject);
    udp.bind(settings.livekitUdpPort, endpoint, resolve);
  });
  await new Promise(resolve => udp.close(resolve));
}

async function unifiedService() {
  const origin = `http://127.0.0.1:${settings.mainPort}`;
  const options = {redirect: 'manual', signal: AbortSignal.timeout(2000)};
  const [page, response, legacy] = await Promise.all([
    fetch(origin + '/nfs3hp.html', options),
    fetch(origin + '/build-info.json', options),
    fetch(origin + '/play/?compat=1', {...options, method: 'HEAD'}),
  ]);
  assert.equal(page.status, 200);
  assert.equal(page.headers.get('Cross-Origin-Embedder-Policy'), 'require-corp');
  assert.equal(response.status, 200);
  assert.equal(legacy.status, 307);
  assert.equal(legacy.headers.get('Location'), '/nfs3hp.html?compat=1');
  const info = await response.json();
  const release = require('./release.json');
  const manifest = require('./main/build-info.json');
  assert.equal(release.revision, manifest.revision);
  assert.equal(page.headers.get('X-NFS-Build-ID'), info.id);
  const runtimeFlags = {playerCreatesRoom: true, namedRooms: true, creatorControl: true};
  assert.deepEqual(info, {...manifest, netIpx1: {...manifest.netIpx1, ...runtimeFlags}});
  assert.equal(info.unified, true);
  assert.equal(info.netIpx1.url, '/netipx1/ipx17b');
  assert.equal(info.netIpx1.sameOrigin, true);
  assert.equal(info.storageRoot, '/nfs3-glide3-user');
  assert.equal(info.lobbyVoice.scope, 'lobby-and-race');
  await page.body.cancel();
  return info.id;
}

async function outsideRoom(socket, inbox) {
  const id = 27;
  const start = inbox.length;
  socket.send(Uint8Array.of(0x17, 0x41, 1, id, 0));
  return until(() => inbox.slice(start).find(p => p.length === 5 && p[2] === 22 && p[4] === 0),
               'relay lost its lobby control message');
}

function sameOwnerExited(pid) {
  try { process.kill(pid, 0); return false; }
  catch (error) { if (error.code === 'ESRCH') return true; throw error; }
}

(async () => {
  await portsFree();
  const evidence = { platform: process.platform, arch: process.arch, unrelatedProcessPreserved: false };
  let owned = false, lobbySocket, obstacle;
  try {
    await service('start');
    owned = true;
    const a = await status();
    assert.equal(a.voice, 'ready');
    assert(a.pids.livekit);
    await unifiedService();
    lobbySocket = new WebSocket(`ws://127.0.0.1:${settings.mainPort}/netipx1/ipx17b`);
    lobbySocket.binaryType = 'arraybuffer';
    const inbox = [];
    lobbySocket.addEventListener('message', event => inbox.push(Buffer.from(event.data)));
    const address = await until(() => inbox[0]?.length === 6 && inbox[0], 'relay never assigned a node');
    await outsideRoom(lobbySocket, inbox);
    const before = inbox.length;
    lobbySocket.send(Uint8Array.of(0x17, 0x42, 1, 1));
    await until(() => inbox.slice(before).some(p => p[1] === 0x42 &&
      JSON.parse(p.subarray(2)).state === 'outside'), 'unauthenticated voice was not denied');
    process.kill(a.pids.livekit, 'SIGTERM');
    const unavailable = await until(async () => {
      const row = await status();
      return row.voice === 'Voz no disponible' && row.pids.relay === a.pids.relay && row;
    }, 'LiveKit exit did not degrade independently');
    await outsideRoom(lobbySocket, inbox);
    await unifiedService();
    evidence.afterLivekitExit = { determinedBy: 'normal start, signal to owned LiveKit child, same IPX websocket',
      report: unavailable.voice, assignedNode: address.toString('hex'), log: a.logs };
    const closed = new Promise(resolve => lobbySocket.addEventListener('close', resolve, { once: true }));
    await service('stop');
    owned = false;
    await Promise.race([closed, delay(1500).then(() => assert.fail('IPX socket left open'))]);
    for (const pid of Object.values(a.pids))
      await until(() => sameOwnerExited(pid), 'owned child survived stop: ' + pid);
    await portsFree();
    evidence.stoppedAll = true;

    obstacle = http.createServer((req, res) => res.writeHead(503).end());
    await listen(obstacle, settings.livekitHttpPort);
    const began = performance.now();
    await service('start');
    owned = true;
    const readyMs = Math.round(performance.now() - began);
    const b = await status();
    assert.equal(b.voice, 'Voz no disponible');
    assert.equal(b.pids.livekit, null);
    await unifiedService();
    const native = settings.diagnostics !== false ? await run(process.execPath,
      [path.join(root, 'probe-lobby.cjs'), String(settings.mainPort), path.join(b.logs, 'relay.log'), b.logs],
      { cwd: root, timeout: 55000 }) : null;
    evidence.unavailableAtStartup = { readyMs,
      mode: b.voice, lobby: native ? JSON.parse(native.stdout) : null, log: b.logs };
    await service('stop');
    owned = false;
    for (const pid of [b.pids.relay, b.pids.supervisor])
      await until(() => sameOwnerExited(pid), 'owned child survived stop: ' + pid);
    await portsFree(true);
    const probe = await fetch('http://' + endpoint + ':' + settings.livekitHttpPort, { signal: AbortSignal.timeout(1000) });
    assert.equal(probe.status, 503);
    evidence.unrelatedProcessPreserved = true;
    await close(obstacle);
    obstacle = undefined;
    await portsFree();
    console.log(JSON.stringify(evidence, null, 2));
  } finally {
    lobbySocket?.close();
    if (owned) await service('stop');
    if (obstacle) await close(obstacle);
  }
})().catch(error => { console.error(error); process.exitCode = 1; });
