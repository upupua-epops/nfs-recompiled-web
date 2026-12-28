'use strict';

// Local MEMFS launcher using the archived, already validated C binaries.
const { createHash, randomBytes } = require('node:crypto');
const { createReadStream, readFileSync, statSync } = require('node:fs');
const path = require('node:path');
const { performance } = require('node:perf_hooks');
const { configFromFile, createLobbyVoice } = require('../experiments/netipx1/voice/voice.cjs');
const { readLanVoice, startLanVoiceGateway } = require('../experiments/netipx1/voice/lan-voice.cjs');
const { createStartupRoutes, readTrackCatalogue } = require('../experiments/netipx1/voice/startup-routes.cjs');
const { createGlobalChat } = require('../experiments/netipx1/voice/global-chat.cjs');
const { createLab } = require('./netipx7_loopback.cjs');
const music = require('../experiments/netipx1/voice/music-routes.cjs')(path.resolve(__dirname, '../music'));
const { createRoomFrames } = require('./netipx17a_room_frames.cjs');
const { createNamedRooms } = require('./netipx17d_named_rooms.cjs');
const { hostService, trafficPools } = require('./netipx17d_host_service.cjs');

const profile = process.argv[2] ?? 'control';
const deferred = process.argv[3] === '--arm-in-race';
if (process.argv.length > 4 || (process.argv[3] && !deferred))
  throw Error('Usage: netipx7_preview.cjs [profile] [--arm-in-race]');
const port = Number(process.env.NFS_IPX_TEST_PORT ?? 8027);
const maxEndpoints = Number(process.env.NFS_IPX_TEST_CAPACITY ?? 2);
if (!Number.isInteger(port) || port < 1024 || port > 65535)
  throw Error('Expected an unprivileged test port');
const origin = `http://127.0.0.1:${port}`;
const dockerGateway = process.env.NFS_VOICE_DOCKER_GATEWAY === '1';
const lan = readLanVoice(process.env.NFS_VOICE_LAN_CONFIG, JSON.parse(process.env.NFS_VOICE_LAN_PORTS ?? 'null'),
  dockerGateway);
const allowNode = process.env.NFS_IPX_TEST_ALLOW_NODE === '1';
const manualPreview = process.env.NFS_IPX_TEST_MANUAL_PREVIEW === '1';
const diagnostics = process.env.NET_IPX_DIAGNOSTICS !== '0';
const creditTrace = diagnostics && process.env.NFS_IPX_TEST_CREDIT_TRACE === '1';
if (creditTrace && profile !== 'control') throw Error('Credit trace requires control routing');
const id = process.env.NFS_IPX_TEST_ID ?? 'nfs3-glide3-fullhd-ipx-host-range-phase-20261122T011211Z';
if (!/^[a-z0-9-]+\d{8}T\d{6}Z$/.test(id))
  throw Error('Expected a staged build ID');
const directory = path.resolve(process.env.NFS_IPX_TEST_ARTIFACTS ??
  path.join(__dirname, '../build/web-modern-texture-clamp/glide3-game-preview', id));
const manifest = JSON.parse(readFileSync(path.join(directory, 'build-info.json')));
const ipxNine = maxEndpoints === 9;
const dedicatedIpx = manifest.netIpx1.dedicatedLobby === true;
const expandedIpx = manifest.netIpx1.dedicatedProfile === 'ipx17b';
// Validate the release bytes on a separate listener. Only the served
// loopback URL changes. The 8074 build manifest on disk remains intact.
const releasePreview = [8077, 8078, 8079, 8081, 8088].includes(port) && manifest.netIpx1.nativeRoomJoin === true &&
  manifest.netIpx1.url === 'ws://127.0.0.1:8074/netipx1/ipx17b';
const packaged = manifest.deployment === 'dedicated' && process.env.NFS_IPX_PACKAGED_RELEASE === '1';
const unified = packaged && manifest.unified === true;
const unifiedEndpoint = unified && manifest.netIpx1.sameOrigin === true &&
  manifest.netIpx1.url === '/netipx1/ipx17b';
const builtEndpoint = new URL(manifest.netIpx1.url, `ws://127.0.0.1:${port}`);
const packagedEndpoint = packaged && builtEndpoint.protocol === 'ws:' && builtEndpoint.hostname === '127.0.0.1' &&
  builtEndpoint.pathname === '/netipx1/ipx17b' && Number(builtEndpoint.port) >= 1024 &&
  !builtEndpoint.search && !builtEndpoint.hash && !builtEndpoint.username && !builtEndpoint.password;
const validDedicatedEndpoint = unified ? unifiedEndpoint : packagedEndpoint;
const manifestPort = packaged ? Number(builtEndpoint.port) : releasePreview ? 8074 : port;
const types = {
  'nfs3hp.html': 'text/html; charset=utf-8',
  'nfs3hp.js': 'text/javascript',
  'nfs3hp.wasm': 'application/wasm',
  'nfs3hp.data': 'application/octet-stream',
  'nfs3hp.html.symbols': 'text/plain',
  ...(manifest.lobbyVoice ? {
    'voice.js': 'text/javascript',
    'livekit-client.umd.js': 'text/javascript',
  } : {}),
};
const log = diagnostics ? event => console.log(JSON.stringify({
  at: new Date().toISOString(), monotonicMs: performance.now(), ...event,
})) : () => {};

async function main() {
  const persistentRelease = manifest.touchLobbyR16 && expandedIpx &&
    manifest.storage === 'isolated-IDBFS-glide3' && manifest.storageRoot === '/nfs3-glide3-user';
  if (manifest.id !== id || (!persistentRelease &&
      (manifest.storage !== 'temporary-MEMFS-only' || manifest.storageRoot !== null)))
    throw Error('Unexpected dedicated client storage profile');
  if (lan && (!manifest.touchLobbyR16 || !manifest.lobbyVoice || !expandedIpx || !allowNode))
    throw Error('LAN voice requires the packaged dedicated touch profile');
  if (ipxNine && (![8060, 8063, 8065].includes(port) || profile !== 'control' || deferred || !manifest.netIpx1.ninePlayerProfile))
    throw Error('IPX9 requires a dedicated loopback control profile');
  if (expandedIpx && (!dedicatedIpx || (packaged ? !validDedicatedEndpoint : ![8067, 8068, 8069, 8074, 8075, 8076, 8077].includes(manifestPort)) || ![10, 11, 13, 17].includes(maxEndpoints) ||
      profile !== 'control' || deferred ||
      (!unifiedEndpoint && ![8067, manifestPort].some(candidate =>
        manifest.netIpx1.url === `ws://127.0.0.1:${candidate}/netipx1/ipx17b`))))
    throw Error('IPX17B requires its dedicated loopback profile');
  if (dedicatedIpx && !expandedIpx && (port !== 8064 || maxEndpoints !== 10 || profile !== 'control' || deferred ||
      manifest.netIpx1.url !== 'ws://127.0.0.1:8064/netipx1/ipx17a'))
    throw Error('IPX17A requires the isolated ten-connection control profile');
  const roomBuild = process.env.NET_IPX_ROOM_HOST;
  const roomEvidence = process.env.NET_IPX_ROOM_EVIDENCE;
  const namedRooms = process.env.NET_IPX_NAMED_ROOMS === '1';
  const legacyRoomRoster = namedRooms && process.env.NET_IPX_17D_LEGACY_ROOM_ROSTER === '1';
  if (roomBuild && (!expandedIpx || maxEndpoints !== 17 || !allowNode || !roomEvidence ||
      !/^[a-z0-9-]+$/.test(roomBuild)))
    throw Error('On-demand HOST requires the isolated 17-connection room profile');
  if (namedRooms && !roomBuild)
    throw Error('Named rooms require the loopback HOST service');
  const traffic = process.env.NET_IPX_17D_TRAFFIC ?? 'off';
  const trafficPool = trafficPools.get(traffic);
  const pursuitCapacity = manifest.netIpx1.trafficStorage === 'hometown-pursuit-rush-capacity76';
  const lobbyTraffic = manifest.netIpx1.lobbyTraffic === true;
  const roomRestart = manifest.netIpx1.roomRestart === true;
  const nativeRoomJoin = manifest.netIpx1.nativeRoomJoin === true;
  // Old 8074 manifests are also valid for rollback. A release with native
  // Join must advertise the complete lobby feature set.
  const expectedFeatures = packaged ? [true, true, true] : {
    8074: nativeRoomJoin ? [true, true, true] : [false, false, false],
    8075: [true, false, false],
    8076: [true, true, Boolean(manifest.lobbyVoice)],
    8077: [true, true, true],
  }[manifestPort] ?? [false, false, false];
  if ([lobbyTraffic, roomRestart, nativeRoomJoin].some((flag, i) => flag !== expectedFeatures[i]) ||
      (nativeRoomJoin && !namedRooms) ||
      (lobbyTraffic && (!pursuitCapacity || traffic !== 'off' ||
      process.env.NET_IPX_18B_ROOM_OPTIONS !== '1')) ||
      trafficPool === undefined || ((traffic !== 'off' || manifestPort === 8074) && !pursuitCapacity))
    throw Error('Unsupported dedicated traffic profile');
  if (pursuitCapacity) {
    const expectedHost = unified ? 'ipx17b-host-release' :
      path.basename(directory).replace(/^ipx17b-client-/, 'ipx17b-host-');
    if ((!lobbyTraffic && manifestPort !== 8074) || !namedRooms || legacyRoomRoster || roomBuild !== expectedHost ||
        manifest.netIpx1.vehicleCapacity !== 76 ||
        (!unifiedEndpoint && manifest.netIpx1.url !== `ws://127.0.0.1:${manifestPort}/netipx1/ipx17b`) ||
        manifest.pursuitPopulation?.rushHourTraffic !== trafficPools.get('rush-hour'))
      throw Error('Expected the matching isolated 76-vehicle HOST and client');
    manifest.netIpx1.trafficProfile = traffic;
    manifest.netIpx1.trafficPool = trafficPool;
  }
  const vehicleData = manifest.vehicleDataSha256 ?? null;
  if (vehicleData && (!roomBuild || !/^[a-f0-9]{64}$/.test(vehicleData)))
    throw Error('Invalid dedicated vehicle data manifest');
  const hostKey = roomBuild ? randomBytes(16).toString('hex') : process.env.NET_IPX_17A_CREATOR_KEY;
  const trackCatalogue = readTrackCatalogue(directory, manifest.trackCatalogue);
  const trackAssets = packaged && namedRooms && trackCatalogue && {
    NET_IPX_ROOM_TRACKS: path.resolve(directory, '../assets/tracks'),
    NET_IPX_ROOM_TRACK_CATALOGUE: manifest.trackCatalogue.sha256,
  };
  if (hostKey && !dedicatedIpx && !(ipxNine && port === 8065))
    throw Error('Room controls require the isolated dedicated profile');
  const service = roomBuild ? hostService({
    wasm: path.resolve('build', roomBuild, 'simhts_probe.js'), packaged,
    evidence: path.resolve(roomEvidence), key: hostKey, port, log, maxRooms: namedRooms ? 2 : 1, diagnostics,
    legacyRoomRoster, traffic, lobbyTraffic, roomRestart, vehicleData, trackAssets,
  }) : null;
  const voice = namedRooms && manifest.lobbyVoice ? createLobbyVoice({ ...configFromFile(process.env.NFS_VOICE_CONFIG),
    ...(lan ? {clientUrl: '/room-voice'} : {}), off: manifest.touchLobbyR16 === true,
    solo: manifest.touchLobbyR16 === true, proximity: manifest.lobbyVoice?.proximity === true, audit: process.env.NFS_VOICE_AUDIT === '1' }, log) : null;
  await voice?.refresh();
  const roomDirectory = namedRooms && nativeRoomJoin && manifest.netIpx1.roomDirectory === true;
  const roomFrames = namedRooms ? createNamedRooms(service.start, log, {
    nativeOptions: process.env.NET_IPX_18B_ROOM_OPTIONS === '1', lobbyTraffic, roomRestart, voice,
    opponentNumber: manifest.touchLobbyR16 === true, directory: roomDirectory, directCreate: roomDirectory && manifest.netIpx1.directCreate === true,
    playerCapacity: maxEndpoints - 1, trackCatalogue: trackAssets ? trackCatalogue : undefined,
    conversion: manifest.netIpx1.conversion === true,
  })
    : hostKey ? createRoomFrames(hostKey, log, service?.start) : null;
  if (service) manifest.netIpx1.playerCreatesRoom = true;
  if (namedRooms) manifest.netIpx1.namedRooms = true;
  if (legacyRoomRoster) manifest.netIpx1.legacyRoomRoster = true;
  if (roomFrames) manifest.netIpx1.creatorControl = true;
  for (const name of Object.keys(types)) {
    const file = path.join(directory, name);
    const hash = createHash('sha256');
    for await (const chunk of createReadStream(file)) hash.update(chunk);
    if (statSync(file).size !== manifest.artifacts[name].size ||
        hash.digest('hex') !== manifest.artifacts[name].sha256) throw Error('Artifact mismatch: ' + name);
  }

  let receipts = [], traceOverflows = 0;
  let raw = [], rawCount = 0, rosterCount = 0, barrierCount = 0, configCount = 0;
  const trafficTrace = ['off', 'original'].includes(process.env.NET_IPX_17D_TRAFFIC);
  const rawTrace = process.env.NFS_IPX8D_RAW === '1';
  const timingTrace = diagnostics && process.env.NET_IPX_17C_TRACE;
  if (timingTrace)
    log({event: 'relay-clock-anchor',
         ...require('../experiments/netipx1/server-1b/ipx17c_clock_trace.cjs').clockAnchor()});
  function observe(key, packet, at, forwardedAt) {
    const native = packet.subarray(11);
    const application = native.length >= 10 && native.readUInt32BE(0) === 0xea646174;
    const periodic = application && (!native[5] || native[10] === 6);
    if (rawTrace && !periodic) {
      const keep = application && native[10] === 4 ? barrierCount++ < (timingTrace ? 8192 : 1024)
        : application && (native[10] === 1 || native[10] === 3) ? rosterCount++ < 1800
        : application && trafficTrace && native[10] === 5 ? configCount++ < 1024
        : rawCount++ < 1200;
      if (keep) raw.push([performance.timeOrigin + at, key, packet.toString('hex')]);
    }
    if (!(native.length === 16 || native.length >= 43 && native.length <= 75 && (native.length - 43) % 4 === 0) ||
        native.readUInt32BE(0) !== 0xea646174 || native[4] !== 0xfe ||
        native[5] !== native.length - 10 || native[10] !== 6) return;
    if (receipts.length === (timingTrace ? 8192 : 2048)) { ++traceOverflows; return; }
    let digest = 2166136261;
    for (const byte of native) digest = Math.imul(digest ^ byte, 16777619);
    const row = [performance.timeOrigin + at, key, native.readUInt32BE(6), digest >>> 0, native.length];
    if (timingTrace) row.push(performance.timeOrigin + forwardedAt);
    receipts.push(row);
  }
  function drainTrace() {
    if (raw.length) log({event: 'wire', rows: raw});
    raw = [];
    if (!receipts.length && !traceOverflows) return;
    log({ event: 'control-datagrams', rows: receipts, traceOverflows });
    receipts = [];
    traceOverflows = 0;
  }
  const origins = [origin];
  if (lan) origins.push(lan.origin);
  if (allowNode) origins.push(undefined);
  const onlineChat = unified ? createGlobalChat() : null;
  const relay = createLab({ profile, port, deferred, origins, log, maxEndpoints, ipxNine, dedicatedIpx, expandedIpx, roomFrames, vehicleData, packaged,
    onlineChat,
    diagnostics, observe: creditTrace ? observe : null, trace: event => { if (event.event === 'drop') log(event); } });
  if (!unified) manifest.netIpx1.url = `ws://127.0.0.1:${port}/netipx1/${expandedIpx ? 'ipx17b' : dedicatedIpx ? 'ipx17a' : ipxNine ? 'ipx9' : 'ipx2'}`;
  manifest.netIpx1.capacity = maxEndpoints;
  const info = Buffer.from(JSON.stringify(manifest));
  const lanInfo = lan && Buffer.from(JSON.stringify({...manifest,
    netIpx1: {...manifest.netIpx1, sameOrigin: true, url: '/netipx1/ipx17b'}}));
  const startup = createStartupRoutes(directory, manifest, types, trackCatalogue);
  let sawNavigation = false;
  relay.server.removeAllListeners('request');
  relay.server.on('request', (request, response) => {
    if (packaged && music(request, response)) return;
    const [pathname] = request.url.split('?', 1);
    if (unified && ['/play', '/play/'].includes(pathname) && ['GET', 'HEAD'].includes(request.method)) {
      response.writeHead(307, {Location: '/nfs3hp.html' + request.url.slice(pathname.length),
        'Cache-Control': 'no-store'}).end();
      return;
    }
    const name = pathname.slice(1);
    const match = roomDirectory && request.method === 'GET' &&
      /^netipx1\/rooms(?:\/([0-9a-f]{32}))?$/.exec(name);
    if (match) {
      const rooms = roomFrames.listRooms(match[1]);
      const body = JSON.stringify({rooms});
      log({event: 'room-directory', lookup: Boolean(match[1]), count: rooms.length});
      response.writeHead(200, {'Content-Type': 'application/json', 'Cache-Control': 'no-store',
        'Cross-Origin-Resource-Policy': 'same-origin'}).end(body);
      return;
    }
    if ((name.startsWith('nfs-assets/') || name.startsWith('nfs-track-assets/')) &&
        startup(request, response, pathname)) return;
    const metadata = name === 'build-info.json';
    const servedManifest = lanInfo && request.socket.encrypted ? lanInfo : info;
    if (!['GET', 'HEAD'].includes(request.method) ||
        (!metadata && !Object.hasOwn(types, name))) {
      response.writeHead(404).end();
      return;
    }
    if (manualPreview && !sawNavigation && request.method === 'GET' && name === 'nfs3hp.html') {
      sawNavigation = true;
      log({ event: 'first-preview-navigation' });
    }
    if (startup(request, response, pathname)) return;
    response.writeHead(200, {
      'Content-Type': metadata ? 'application/json' : types[name],
      'Content-Length': metadata ? servedManifest.length : manifest.artifacts[name].size,
      'Cache-Control': 'no-store',
      'Cross-Origin-Opener-Policy': 'same-origin',
      'Cross-Origin-Embedder-Policy': 'require-corp',
      'Cross-Origin-Resource-Policy': 'same-origin',
      'X-NFS-Build-ID': id,
    });
    if (request.method === 'HEAD') response.end();
    else if (metadata) response.end(servedManifest);
    else createReadStream(path.join(directory, name)).on('error', () => response.destroy()).pipe(response);
  });

  await relay.listen();
  let gateway;
  try {
    if (lan) gateway = await startLanVoiceGateway(lan, relay.server, origin,
      Number(process.env.NFS_VOICE_INTERNAL_SIGNAL_PORT));
  } catch (error) {
    await relay.close();
    throw error;
  }
  process.send?.({ type: 'nfs-relay-listening', port });
  log({ event: 'listen', profile, deferred, maxEndpoints, allowNode, creditTrace, pid: process.pid, id, url: origin + '/nfs3hp.html' });
  if (deferred) process.on('SIGUSR2', () => {
    if (!relay.arm()) log({ event: 'arm-rejected', profile });
  });
  const voiceTimer = setInterval(() => voice?.maintain(), 250);
  const pingTimer = unified ? setInterval(() => relay.publishPing?.(), 3000) : null;
  const chatTimer = onlineChat ? setInterval(() => onlineChat.maintain(), 7000) : null;
  const timer = diagnostics ? setInterval(() => {
    drainTrace();
    const snapshot = relay.snapshot();
    if (snapshot.peers.length) log({ event: 'summary', ...snapshot });
  }, 2000) : null;
  async function stop() {
    clearInterval(timer);
    clearInterval(voiceTimer);
    clearInterval(pingTimer);
    clearInterval(chatTimer);
    drainTrace();
    await service?.stop();
    await relay.close();
    await gateway?.close();
    if (diagnostics) log({ event: 'stopped', ...relay.snapshot() });
    if (process.connected) process.disconnect();
  }
  process.once('SIGTERM', stop);
  process.once('SIGINT', stop);
}

main().catch(error => { console.error(error); process.exitCode = 1; });
