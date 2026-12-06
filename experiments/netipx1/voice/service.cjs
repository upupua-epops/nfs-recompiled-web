'use strict';

const { spawn } = require('node:child_process');
const { createHash, randomBytes } = require('node:crypto');
const fs = require('node:fs');
const http = require('node:http');
const net = require('node:net');
const os = require('node:os');
const path = require('node:path');
const { setTimeout: delay } = require('node:timers/promises');
const { configFromFile, roomService } = require('./experiments/netipx1/voice/voice.cjs');
const { readLanVoice, livekitRtc } = require('./experiments/netipx1/voice/lan-voice.cjs');
const { boundedLog, pruneLogs } = require('./experiments/netipx1/voice/bounded-log.cjs');
const roomFiles = require('./experiments/netipx1/voice/room-package-files.json');

const root = __dirname;
const run = path.join(root, 'run');
const owner = path.join(run, 'owner');
const controlFile = path.join(owner, 'control');
const loopback = '127.0.0.1';
const music = require('./experiments/netipx1/voice/music-routes.cjs')(path.join(root, 'music'));
const at = name => path.join(root, name);
const json = file => JSON.parse(fs.readFileSync(file, 'utf8'));
const writePrivate = (file, value) => fs.writeFileSync(file, value, { flag: 'wx', mode: 0o600 });
const client = at('build/ipx17b-client-release');

async function verify() {
  const release = json(at('release.json'));
  const target = process.platform === 'darwin' ? 'macos-' + process.arch : process.platform + '-' + process.arch;
  if (release.target !== target || !/^[0-9a-f]{40}$/.test(release.revision) ||
      [at('main/build-info.json'), path.join(client, 'build-info.json')]
        .some(file => json(file).revision !== release.revision))
    throw Error('Platform or revision mismatch');
  const required = [...roomFiles.sources, ...roomFiles.runtime];
  for (const { path } of json(at('assets/game/asset-manifest.json')))
    required.push('assets/game/' + path);
  for (const folder of ['main', 'build/ipx17b-client-release'])
    for (const name of Object.keys(json(at(folder + '/build-info.json')).artifacts))
      required.push(folder + '/' + name);
  for (const name of required)
    if (!Object.hasOwn(release.files, name) || !fs.statSync(at(name), { throwIfNoEntry: false })?.isFile())
      throw Error('Missing room package file: ' + name);
  for (const [name, wanted] of Object.entries(release.files)) {
    const file = at(name);
    if (!file.startsWith(root + path.sep) || fs.realpathSync(file) !== file)
      throw Error('Unexpected artifact location: ' + name);
    const digest = createHash('sha256');
    for await (const bytes of fs.createReadStream(file)) digest.update(bytes);
    if (digest.digest('hex') !== wanted) throw Error('Artifact digest mismatch: ' + name);
  }
  return Object.keys(release.files).length;
}

function settings(file = at('settings.json')) {
  const result = json(file);
  const ports = [result.mainPort, result.roomsPort, result.livekitHttpPort, result.livekitUdpPort];
  if (!ports.every(p => Number.isInteger(p) && p >= 1024 && p <= 65535) ||
      new Set(ports).size !== ports.length ||
      !Number.isInteger(result.voiceStartupMs) || result.voiceStartupMs < 100 || result.voiceStartupMs > 12000)
    throw Error('Invalid loopback ports or voice startup deadline');
  return result;
}

function child(label, command, args, logs, environment, diagnostics) {
  const write = boundedLog(path.join(logs, label + '.log'), diagnostics ? 16 * 1024 * 1024 : 64 * 1024);
  const task = spawn(command, args, { cwd: root, env: environment,
    stdio: ['ignore', diagnostics ? 'pipe' : 'ignore', 'pipe', ...(label === 'relay' ? ['ipc'] : [])] });
  task.stdout?.on('data', write);
  task.stderr.on('data', write);
  task.failure = null;
  task.once('error', error => { task.failure = error; });
  task.done = new Promise(resolve => task.once('close', resolve));
  return task;
}

async function stopChild(task, waitMs) {
  if (!task || !task.pid) return;
  if (task.exitCode === null && task.signalCode === null) {
    task.kill('SIGTERM');
    const hardStop = setTimeout(() => {
      if (task.exitCode === null && task.signalCode === null) task.kill('SIGKILL');
    }, waitMs);
    hardStop.unref();
    try { await task.done; } finally { clearTimeout(hardStop); }
  } else await task.done;
}

function serveMain(roomsPort, externalOrigin = null) {
  const manifest = json(at('main/build-info.json'));
  const entry = externalOrigin ? '/play/' : '/';
  const prefix = entry + 'glide3-main/' + manifest.id + '/';
  const html = fs.readFileSync(at('main/nfs3hp.html'), 'utf8');
  const [oldLink] = html.match(/href='http:\/\/127\.0\.0\.1:\d+\/nfs3hp\.html'/) ?? [];
  if (!oldLink || html.split(oldLink).length !== 2) throw Error('Invalid main relay link');
  const roomsUrl = (externalOrigin ?? `http://127.0.0.1:${roomsPort}`) + '/nfs3hp.html';
  const body = Buffer.from(html.replace(oldLink, `href='${roomsUrl}'`));
  // The main HTTP service has no IPX socket. Multiplayer uses its own entry
  // point and manifest, which also keeps this persistent storage profile local.
  if (html.includes("id='dedicated-ipx-rooms'")) {
    delete manifest.netIpx1;
    manifest.dedicatedRooms = roomsUrl;
  }
  manifest.artifacts['nfs3hp.html'] = { size: body.length, sha256: createHash('sha256').update(body).digest('hex') };
  const metadata = Buffer.from(JSON.stringify(manifest));
  const types = { 'nfs3hp.html': 'text/html; charset=utf-8', 'nfs3hp.js': 'text/javascript',
    'nfs3hp.wasm': 'application/wasm', 'nfs3hp.data': 'application/octet-stream',
    'nfs3hp.html.symbols': 'text/plain', 'build-info.json': 'application/json' };
  return http.createServer((req, res) => {
    if (music(req, res)) return;
    if (!['GET', 'HEAD'].includes(req.method)) return res.writeHead(405).end();
    const [url] = req.url.split('?', 1);
    if (url === entry || url === entry + 'nfs3hp.html') {
      if (req.url.includes('profile=glide2')) return res.writeHead(404).end();
      const query = req.url.slice(url.length);
      return res.writeHead(307, { Location: prefix + 'nfs3hp.html' + query }).end();
    }
    const name = url.startsWith(prefix) && url.slice(prefix.length);
    if (!Object.hasOwn(types, name)) return res.writeHead(404).end();
    const data = name === 'build-info.json' ? metadata : name === 'nfs3hp.html' ? body : null;
    res.writeHead(200, { 'Content-Type': types[name],
      'Content-Length': data ? data.length : manifest.artifacts[name].size,
      'Cache-Control': 'no-store', 'Cross-Origin-Opener-Policy': 'same-origin',
      'Cross-Origin-Embedder-Policy': 'require-corp', 'Cross-Origin-Resource-Policy': 'same-origin',
      'X-NFS-Build-ID': manifest.id });
    if (req.method === 'HEAD') return res.end();
    if (data) return res.end(data);
    fs.createReadStream(at('main/' + name)).on('error', () => res.destroy()).pipe(res);
  });
}

function listen(server, ...args) {
  return new Promise((resolve, reject) => {
    server.once('error', reject);
    server.listen(...args, () => { server.off('error', reject); resolve(); });
  });
}

async function waitFor(task, check, maxMs) {
  const end = performance.now() + maxMs;
  do {
    if (task.failure || task.exitCode !== null || task.signalCode !== null) return false;
    try { if (await check()) return true; } catch {}
    if (performance.now() >= end) return false;
    await delay(100);
  } while (performance.now() < end);
  return false;
}

function cleanEnv() {
  return Object.fromEntries(Object.entries(process.env).filter(([key]) =>
    !/^(NET_IPX|NET_SERVER|NFS_IPX|LIVEKIT_|NFS_VOICE_INTERNAL_MAIN_PORT|NODE_OPTIONS|NODE_PATH)/.test(key)));
}

async function supervise(temporary, logs, container = null) {
  const configuration = container?.settings ?? settings();
  const { mainPort, roomsPort } = configuration;
  const lan = container?.lan ?? readLanVoice(process.env.NFS_VOICE_LAN_CONFIG, configuration.lanVoice);
  const diagnostics = configuration.diagnostics !== false;
  const log = boundedLog(path.join(logs, 'supervisor.log'), 64 * 1024);
  const report = message => {
    log(message);
    if (container) process.stderr.write(message);
  };
  const control = path.join(temporary, 'control.sock');
  const keyFile = path.join(temporary, 'voice.json');
  const livekitFile = path.join(temporary, 'livekit.yaml');
  const key = randomBytes(16).toString('hex');
  const secret = randomBytes(32).toString('hex');
  let main, livekit, relay, controlServer, shutdown;

  function cleanup() {
    return shutdown ??= (async () => {
      if (main?.listening) {
        main.closeAllConnections();
        await new Promise(resolve => main.close(resolve));
      }
      await stopChild(relay, 15000);
      await stopChild(livekit, 5000);
      controlServer?.close();
      for (const file of [control, keyFile, livekitFile, controlFile]) {
        try { fs.unlinkSync(file); } catch (error) { if (error.code !== 'ENOENT') throw error; }
      }
      fs.rmdirSync(temporary);
      fs.rmdirSync(owner);
    })();
  }

  process.once('SIGTERM', () => cleanup().catch(error => report(String(error) + '\n')));
  process.once('SIGINT', () => cleanup().catch(error => report(String(error) + '\n')));

  try {
    writePrivate(keyFile, JSON.stringify({ key, secret, port: configuration.livekitHttpPort }));
    writePrivate(livekitFile, [
      'port: ' + configuration.livekitHttpPort,
      'bind_addresses: [127.0.0.1]',
      ...livekitRtc(configuration.livekitUdpPort, lan),
      ...(!diagnostics ? ['logging:', '  level: error'] : lan && process.env.NFS_VOICE_TRACE_ICE === '1' ? [
        'logging:', '  component_levels:', '    pion.turn: debug',
        '    transport.pion.tcp_mux: debug',
      ] : []),
      'keys:',
      '  "' + key + '": "' + secret + '"',
      '',
    ].join('\n'));
    const env = cleanEnv();
    const api = roomService(configFromFile(keyFile));
    const startVoice = () => child('livekit', at('bin/livekit-server'), ['--config', livekitFile], logs, env, diagnostics);
    livekit = startVoice();
    const voiceReady = await waitFor(livekit, () => api.ready(), configuration.voiceStartupMs);
    if (shutdown) return;
    if (diagnostics || !voiceReady) report(voiceReady ? 'LiveKit ready\n' : 'LiveKit unavailable at startup\n');
    if (!voiceReady) await stopChild(livekit, 1500);
    async function recoverVoice() {
      while (!shutdown) {
        await livekit.done;
        if (shutdown) return;
        report('LiveKit stopped; retrying\n');
        await delay(2000);
        if (shutdown) return;
        livekit = startVoice();
        if (!await waitFor(livekit, () => api.ready(), configuration.voiceStartupMs))
          await stopChild(livekit, 1500);
      }
    }
    relay = child('relay', process.execPath, ['tests/netipx8d_preview.cjs', 'control'], logs, {
      ...env, NFS_VOICE_CONFIG: keyFile, NFS_IPX_PACKAGED_RELEASE: '1',
      NET_IPX_DIAGNOSTICS: diagnostics ? '1' : '0',
      ...(lan ? { NFS_VOICE_INTERNAL_SIGNAL_PORT: String(configuration.livekitHttpPort),
        NFS_VOICE_LAN_PORTS: JSON.stringify(configuration.lanVoice ?? null) } : {}),
      ...(container ? { NFS_VOICE_LAN_CONFIG: container.lanFile,
        NFS_VOICE_INTERNAL_MAIN_PORT: String(mainPort) } : {}),
      NFS_IPX_TEST_PORT: String(roomsPort), NFS_IPX_TEST_CAPACITY: '17', NFS_IPX_TEST_ALLOW_NODE: '1',
      ...(diagnostics ? { NFS_IPX_TEST_CREDIT_TRACE: '1', NFS_IPX8D_RAW: '1' } : {}),
      NFS_IPX_TEST_ARTIFACTS: client, NFS_IPX_TEST_ID: fs.readFileSync(path.join(client, 'web-build-id.txt'), 'utf8').trim(),
      NET_IPX_NAMED_ROOMS: '1', NET_IPX_18B_ROOM_OPTIONS: '1', NET_IPX_17D_LEGACY_ROOM_ROSTER: '0',
      NET_IPX_ROOM_HOST: 'ipx17b-host-release', NET_IPX_ROOM_EVIDENCE: logs,
      NET_IPX_ROOM_ASSETS: at('assets'),
    }, diagnostics);
    let listening = false;
    relay.on('message', message => {
      if (message?.type === 'nfs-relay-listening' && message.port === roomsPort) listening = true;
    });
    const relayReady = await waitFor(relay, async () => {
      if (!listening) return false;
      const reply = await fetch('http://' + loopback + ':' + roomsPort + '/build-info.json',
                               { signal: AbortSignal.timeout(1000) });
      return reply.ok && (await reply.json()).storage === json(path.join(client, 'build-info.json')).storage;
    }, 18000);
    if (shutdown) return;
    if (!relayReady) throw Error('The isolated relay did not start');
    main = serveMain(roomsPort, container ? lan.origin : null);
    await listen(main, mainPort, loopback);
    const status = async () => {
      let available = false;
      if (livekit?.exitCode === null && livekit?.signalCode === null && !livekit?.failure) {
        try { await api.ready(); available = true; } catch {}
      }
      return { main: 'http://' + loopback + ':' + mainPort + '/nfs3hp.html',
        rooms: 'http://' + loopback + ':' + roomsPort + '/nfs3hp.html',
        voice: available ? 'ready' : 'Voz no disponible', logs,
        ...(lan ? { lanRooms: lan.origin + '/nfs3hp.html' } : {}),
        ...(container ? { lanMain: lan.origin + '/play/' } : {}),
        pids: { supervisor: process.pid, relay: relay.pid, livekit: available ? livekit.pid : null } };
    };
    controlServer = net.createServer(socket => {
      socket.setEncoding('utf8');
      socket.setTimeout(23000, () => socket.destroy());
      socket.once('data', async command => {
        try {
          if (command === 'stop\n') {
            await cleanup();
            socket.end(JSON.stringify({ stopped: true }) + '\n');
          } else if (command === 'status\n') socket.end(JSON.stringify(await status()) + '\n');
          else socket.destroy();
        } catch (error) {
          socket.end(JSON.stringify({ error: error.message }) + '\n');
        }
      });
    });
    await listen(controlServer, control);
    writePrivate(controlFile, control);
    if (container) {
      console.log(`One Player ${lan.origin}/play/ · IPX ${lan.origin}/nfs3hp.html`);
      function failed(error) {
        if (shutdown) return;
        report(String(error) + '\n');
        process.exitCode = 1;
        cleanup().catch(failure => report(String(failure) + '\n'));
      }
      relay.done.then(() => failed('The dedicated relay exited'));
      recoverVoice().catch(failed);
    }
  } catch (error) {
    report(error.message + '\n');
    await cleanup();
    process.exitCode = 1;
  }
}

function request(command) {
  return new Promise((resolve, reject) => {
    const socket = net.createConnection(fs.readFileSync(controlFile, 'utf8'));
    let text = '';
    socket.setTimeout(command === 'stop' ? 24000 : 2500, () => socket.destroy(Error('Control timeout')));
    socket.setEncoding('utf8');
    socket.once('connect', () => socket.write(command + '\n'));
    socket.on('data', bytes => { text += bytes; });
    socket.once('error', reject);
    socket.once('end', () => {
      try {
        const result = JSON.parse(text);
        if (result.error) throw Error(result.error);
        resolve(result);
      } catch (error) { reject(error); }
    });
  });
}

function reserve(configuration) {
  fs.mkdirSync(run, { recursive: true, mode: 0o700 });
  fs.mkdirSync(owner, { mode: 0o700 }); // Exclusive across concurrent invocations.
  let temporary;
  try {
    pruneLogs(run, /^session-[a-zA-Z0-9]+$/, configuration.diagnostics === false ? 2 : 4);
    temporary = fs.mkdtempSync(path.join(os.tmpdir(), 'nfs3voice-'));
    const logs = fs.mkdtempSync(path.join(run, 'session-'));
    return { temporary, logs };
  } catch (error) {
    if (temporary) fs.rmdirSync(temporary);
    fs.rmdirSync(owner);
    throw error;
  }
}

async function start() {
  const configuration = settings();
  readLanVoice(process.env.NFS_VOICE_LAN_CONFIG, configuration.lanVoice);
  console.log('Verified ' + await verify() + ' package files');
  const { temporary, logs } = reserve(configuration);
  let task;
  try {
    task = spawn(process.execPath, [__filename, '--supervise', temporary, logs], {
      cwd: root, detached: true, env: cleanEnv(), stdio: 'ignore',
    });
    task.on('error', error => { task.failure = error; });
    task.unref();
  } catch (error) {
    if (temporary) fs.rmdirSync(temporary);
    fs.rmdirSync(owner);
    throw error;
  }
  const ready = await waitFor(task, async () => fs.existsSync(controlFile), 36000);
  if (!ready) throw Error('Startup incomplete. See ' + logs + '/supervisor.log');
  console.log(JSON.stringify(await request('status'), null, 2));
}

async function foreground(settingsFile, lanFile) {
  const configuration = settings(settingsFile);
  const lan = readLanVoice(lanFile, configuration.lanVoice, true);
  console.log('Verified ' + await verify() + ' package files');
  const { temporary, logs } = reserve(configuration);
  await supervise(temporary, logs, { settings: configuration, lan, lanFile });
}

const command = process.argv[2];
let operation;
if (command === '--supervise' && process.argv.length === 5)
  operation = supervise(...process.argv.slice(3));
else if (command === 'start') operation = start();
else if (command === '--foreground' && process.argv.length === 5)
  operation = foreground(...process.argv.slice(3));
else if (command === 'status' || command === 'stop')
  operation = request(command).then(result => console.log(JSON.stringify(result, null, 2)));
else if (command === 'verify') operation = verify().then(count => console.log('Verified ' + count + ' package files'));
else operation = Promise.reject(Error('Usage: ./service {start|stop|status|verify}'));
operation.catch(error => { console.error(error.message); process.exitCode = 1; });
