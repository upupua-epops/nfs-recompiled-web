'use strict';

const { spawn } = require('node:child_process');
const { mkdirSync } = require('node:fs');
const { boundedLog, pruneLogs } = require('../experiments/netipx1/voice/bounded-log.cjs');
const path = require('node:path');

const trafficPools = new Map([['off', 0], ['rush-hour', 40]]);

function hostService({ wasm, evidence, key, port, log, maxRooms = 1, legacyRoomRoster = false,
                       packaged = false, diagnostics = true, traffic = 'off', lobbyTraffic = false,
                       roomRestart = false, vehicleData = null, trackAssets = null }) {
  const trafficPool = trafficPools.get(traffic);
  if (trafficPool === undefined || (trafficPool && (port !== 8074 || legacyRoomRoster)) ||
      (lobbyTraffic && ((!packaged && ![8074, 8075, 8076, 8077, 8078, 8079, 8081, 8088].includes(port)) || legacyRoomRoster || trafficPool !== 0)) ||
      (roomRestart && ((!packaged && ![8074, 8076, 8077, 8078, 8079, 8081, 8088].includes(port)) || !lobbyTraffic)))
    throw Error('Unsupported dedicated traffic profile');
  const checkout = path.resolve(__dirname, '..');
  const project = process.env.NET_IPX_PROJECT_INPUTS || path.resolve(checkout, '../../..');
  const assets = process.env.NET_IPX_ROOM_ASSETS;
  const data = assets ? path.join(assets, 'game') : path.join(project, 'local/web-data-glide3-five-fog-v1');
  const track = assets ? path.join(assets, 'hometown')
    : path.join(project, 'local/resource-audit-egqtxajs/original-cd-files/GAMEDATA/TRACKS/TRK000');
  mkdirSync(evidence, { recursive: true, mode: 0o700 });
  const processes = new Map();
  let sequence = 0;
  function start(owner, { roomName, roomKey = key } = {}) {
    if (processes.size >= maxRooms) throw Error('Native HOST limit reached');
    const file = diagnostics ? path.join(evidence, `host-${++sequence}.log`) : null;
    if (diagnostics) {
      const activeLogs = new Set([...processes.values()].map(task => task.file));
      pruneLogs(evidence, /^host-\d+\.log$/, Math.max(0, 8 - activeLogs.size), activeLogs);
    }
    const write = file && boundedLog(file, 16 * 1024 * 1024);
    const child = spawn(process.execPath, ['experiments/netipx1/server-1b/simhts_probe.cjs',
      wasm, path.join(track, 'SIMHTS.DAT'), path.join(data, 'nfs3.ini'),
      ...['TR00.COL', 'TR00.CCM', 'TR00.FRD', 'TR000.QFS'].map(name => path.join(track, name)),
      '--live-ipx-native-cpu-thrash'], {
      cwd: checkout, stdio: ['pipe', diagnostics ? 'pipe' : 'ignore', 'pipe'],
      env: { ...process.env, NET_IPX_ROOM_OWNER: owner, NET_IPX_17A_CREATOR_KEY: roomKey,
        ...(roomName === undefined ? {} : { NET_IPX_ROOM_NAME: roomName }),
        NET_IPX_17A: '1', NET_IPX_17A_REQUIRE_SLOT_FREE: '1', NET_IPX_17A_SLOTLESS_CREATE: '1',
        NET_IPX_17A_OBSERVE_FIRST_JOIN: '1', NET_IPX_17A_DEDICATED_LOBBY: '1',
        NET_IPX_17A_WIDE_LOBBY: legacyRoomRoster ? '0' : '1', NET_IPX_17A_LOBBY_EMPTY_GRACE: '1',
        NET_IPX_17A_TEST_START_BOUNDARY: '1', NET_IPX_17A_TEST_RACE_CONFIGURATION: '1',
        NET_IPX_17A_TEST_LOAD_WORLD: '1', NET_IPX_17A_TEST_NO_LOCAL_VIEW: '1',
        NET_IPX_17A_TEST_RACE_PREFIX: '1', NET_IPX_17A_TEST_RACE_SYNC: '1',
        NET_IPX_17A_TEST_CREDIT_BOUNDARY: '1', NET_IPX_17A_TEST_COMMAND_CLOCK: '1',
        NET_IPX_17A_TEST_COMMAND_RECEIVE: '1', NET_IPX_17A_TEST_ACTIVE_RACE: '1',
        NET_IPX_17A_OBSERVE_LAST_RACE_QUIT: '1', NET_IPX_17A_OBSERVE_RACE_VACANCY: '1',
        NET_IPX_17A_EXPIRE_RACE_VACANCY: '1', NET_IPX_17A_START_TRACK1: '1',
        NET_IPX_17A_START_HOT_PURSUIT: lobbyTraffic ? '1' : (process.env.NET_IPX_17A_START_HOT_PURSUIT ?? '0'),
        NET_IPX_17D_TRAFFIC: traffic,
        NET_IPX_18B_LOBBY_TRAFFIC: lobbyTraffic ? '1' : '0',
        NET_IPX_18B_ROOM_RESTART: roomRestart ? '1' : '0',
        NET_SERVER_1B_DIRECT_LOBBY: '1', NET_SERVER_1B_NATIVE_START: '0',
        ...(vehicleData ? { NET_IPX_VEHICLE_DATA: vehicleData } : {}),
        ...trackAssets,
        ...(packaged ? { NET_IPX_PACKAGED_ROOM_PORT: String(port) } : {}),
        NET_SERVER_1B_GAME_DATA: data, NET_SERVER_1B_IPX_URL: `ws://127.0.0.1:${port}/netipx1/ipx17b`,
        SDL_VIDEO_DRIVER: 'dummy', SDL_AUDIO_DRIVER: 'dummy' },
    });
    let trackDiagnostics = 0;
    function hostOutput(consume) {
      let partial = '';
      return chunk => {
        consume(chunk);
        if (!diagnostics || !trackAssets || trackDiagnostics >= 96) return;
        const lines = (partial + chunk.toString('utf8')).split('\n');
        partial = lines.pop().slice(-512);
        for (const line of lines) {
          if (trackDiagnostics >= 96) break;
          if (line.length > 512 || !/^\[(?:custom-event-native-(?:result|exit|return)|voice-results-(?:game-setup|dialog|exit-fade|resume))\] [\w .==-]+$/.test(line)) continue;
          ++trackDiagnostics;
          log({event: 'native-track-diagnostic', roomName, pid: child.pid, detail: line});
        }
      };
    }
    if (write) child.stdout?.on('data', hostOutput(write));
    child.stderr.on('data', hostOutput(write ?? (chunk => process.stderr.write(chunk))));
    log({ event: 'room-host-spawn', node: owner, pid: child.pid, file, roomName, traffic, trafficPool });
    const exit = new Promise(resolve => child.once('close', (status, signal) => {
      processes.delete(child);
      log({ event: 'room-host-exit', status, signal, node: owner, file, roomName });
      resolve();
    }));
    processes.set(child, { exit, file });
    child.once('error', error => {
      if (diagnostics) log({ event: 'room-host-process-error', message: error.message });
      else process.stderr.write('Native HOST could not start: ' + error.message + '\n');
    });
    return exit;
  }
  return {
    start,
    async stop() {
      await Promise.all([...processes].map(async ([child, { exit }]) => {
        child.kill('SIGTERM');
        const timeout = setTimeout(() => {
          if (processes.has(child)) child.kill('SIGKILL');
        }, 3000);
        try { await exit; } finally { clearTimeout(timeout); }
      }));
    },
  };
}

module.exports = { hostService, trafficPools };
