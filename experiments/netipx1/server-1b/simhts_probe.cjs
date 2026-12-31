const assert = require('node:assert/strict');
const {createHash} = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');
const diagnosticLog = process.env.NET_IPX_DIAGNOSTICS === '0' ? null : console.log;
const trackRoot = process.env.NET_IPX_ROOM_TRACKS;
const trackWire = trackRoot ? require('../voice/custom-track-room.cjs') : null;

const [modulePath, resourcePath, iniPath, colPath, ccmPath, frdPath, qfsPath, mode,
    sfxPath, horizonPath, skyPath, capturePath, catalogRoot] = process.argv.slice(2);
assert.equal(Boolean(colPath), Boolean(ccmPath), 'COL and CCM paths must be supplied together');
assert.equal(Boolean(frdPath), Boolean(qfsPath), 'FRD and QFS paths must be supplied together');
const collision = Boolean(colPath);
const frd = Boolean(frdPath);
assert(!frd || collision, 'FRD requires the COL/CCM fixture');
const texturesOnly = mode === '--textures-only';
const loadingFrontend = mode === '--loading-frontend';
const liveIpxCreate = ['--live-ipx-create', '--live-ipx-lobby', '--live-ipx-native-entry',
    '--live-ipx-native-desktop', '--live-ipx-native-cpu-thrash'].indexOf(mode) + 1;
const nativeLobby = liveIpxCreate >= 3;
const sessionInit = mode === '--session-init' || loadingFrontend;
const independentTrafficProbe = process.env.NET_IPX_17D_STORAGE_CONSTRUCTOR === '1';
assert(!independentTrafficProbe || mode === '--session-init',
    'the experimental traffic allocation component requires the authenticated offline capture');
const worldInit = mode === '--world-init' || sessionInit;
const sfxMaterial = mode === '--sfx-material' || worldInit;
assert(mode === undefined || liveIpxCreate || (frd && (texturesOnly || sfxMaterial)), 'unknown probe mode');
assert.equal(Boolean(sfxPath), sfxMaterial, 'SFX material mode requires the original SFX.FSH');
assert(Boolean(horizonPath) === worldInit && Boolean(skyPath) === worldInit,
    'world mode requires the original 3TR00.HRZ and SKY.FSH');
assert(Boolean(capturePath) === sessionInit && Boolean(catalogRoot) === sessionInit,
    'session mode requires the original laboratory capture and its catalog directory');
for (const service of ['document', 'window', 'OffscreenCanvas', 'WebGL2RenderingContext', 'AudioContext', 'indexedDB']) {
    assert.equal(typeof globalThis[service], 'undefined', service);
}
const target = '/game/gamedata/tracks/trk000/simhts.dat';
const expectedHash = 'cb5a06531bfd38755a402eb48927facb7acc58a6014d42a307deecc57e2242cd';
const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
const original = fs.readFileSync(resourcePath);
const ini = fs.readFileSync(iniPath);
assert.equal(original.length, 3836);
assert.equal(sha256(original), expectedHash);
let originalIni = ini;
if (process.env.NET_IPX_VEHICLE_DATA) {
    assert(mode === '--live-ipx-native-cpu-thrash' && /^[a-f0-9]{64}$/.test(process.env.NET_IPX_VEHICLE_DATA));
    let text = ini.toString('latin1');
    for (const [profile, original] of [['AllowHugeTextures=1', 'AllowHugeTextures=0'],
        ['OwnHeapLimitMb=80', 'OwnHeapLimitMb=32']]) {
        const line = new RegExp('^' + profile + '(?=\\r?$)', 'gm');
        assert.equal([...text.matchAll(line)].length, 1, 'Expected add-on setting: ' + profile);
        text = text.replace(line, original);
    }
    originalIni = Buffer.from(text, 'latin1');
}
assert.equal(sha256(originalIni), '7a6a4e3988e166e25c84e46b7379c1dfaff278202bbd4c46ab4c3350bd9170a8',
    'Unexpected nfs3.ini outside the add-on texture and memory settings');
const inputs = new Map([[target, original]]);
let capturedSession;
if (sessionInit) {
    const archive = fs.readFileSync(capturePath);
    const digest = sha256(archive);
    assert.equal(digest, '439bef4d6988dc544f0eb89ad34f40028babf7b356acbeb20feb8a463f0fc3ac');
    const run = JSON.parse(archive);
    assert.equal(run.n, 2);
    assert.equal(run.mode, 'C');
    assert.equal(run.fullStartComplete, true);
    const [host] = Object.values(run.startResults).filter(row => row.state.host === 1 && row.result === 1);
    assert(host);
    assert.equal(host.state.cancelled, 0);
    assert.deepEqual(host.state.slotToMachine, [0, 1, -1, -1, -1, -1, -1, -1]);
    const session = Buffer.from(host.state.sessionRaw, 'hex');
    assert.equal(session.length, 124);
    assert.equal(session.readUInt16LE(98), 2);
    assert.equal(session.readUInt16LE(100), 0);
    const players = host.state.players.slice(0, host.state.machineCount).map((entry, index) => {
        const row = Buffer.from(entry.raw, 'hex');
        assert.equal(row.length, 96);
        assert.equal(entry.recordType, 3);
        assert.equal(entry.recordSlot, index);
        assert(row.subarray(9, 20).includes(0));
        return row.subarray(9);
    });
    assert.equal(players.length, 2);
    const config = host.state.nativeConfig.map(({value, wireValue}) => {
        assert.equal(value, wireValue);
        return value;
    });
    const modeLog = fs.readFileSync(path.join(path.dirname(capturePath), 'N4D5B0.log'));
    assert.equal(sha256(modeLog), '0d71e87063557cef75acd00bd1e38e40a0d15f016f22898e4fd336bb84b57060');
    const [preparedMode] = modeLog.toString().match(/NET4E2-PREPARATION tcp=\d+ mode=(\d+)/).slice(1);
    capturedSession = {map: session.subarray(98, 118), players, config, mode: Number(preparedMode)};
    diagnosticLog?.('[session-capture]', JSON.stringify({sha256: digest, mode: capturedSession.mode,
        machines: host.state.machineCount, local: host.state.localMachine, roster: host.state.slotToMachine,
        names: host.state.players.slice(0, players.length).map(entry => entry.name)}));
}
let col, ccm;
if (collision) {
    col = fs.readFileSync(colPath);
    ccm = fs.readFileSync(ccmPath);
    assert.equal(sha256(col), '9d3532465ad55f93fd78d3d9970b191d649f7c9a80cf527286c408706bd614f4');
    assert.equal(sha256(ccm), '32258b6609f05982fe57830432d473ed9f9d1afe551bbb0812de9af8f45d8291');
    inputs.set(path.join(path.dirname(target), 'tr00.col'), col);
    inputs.set(path.join(path.dirname(target), 'tr00.ccm'), ccm);
}
if (frd) {
    const geometry = fs.readFileSync(frdPath);
    const textures = fs.readFileSync(qfsPath);
    assert.equal(sha256(geometry), '53cdf71f6c8016c2cf3691d9f55d93892cbb43a7209659fde388d54a418ed6bf');
    assert.equal(sha256(textures), 'ea1fcaad199d6579bf8327b99c96b5dd3dcd94de48bbbf06cc8dc6977b09beff');
    inputs.set(path.join(path.dirname(target), 'tr00.frd'), geometry);
    inputs.set(path.join(path.dirname(target), 'tr000.qfs'), textures);
}
let sfx;
if (sfxMaterial) {
    sfx = fs.readFileSync(sfxPath);
    assert.equal(sha256(sfx), '41f159e9e6e41753c0cb6ca7b362b2733e32341c36a5e64e82dbd8ee39c434f7');
    inputs.set('/game/gamedata/render/pc/sfx.fsh', sfx);
}
if (worldInit) {
    for (const [file, source, digest] of [
        ['3tr00.hrz', horizonPath, 'bbf91528f21b22e23526a41fc3a874e8aead4bf87aaac3165923c47338628eb0'],
        ['sky.fsh', skyPath, '5d2cfbac7aec1e0f668a28dd4ec7b16312bfaebba7a6ef20e555454477a8cedd'],
    ]) {
        const data = fs.readFileSync(source);
        assert.equal(sha256(data), digest, file);
        inputs.set(path.join(path.dirname(target), file), data);
    }
}
if (sessionInit) {
    for (const [name, digest] of [
        ['WEATHER.FSH', '38b68ab252d2ac0f9dc4d82f4c5d92d021581c2fa35c266f8ea71462fe20e537'],
        ['COP0.FCE', 'd9274a02e21c7f07a45673d19ab267de8791265e50124bfd1e40eefd5d4d8ef9'],
        ['COP0.ART', '66038fea40607e70712b1062429bf25deab293ebf21e8c8f2039896ef3f4d9a5'],
    ]) {
        const data = fs.readFileSync(path.join(path.dirname(sfxPath), name));
        assert.equal(sha256(data), digest, name);
        inputs.set('/game/gamedata/render/pc/' + name.toLowerCase(), data);
    }
    const hud = fs.readFileSync(path.join(path.dirname(sfxPath), '../../DASHHUD/HUD98.FSH'));
    assert.equal(sha256(hud), '775348ef2840d54851f6249d40239315d013f398c54ea72600ff9d5977649c9e');
    inputs.set('/game/gamedata/dashhud/hud98.fsh', hud);
}
if (loadingFrontend) {
    for (const [name, sha] of [
        ['gamedata/dashhud/cp16bi.ffn', 'cb542d9f246d735ed2db1a62d9e135d8e46e18fad1f718d9506b507bd9e8e22c'],
        ['fedata/art/slides/23_00.qfs', '5f124f690511deff77933f12601a38ed6436474a86f8764d8db4e7e5a131fc94'],
        ['fedata/art/slides/t0_00.qfs', '2bdadf3e72ee6fa46f3f918c10d6992f765efe0df148d1f1a0c21dc054eae593'],
    ]) {
        const bytes = fs.readFileSync(path.join(catalogRoot, name));
        assert.equal(sha256(bytes), sha, name);
        inputs.set('/game/' + name, bytes);
    }
}
diagnosticLog?.('[simhts-runtime]', JSON.stringify({
    platform: process.platform, arch: process.arch, node: process.version, v8: process.versions.v8,
    fs: 'private MEMFS', resources: [...inputs].map(([file, data]) => [file, data.length, sha256(data)]),
}));

let phase = 'bootstrap';
let compared = false;
let frdObserved = false;
let firstTexture;
let colStructure;
const nativeLinks = [];
const recording = () => phase === 'load' || phase === 'frd';
const operations = [];
const optionalCatalog = new Map();
const runtime = require(path.resolve(modulePath));
const requestedTraffic = process.env.NET_IPX_17D_TRAFFIC;
const trafficPools = new Map([['off', 0], ['original', 8], ['medium', 16], ['high', 24], ['rush-hour', 40]]);
if (requestedTraffic !== undefined)
    assert(trafficPools.has(requestedTraffic), 'unsupported dedicated traffic profile');
runtime.ipx17dTrafficOption = requestedTraffic === undefined ? -1 : Number(requestedTraffic === 'off');
runtime.ipx17dTrafficPool = trafficPools.get(requestedTraffic) ?? (independentTrafficProbe ? 8 : 0);
runtime.ipx18bLobbyTraffic = +(process.env.NET_IPX_18B_LOBBY_TRAFFIC === '1');
runtime.ipx18bRoomRestart = +(process.env.NET_IPX_18B_ROOM_RESTART === '1');
if (runtime.ipx18bLobbyTraffic)
    assert(requestedTraffic === 'off' && mode === '--live-ipx-native-cpu-thrash', 'lobby traffic starts Off');
let dedicatedRuntimeExit;
runtime.textureProbeOnly = +texturesOnly;
runtime.worldInitProbe = +worldInit;
runtime.sessionInitProbe = +sessionInit;
runtime.ipx17dStorageConstructor = +independentTrafficProbe;
runtime.ipx17dTrafficLive = +(runtime.ipx17dTrafficPool > 0 && mode === '--live-ipx-native-cpu-thrash');
runtime.loadingFrontendProbe = +loadingFrontend;
runtime.liveIpxCreateProbe = +liveIpxCreate;
runtime.authorityOffline = +(process.env.NET_SERVER_2A === "1");
runtime.directNativeLobby = +(mode === '--live-ipx-native-cpu-thrash' &&
    process.env.NET_SERVER_1B_DIRECT_LOBBY === '1');
runtime.ipx17aRequireSlotFree = +(process.env.NET_IPX_17A_REQUIRE_SLOT_FREE === '1');
runtime.ipx17aSlotlessCreate = +(process.env.NET_IPX_17A_SLOTLESS_CREATE === '1');
runtime.ipx17aObserveFirstJoin = +(process.env.NET_IPX_17A_OBSERVE_FIRST_JOIN === '1');
runtime.ipx17aDedicatedLobby = +(process.env.NET_IPX_17A_DEDICATED_LOBBY === '1');
runtime.ipx17aLobbyEmptyGrace = +(process.env.NET_IPX_17A_LOBBY_EMPTY_GRACE === '1');
runtime.ipx17aCreatorControl = +Boolean(process.env.NET_IPX_17A_CREATOR_KEY);
if (process.env.NET_IPX_ROOM_OWNER !== undefined) {
    assert(runtime.ipx17aCreatorControl && /^0200[0-9a-f]{8}$/.test(process.env.NET_IPX_ROOM_OWNER),
        'room owner must be the creator node assigned by the relay');
    const node = Buffer.from(process.env.NET_IPX_ROOM_OWNER, 'hex');
    runtime.ipxRoomOwnerPresent = 1;
    runtime.ipxRoomOwnerHigh = node.readUInt32BE(0);
    runtime.ipxRoomOwnerLow = node.readUInt16BE(4);
}
if (process.env.NET_IPX_ROOM_NAME !== undefined) {
    const name = process.env.NET_IPX_ROOM_NAME;
    assert(process.env.NET_IPX_ROOM_OWNER && /^[A-Za-z0-9][A-Za-z0-9 _-]{0,10}$/.test(name) &&
        name.trim() === name, 'expected a bounded native room name');
    runtime.ipx17dRoomName = name;
}
runtime.ipx17aAlternateTrack = +(runtime.ipx17aCreatorControl && process.env.NET_IPX_17A_START_TRACK1 === '1');
runtime.ipx17aCreatorHotPursuit = +(runtime.ipx17aCreatorControl && process.env.NET_IPX_17A_START_HOT_PURSUIT === '1');
runtime.ipx17aTestStartBoundary = +(process.env.NET_IPX_17A_TEST_START_BOUNDARY === '1');
runtime.ipx17aTestRaceConfiguration = +(process.env.NET_IPX_17A_TEST_RACE_CONFIGURATION === '1');
runtime.ipx17aTestLoadWorld = +(process.env.NET_IPX_17A_TEST_LOAD_WORLD === '1');
runtime.ipx17aTestNoLocalView = +(process.env.NET_IPX_17A_TEST_NO_LOCAL_VIEW === '1');
runtime.ipx17aTestRacePrefix = +(process.env.NET_IPX_17A_TEST_RACE_PREFIX === '1');
runtime.ipx17aTestRaceSync = +(process.env.NET_IPX_17A_TEST_RACE_SYNC === '1');
runtime.ipx17aTestCreditBoundary = +(process.env.NET_IPX_17A_TEST_CREDIT_BOUNDARY === '1');
runtime.ipx17aTestCommandClock = +(process.env.NET_IPX_17A_TEST_COMMAND_CLOCK === '1');
runtime.ipx17aTestCommandReceive = +(process.env.NET_IPX_17A_TEST_COMMAND_RECEIVE === '1');
runtime.ipx17aTestActiveRace = +(process.env.NET_IPX_17A_TEST_ACTIVE_RACE === '1');
runtime.ipx17aObserveLastRaceQuit = +(process.env.NET_IPX_17A_OBSERVE_LAST_RACE_QUIT === '1');
runtime.ipx17aObserveRaceVacancy = +(process.env.NET_IPX_17A_OBSERVE_RACE_VACANCY === '1');
runtime.ipx17aExpireRaceVacancy = +(process.env.NET_IPX_17A_EXPIRE_RACE_VACANCY === '1');
runtime.ipx17aControlledRaceResult = +(process.env.NET_IPX_17A_CONTROLLED_RACE_RESULT === '1');
const managedDedicatedExit = runtime.ipx17aLobbyEmptyGrace || runtime.ipx17aExpireRaceVacancy;
runtime.nativeStart = +(runtime.authorityOffline ||
    (runtime.directNativeLobby && process.env.NET_SERVER_1B_NATIVE_START === '1'));
runtime.nativeRaceInput = +(runtime.nativeStart && process.env.NET_SERVER_1B_NATIVE_RACE_INPUT === '1');
runtime.separateWorldFan = +(runtime.nativeStart && process.env.NET_SERVER_1B_SEPARATE_WORLD_FAN === '1');
runtime.onRuntimeInitialized = async () => {
    const memfs = runtime.FS;
    assert(!runtime.nfsUserStorage && !runtime.IDBFS);
    for (const [file, data] of inputs) {
        memfs.mkdirTree(path.dirname(file));
        memfs.writeFile(file, data, {mode: 0o444});
    }
    if (nativeLobby) {
        const data = path.resolve(process.env.NET_SERVER_1B_GAME_DATA);
        for (const [file, expected] of [
            ['nfs3.exe', '240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6'],
            ['install.win', 'd1945efa039042ceb7bef3dca37819b10f87f4f06225a0e4ce68d89455edb08f'],
            ['drivers/nglide/thrash.ini', 'e2c4e128a3c9dd7fb6cddf10a83e29613f70c392e8b938eac0577a66ff98022c'],
            ['drivers/nglide/voodoo2a.dll', 'f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b'],
        ]) {
            const bytes = fs.readFileSync(path.join(data, file));
            const digest = sha256(bytes);
            assert.equal(digest, expected, file);
            memfs.mkdirTree(path.dirname('/game/' + file));
            let staged = bytes;
            if (mode === '--live-ipx-native-cpu-thrash' && file === 'drivers/nglide/thrash.ini') {
                // EA reads this capability through the original INI path.
                // The CPU surface provider supports fog off only.
                const profile = bytes.toString('ascii');
                const fogCapability = /^FogSupport=1(?=\r?$)/gm;
                assert.equal([...profile.matchAll(fogCapability)].length, 1, 'invalid archived fog capability');
                staged = Buffer.from(profile.replace(fogCapability, 'FogSupport=0'), 'ascii');
                diagnosticLog?.('[native-lobby-cpu-profile]', file, 'FogSupport=0', 'archived', digest,
                    'MEMFS', sha256(staged));
            }
            memfs.writeFile('/game/' + file, staged, {mode: 0o444});
            diagnosticLog?.('[native-lobby-bootstrap-file]', file, staged.length, sha256(staged));
        }
        for (const directory of ['gamedata/audio/speech/english', 'gamedata/audio/pc',
            'gamedata/audio/sfx', 'gamedata/carmodel', 'gamedata/render/pc', 'gamedata/dashhud',
            'fedata/movies', 'fedata/menus', 'fedata/art/slides', 'fedata/art/track',
            'fedata/art/showcase', 'fedata/text']) {
            if (fs.existsSync(path.join(data, directory))) memfs.mkdirTree('/game/' + directory);
        }
        if (mode === '--live-ipx-native-cpu-thrash') {
            const stageResources = require('../../net4d1b/resources.cjs');
            const assets = require('./room-assets.cjs')(memfs);
            if (trackRoot) {
                const catalogueBytes = fs.readFileSync(path.join(trackRoot, 'catalogue.json'));
                assert.equal(sha256(catalogueBytes), process.env.NET_IPX_ROOM_TRACK_CATALOGUE);
                const catalogue = JSON.parse(catalogueBytes);
                let plan;
                let roundIndex = 0;
                let preparation = 0;
                let preparedSky;
                let start;
                let pendingFinish;
                let reportFinish;
                let proposedGrid;
                let acceptedGrid;
                let sendConversionControl;
                const trialMailbox = process.env.NFS_CONVERSION_TRIAL_MAILBOX;
                if (trialMailbox && runtime._nfs_conversion_trial_at) {
                    let previous;
                    let reading = false;
                    setInterval(async () => {
                        if (!acceptedGrid || reading) return;
                        reading = true;
                        try {
                            const text = await fs.promises.readFile(trialMailbox, 'utf8');
                            if (text === previous) return;
                            const [attempt, tick, encoded] = text.trim().split(/\s+/).map(Number);
                            if (attempt !== acceptedGrid?.attempt || !Number.isInteger(tick) ||
                                tick < 1 || tick > 0xffffffff || !Number.isInteger(encoded) ||
                                encoded < 1 || encoded > 0xffffffff) return;
                            previous = text;
                            const queued = runtime._nfs_conversion_trial_at(tick, encoded);
                            diagnosticLog?.('[conversion-trial-input]', attempt, tick, encoded, queued);
                        } catch (error) {
                            if (error.code !== 'ENOENT') diagnosticLog?.('[conversion-trial-mailbox]', error.message);
                        } finally {
                            reading = false;
                        }
                    }, 40).unref();
                }
                runtime.hasConversionRoomPlan = () => plan?.mode === trackWire.conversionMode;
                runtime.approvedConversionAttempt = () => acceptedGrid?.attempt ?? 0;
                const nativeNodes = (pointer, count) => Array.from({length: count}, (_, i) =>
                    Buffer.from(runtime.HEAPU8.subarray(pointer + 6 * i, pointer + 6 * (i + 1))).toString('hex'));
                runtime.acceptConversionGrid = (request, pointer, count, owner, assignmentPointer) => {
                    const grid = proposedGrid;
                    proposedGrid = undefined;
                    if (grid?.request !== request ||
                        Buffer.from(runtime.HEAPU8.subarray(owner, owner + 6)).toString('hex') !== grid.creator)
                        return 0;
                    const machines = nativeNodes(pointer, count);
                    const machine = trackWire.conversionMachine(grid, machines);
                    const models = new Uint32Array(runtime.HEAPU8.buffer, assignmentPointer, 2 * count);
                    const assignments = Array.from({length: count}, (_, i) => [models[2 * i], models[2 * i + 1]]);
                    if (!machine || !trackWire.validConversionAssignments(assignments, count) ||
                        !sendConversionControl?.(trackWire.encodeFrame(trackWire.wire.conversionRoster,
                        {request, creator: grid.creator, attempt: grid.attempt, planId: grid.planId, machines, assignments})))
                        return 0;
                    acceptedGrid = {...grid, machines, assignments};
                    diagnosticLog?.('[conversion-assignments]', grid.attempt, JSON.stringify({machines, assignments}));
                    return machine;
                };
                runtime.approvedConversionGrid = (pointer, count, _local, output) => {
                    if (!acceptedGrid) return 0;
                    const machines = nativeNodes(pointer, count);
                    if (machines.length !== acceptedGrid.machines.length ||
                        machines.some((node, i) => node !== acceptedGrid.machines[i])) return 0;
                    new Uint32Array(runtime.HEAPU8.buffer, output, 2 * count).set(acceptedGrid.assignments.flat());
                    return trackWire.conversionMachine(acceptedGrid, machines) | acceptedGrid.conversion.laps << 8;
                };
                runtime.publishConversionStep = (attempt, tick, count, a, b, c, d, departed) => {
                    if (acceptedGrid?.attempt !== (attempt >>> 0)) return;
                    const packed = [a, b, c, d];
                    const fines = Array.from({length: count}, (_, index) => {
                        const pair = packed[index >> 2] >>> (8 * (index & 3)) & 0xff;
                        return {officer: (pair & 15) + 1, runner: (pair >>> 4) + 1};
                    });
                    if (!sendConversionControl?.(trackWire.encodeFrame(trackWire.wire.conversionStep,
                        {attempt: attempt >>> 0, tick: tick >>> 0, fines, departed})))
                        runtime.closeDedicatedIpxBridge?.();
                };
                runtime.receiveDedicatedTracks = (bytes, send) => {
                    const message = trackWire.decodeFrame(Buffer.from(bytes));
                    if (message?.op === trackWire.wire.clear) {
                        plan = null;
                        preparedSky = undefined;
                        start = pendingFinish = reportFinish = undefined;
                        proposedGrid = acceptedGrid = undefined;
                        runtime._nfs_room_track_projection(-1, -1);
                    }
                    if (message?.op === trackWire.wire.conversionStart) {
                        const grid = message.data;
                        proposedGrid = trackWire.validConversionGrid(plan, grid, roundIndex, preparation) &&
                            Number.isInteger(grid.request) && grid.request > 0 && grid.request <= 255 &&
                            grid.conversion.nodes.includes(grid.creator) ? grid : undefined;
                        sendConversionControl = send;
                        return;
                    }
                    if (message?.op === trackWire.wire.round) {
                        const announced = message.data;
                        const expected = plan?.rounds[announced?.index];
                        if (expected && plan.planId === announced.planId && announced.index === roundIndex &&
                            announced.preparation === preparation &&
                            Number.isSafeInteger(announced.attempt) && announced.attempt > 0 &&
                            announced.current?.id === expected.id && announced.current.revision === expected.revision) {
                            if (announced.previousAttempt !== undefined &&
                                acceptedGrid?.attempt === announced.previousAttempt &&
                                announced.attempt > announced.previousAttempt &&
                                trackWire.validConversionGrid(plan, announced, roundIndex, preparation) &&
                                announced.conversion.initialOfficer === acceptedGrid.conversion.initialOfficer &&
                                announced.conversion.nodes.join() === acceptedGrid.conversion.nodes.join() &&
                                JSON.stringify(announced.machines) === JSON.stringify(acceptedGrid.machines) &&
                                JSON.stringify(announced.assignments) === JSON.stringify(acceptedGrid.assignments)) {
                                acceptedGrid = announced;
                            }
                            start = announced;
                            reportFinish = report => send(trackWire.encodeFrame(trackWire.wire.finish, report));
                        }
                        return;
                    }
                    if (message?.op !== trackWire.wire.prepare) return;
                    const {planId, index, preparation: nextPreparation} = message.data ?? {};
                    plan = null;
                    preparedSky = undefined;
                    start = pendingFinish = reportFinish = undefined;
                    proposedGrid = acceptedGrid = undefined;
                    try {
                        const requested = trackWire.resolveRoomEvent(catalogue, message.data);
                        assert.equal(requested.planId, planId);
                        const choice = requested.rounds[index];
                        const series = [1, 2].includes(requested.mode) &&
                            requested.entrants <= trackWire.dedicatedSeriesCapacity;
                        assert(Number.isInteger(index) && choice &&
                            Number.isSafeInteger(nextPreparation) && nextPreparation > preparation &&
                            (requested.rounds.length === 1 || series) &&
                            requested.rounds.every(round => trackWire.supportsDedicatedRound(
                                catalogue, round, series ? 0 : requested.mode, round.variants, false)),
                            'This circuit, mode or material layout is unavailable for IPX');
                        if (choice.row < 9)
                            preparedSky = assets.stageOriginalTrack(data, catalogue.originals[choice.row]);
                        else {
                            assets.stageTrackPlan(trackRoot, catalogue, {...requested, rounds: [choice]});
                            preparedSky = memfs.readFile('/nfs3-custom-tracks/' + (choice.row - 9) + '/sky.fsh');
                        }
                        memfs.mkdirTree('/game/gamedata/tracks/trk' + choice.profile.toString(16).padStart(3, '0'));
                        plan = requested;
                        roundIndex = index;
                        preparation = nextPreparation;
                        send(trackWire.encodeFrame(trackWire.wire.received, {planId, index, preparation}));
                    } catch (error) {
                        send(trackWire.encodeFrame(trackWire.wire.rejected,
                            {planId, index, preparation: nextPreparation, message: error.message}));
                    }
                };
                runtime.beginNativeTrackFinish = (row, count) => {
                    pendingFinish = undefined;
                    if (plan && start?.current.row === row && start.index === roundIndex &&
                        reportFinish && count > 0 && count <= 16)
                        pendingFinish = {count, report: {planId: start.planId, index: roundIndex,
                            attempt: start.attempt, rows: []}};
                };
                runtime.appendNativeTrackFinish = (high, low, place, laps, finishTick) => {
                    if (!pendingFinish) return;
                    const node = (high >>> 0).toString(16).padStart(8, '0') +
                        (low >>> 0).toString(16).padStart(4, '0');
                    pendingFinish.report.rows.push({node, place, laps, finishTick: finishTick >>> 0});
                    if (pendingFinish.report.rows.length === pendingFinish.count) {
                        reportFinish(pendingFinish.report);
                        pendingFinish = undefined;
                    }
                };
                runtime.keepsCustomRoomTrackVariants = () =>
                    Boolean(plan && ([1, 2, trackWire.conversionMode].includes(plan.mode) ||
                        plan.rounds[roundIndex]?.row >= 9));
                runtime.canSetCustomRoomTrackVariant = (bit, value) => {
                    const round = plan?.mode === 0 ? plan.rounds[roundIndex] : null;
                    return !!round && round.row >= 9 && (bit === 0 || bit === 1) &&
                        (value === 0 || value === 1 && trackWire.supportsDedicatedRound(
                            catalogue, round, 0, 1 << bit, false));
                };
                runtime.customRoomTrack = (nativeMode, variants, traffic) => {
                    if (!plan) return -1;
                    const round = plan.rounds[roundIndex];
                    // All files for this revision were prepared. EA publishes
                    // live race options, which can change in the lobby.
                    if ([1, 2].includes(plan.mode) && (nativeMode !== 0 || variants !== round.variants))
                        return -2;
                    if (plan.mode === trackWire.conversionMode) {
                        return nativeMode === 3 && trackWire.supportsDedicatedRound(catalogue, round,
                            trackWire.conversionMode, variants, !!traffic) ? round.profile : -2;
                    }
                    return trackWire.supportsDedicatedRound(catalogue, round, nativeMode, variants, !!traffic)
                        ? round.profile : -2;
                };
                runtime.openCustomRoomTrack = () => {
                    const round = plan?.rounds[roundIndex];
                    runtime._nfs_room_track_projection(round?.profile ?? -1, (round?.row ?? 0) - 9);
                    return round?.row ?? -1;
                };
                runtime.nativeTrackSeriesReturnsToLobby = row => [1, 2].includes(plan?.mode) &&
                    start?.index === roundIndex && start.current.row === row;
                runtime.customRoomSky = profile => {
                    const round = plan?.rounds[roundIndex];
                    return round?.profile === profile ? preparedSky : null;
                };
                runtime.nativeUnusedTrackSlot = (mirror, entries, ordinal, material, index) => {
                    const round = plan?.rounds[roundIndex];
                    const track = round && (round.row >= 9 ? catalogue.addons[round.row - 9] : catalogue.originals[round.row]);
                    const proof = track?.headlessMaterials?.[mirror ? 1 : 0];
                    if (!proof || proof.entries !== entries) return -1;
                    if (ordinal >= 0) return proof.unused[ordinal]?.[1] ?? -1;
                    return proof.unused.some(([row, slot]) => row === material && slot === index) ? index : -1;
                };
            }
            const manifest = stageResources(memfs, data, true, {
                audit: Boolean(diagnosticLog), ownBuffers: true, carAssets: assets,
            });
            const stageAsset = (file, source, expected) => {
                const guest = '/game/' + file;
                const length = assets.stage(guest, path.join(source, file));
                if (expected) assert.equal(assets.sha256(guest), expected, file);
                return length;
            };
            diagnosticLog?.('[native-lobby-catalog]', JSON.stringify(manifest));
            const addonManifest = path.join(data, 'vehicle-addons.json');
            const trackManifest = path.join(data, 'track-addons.json');
            const originalTextures = new Set(fs.existsSync(trackManifest)
                ? JSON.parse(fs.readFileSync(trackManifest)).hostOriginals : []);
            for (const [file, digest] of [
                ['gamedata/audio/sfx/fesfx.bnk', '0a6a947b64801b0034e7d42c882893dfa1904d88afa314316f2fa687bd2199a9'],
                ['gamedata/audio/pc/show1.map', '7f36edb742e558dd07020571e37969982555612e2cf24a16beb16af04d67c20b'],
                ['gamedata/audio/pc/show1.mus', '577090b7c7da0da7bb3475640ae7435239d8bd81a1266db12b88c6bfa252746c'],
                ['gamedata/audio/pc/show2.map', '9c7c2e82859cdfecee2f831089ad1ab1230f019c9f762d4043480d1474fa480c'],
                ['gamedata/audio/pc/show2.mus', '326e1d3f0ef986c6fdc4383773af9bc809d6365e4a5b26c2f141c498603fd6cd'],
                ['gamedata/audio/pc/show3.map', '9616fd2a0f917106dde13aec10da9eea67c8801578f11f63ffc730dd1aaa186b'],
                ['gamedata/audio/pc/show3.mus', '8d0139448acaa99f7cd6602f8022b3cfd15cc74eea62425a1c7652314f534269'],
                ['gamedata/audio/pc/show4.map', '0c2c29e47e7f76dc443bc1de17ab26a1977b2e5a3f7f4c7793eaa9dbb5ac9716'],
                ['gamedata/audio/pc/show4.mus', '776fdcb13f70b417dfb50d733239ecc58b5376d236ed9640555b543119521308'],
                ['gamedata/audio/pc/show5.map', '0c2c29e47e7f76dc443bc1de17ab26a1977b2e5a3f7f4c7793eaa9dbb5ac9716'],
                ['gamedata/audio/pc/show5.mus', 'c7529d2786c08922200f144b6f374671c7bfa953988591cebc17d874de9faab3'],
                ['gamedata/audio/pc/show6.map', '035c4e71078392ead9cb3f3b2c0848a896dd39420649ff149c8700d1d52f0726'],
                ['gamedata/audio/pc/show6.mus', '9cded49c6643731e4e7a76c11014640725bd3a62ce7a0a111daff3949e277f0b'],
                ['gamedata/audio/pc/show7.map', '0c2c29e47e7f76dc443bc1de17ab26a1977b2e5a3f7f4c7793eaa9dbb5ac9716'],
                ['gamedata/audio/pc/show7.mus', 'd8fd7074a6a550297e3c128020f0b55f107165aa141b8049bf42df9132abbee6'],
                ['gamedata/audio/pc/show8.map', '7f36edb742e558dd07020571e37969982555612e2cf24a16beb16af04d67c20b'],
                ['gamedata/audio/pc/show8.mus', '577090b7c7da0da7bb3475640ae7435239d8bd81a1266db12b88c6bfa252746c'],
                ['fedata/art/logos.qfs', 'af45f1f6fff4fc6a9e2681c96c87fdcde2629fb490b2f511725ea97e7cad1a30'],
                ['fedata/art/mmnu.qfs', '6e4f1e8554d26a66ffacc1a7be5a151ff603ddcac4f3b7dc237b839bf711ec22'],
                ['fedata/art/title.qfs', '1c3200ddc5a0bb5157a6844e02ad6ffe0c0a713b871f7ef53caffedf51e68904'],
                ['fedata/art/int_back.qfs', 'af9aeb9ff124169574eb21f5d686db939ae05a5125ba2065bd269255fe356587'],
                ['fedata/art/mouse.fsh', '2094cc9144333d109ae007085115ee446d3830fb883973b0c427e743d63dcc31'],
                ['fedata/text/arial10b.ffn', 'a44abe7ef04c17f1c2c98e5060a2abb7729c248f81c0829a5acb5cdf16022a07'],
                ['fedata/text/cred.ffn', 'ab4964c614e5dcdc0caad1a5e13d7b40d755faa9e2a177ba4b02794491601cdd'],
                ['fedata/text/cred10i.ffn', '903ea03301c957f065c7c5e0cc00d03c6324e1603816d0435a1020ac3ac2911f'],
                ['fedata/text/credi.ffn', '2c56290a3725f719f2c120a18ca9d530c1fb688509d2ea940bae5c9a80292549'],
                ['fedata/text/sci20.ffn', '89eedcf8ebdeaad570fb9b5b0b733269515ac37f6973ecb5494217983b62f9ef'],
            ]) {
                const length = stageAsset(file, data, digest);
                diagnosticLog?.('[native-lobby-bootstrap-file]', file, length, digest);
            }
            if (runtime.nativeStart || runtime.ipx17aTestLoadWorld) {
                // Read the original assets for the selected probe catalog.
                const files = [];
                function stageRaceAssets(directory) {
                    for (const item of fs.readdirSync(path.join(data, directory), {withFileTypes: true})) {
                        const relative = path.posix.join(directory, item.name);
                        if (item.isDirectory()) { stageRaceAssets(relative); continue; }
                        assert(item.isFile(), relative);
                        const guest = '/game/' + relative;
                        if (memfs.analyzePath(guest).exists) continue;
                        const source = originalTextures.has(relative) ? path.join(data, '../track-stock') : data;
                        const length = stageAsset(relative, source);
                        if (diagnosticLog) files.push([relative, length, assets.sha256(guest)]);
                    }
                }
                for (const directory of ['gamedata/tracks/trk000', 'gamedata/render/pc',
                    'gamedata/dashhud', 'gamedata/audio/sfx', 'gamedata/audio/speech/english',
                    'fedata/art/slides'])
                    stageRaceAssets(directory);
                const checked = (file, digest) => {
                    const bytes = memfs.readFile('/game/' + file);
                    assert.equal(sha256(bytes), digest, file);
                    return bytes;
                };
                const sfx = checked('gamedata/render/pc/sfx.fsh',
                    '41f159e9e6e41753c0cb6ca7b362b2733e32341c36a5e64e82dbd8ee39c434f7');
                const skies = new Map([[0, checked('gamedata/tracks/trk000/sky.fsh',
                    '5d2cfbac7aec1e0f668a28dd4ec7b16312bfaebba7a6ef20e555454477a8cedd')]]);
                // EA can select either of these Hometown map/stream pairs.
                for (const [file, expected] of [
                    ['gamedata/audio/pc/hometech.map', '1d57441e2e41a188f1dd8b7c050c895917e3b956a1302669b6ae005e007e488f'],
                    ['gamedata/audio/pc/hometech.mus', 'aa85b4409ca5b550bf53f56895cb60bbe9329c81ef957a1fc1ad8c0ce5fc42a8'],
                    ['gamedata/audio/pc/homerock.map', '263d9e8d0874ffc0fa70502bac4374a8940483f57e39c7d0c622dbb7cf5fd3eb'],
                    ['gamedata/audio/pc/homerock.mus', '860c4836547e747325467888c385f9276a029b296e8fcee555b67a4c48fae578'],
                ]) {
                    const length = stageAsset(file, data, expected);
                    if (diagnosticLog) files.push([file, length, expected]);
                }
                if (runtime.ipx17aAlternateTrack) {
                    const track = 'gamedata/tracks/trk001';
                    stageRaceAssets(track);
                    stageRaceAssets('gamedata/audio/pc');
                    for (const [name, digest] of [
                        ['tr01.frd', '9d3980a971fb6b1036d680d8757b0c103cb3116a936994c327ea571bcf6053b5'],
                        ['tr01.col', '06127c6dd7c68a802bd8c98b804cbde993ec4bb2578dacce173ce1f08d538bde'],
                        ['tr01.ccm', '7342bdd682659160ef0328a8b6ce6d70e033294cc75635b9b125d7f5dbc295bb'],
                        ['tr010.qfs', '9846e7b854b39f20a60f799ac0c2ac3ca64d06d355d3ff7552c145a6c58cd9e3'],
                        ['simhts.dat', 'd5201a0853c5be42f0632fa3545f9c2417606d2f107c2d6d40b6c5491f965bf9'],
                        ['3tr01.hrz', 'b1965b755e19c5b89f3172b7ca3ec8f5296cdd7989c2bec588ff2c1d4c9a8322'],
                    ]) checked(`${track}/${name}`, digest);
                    skies.set(1, checked(`${track}/sky.fsh`,
                        'd4baa3a18f74238bb46052f52b123b66d9601de37ea8d325671cfa693e1ef851'));
                }
                const matches = (source, address, length) => +(Boolean(source) && Buffer.from(runtime.HEAPU8.buffer,
                    address, length).equals(source));
                runtime.nativeRaceSfxMatches = (address, length) => matches(sfx, address, length);
                const sky = skies.get(0);
                // Preserve the Hometown interface for the archived probes.
                const skyFor = track => runtime.customRoomSky?.(track) ?? skies.get(track);
                let loadedSky = sky;
                runtime.nativeRaceSkyMatches = (address, length, track = 0) => matches(skyFor(track), address, length);
                runtime.nativeRaceSkyWord = offset => loadedSky.readUInt32LE(offset);
                runtime.nativeRaceSkyLength = track => (loadedSky = skyFor(track))?.length ?? 0;
                diagnosticLog?.('[native-race-assets]', JSON.stringify(files));
            }
            if (fs.existsSync(addonManifest) || process.env.NET_IPX_VEHICLE_DATA) {
                const { sha256: expected, files } = JSON.parse(fs.readFileSync(addonManifest));
                if (files.includes('car-catalogue.tsv'))
                    memfs.writeFile('/game/car-catalogue.tsv', fs.readFileSync(path.join(data, 'car-catalogue.tsv')), {mode: 0o444});
                const entries = files.map(file => [file, assets.sha256('/game/' + file)]);
                const digest = sha256(Buffer.from(JSON.stringify(Object.fromEntries(entries))));
                assert(digest === expected && digest === process.env.NET_IPX_VEHICLE_DATA,
                    'Vehicle or track simulation data mismatch between HOST MEMFS and configured IPX build');
                runtime.ipxVehicleData = digest;
                diagnosticLog?.('[ipx-vehicle-data] HOST MEMFS sha256=' + digest, 'files=' + entries.length,
                    'trackFiles=' + files.filter(file => file.startsWith('gamedata/tracks/')).length);
            }
        }
        for (const directory of ['fedata/config', 'fedata/save', 'fedata/stats/carspecs'])
            memfs.mkdirTree('/game/' + directory);
    }
    if (sessionInit) {
        const stageResources = require('../../net4d1b/resources.cjs');
        const manifest = stageResources(memfs, catalogRoot, false);
        for (const {path: name, bytes} of manifest.records) optionalCatalog.set('/game/' + name, bytes);
        diagnosticLog?.('[session-catalog-resources]', JSON.stringify(manifest));
        assert(Buffer.from(memfs.readFile('/game/nfs3.ini')).equals(ini));
        memfs.chmod('/game/nfs3.ini', 0o444);
        runtime.stageCapturedRoster = (mapAddress, playersAddress, configAddress, configCount) => {
            assert.equal(capturedSession.config.length, configCount);
            assert.equal(phase, 'bootstrap');
            runtime.HEAPU8.set(capturedSession.map, mapAddress);
            for (const [index, row] of capturedSession.players.entries())
                runtime.HEAPU8.set(row, playersAddress + 96 * index + 9);
            const config = new DataView(runtime.HEAPU8.buffer, configAddress, 4 * configCount);
            capturedSession.config.forEach((value, index) => config.setUint32(4 * index, value, true));
            return capturedSession.mode;
        };
    } else {
        const source = ini.toString();
        if (nativeLobby) assert(/^NoMovies=0(?=\r?$)/m.test(source), 'expected archived NoMovies setting');
        memfs.writeFile('/game/nfs3.ini', nativeLobby ? source.replace(/^NoMovies=0(?=\r?$)/m, 'NoMovies=1') : ini,
            {mode: 0o444});
    }

    if (process.env.NET_SERVER_3A_PACK_BOOTSTRAP) {
        assert(runtime.authorityOffline && runtime.nativeStart && !runtime.directNativeLobby);
        const packBootstrap = require('../server-3a/pack_bootstrap.cjs');
        const packed = packBootstrap(memfs,process.env.NET_SERVER_3A_PACK_BOOTSTRAP);
        diagnosticLog?.('[server-3a-bootstrap-package]',JSON.stringify(packed));
        return;
    }

    const {open, read, close} = memfs;
    function record(entry) {
        operations.push(entry);
        assert(operations.length <= (sessionInit ? 4096 : worldInit ? 224 : frd ? 192 : 64), 'unexpected file activity');
        diagnosticLog?.('[simhts-fs]', JSON.stringify(entry));
    }
    memfs.open = function (...args) {
        const stream = open.apply(this, args);
        if (recording() && memfs.isFile(stream.node.mode)) {
            record({op: 'open', path: stream.path, fd: stream.fd, bytes: memfs.stat(stream.path).size});
        }
        return stream;
    };
    memfs.read = function (stream, buffer, offset, length, position) {
        const start = position === undefined ? stream.position : position;
        const actual = read.call(this, stream, buffer, offset, length, position);
        if (recording() && memfs.isFile(stream.node.mode))
            record({op: 'read', path: stream.path, fd: stream.fd, start, requested: length, bytes: actual});
        return actual;
    };
    memfs.close = function (stream) {
        const entry = {op: 'close', path: stream.path, fd: stream.fd};
        const result = close.call(this, stream);
        if ((recording() || phase === 'free') && (inputs.has(entry.path) || optionalCatalog.has(entry.path))) record(entry);
        return result;
    };
    runtime.simhtsPhase = next => {
        const order = frd ? ['bootstrap', 'load', 'inspect', 'frd', 'free', 'done']
            : ['bootstrap', 'load', 'inspect', 'free', 'done'];
        assert.equal(next, order[order.indexOf(phase) + 1]);
        phase = next;
    };
    if (loadingFrontend) {
        runtime.loadingTileOracle = (texture, image, pitch, left, top, right, bottom, s0, t0, s1, t1) => {
            assert.equal(phase, 'load');
            assert.deepEqual([pitch, left, top, right, bottom, s0, t0, s1, t1],
                [7680, 240, 0, 816, 576, 0, 0, 1, 1]);
            const heap = runtime.HEAPU8;
            const words = new DataView(heap.buffer, texture, 256 * 512);
            const expected = [], actual = [];
            // Independent integer oracle. This fixture expands 256 texels over 576 pixel centres.
            const regions = [[237, 0], [372, 161], [528, 280], [810, 569]];
            for (const [startX, startY] of regions) {
                for (let y = startY; y < startY + 12; ++y) {
                    for (let x = startX; x < startX + 12; ++x) {
                        let rgba = [0, 0, 0, 0];
                        if (x >= 240 && x < 816 && y < 576) {
                            const u = Math.floor(((x - 240) * 2 + 1) * 2 / 9);
                            const v = Math.floor((y * 2 + 1) * 2 / 9);
                            const word = words.getUint16(v * 512 + u * 2, true);
                            if (word & 0x8000) rgba = [10, 5, 0].map(shift =>
                                Math.round(((word >>> shift) & 31) / 31 * 255)).concat(255);
                        }
                        expected.push(...rgba);
                        const start = image + y * pitch + 4 * x;
                        actual.push(...heap.subarray(start, start + 4));
                    }
                }
            }
            const output = Buffer.from(actual), reference = Buffer.from(expected);
            const distinct = new Set(Array.from({length: reference.length / 4}, (_, i) => reference.readUInt32LE(4 * i)));
            assert(distinct.size > 2, 'oracle did not sample enough distinct colors');
            diagnosticLog?.('[loading-tile-oracle]', JSON.stringify({regions, regionSize: 12, pixels: output.length / 4,
                distinct: distinct.size, textureSha256: sha256(heap.subarray(texture, texture + 131072)),
                expected: sha256(reference), actual: sha256(output), matches: output.equals(reference)}));
            assert.deepEqual(output, reference, 'Loading tile RGBA or rectangle coverage');
        };
    }
    runtime.simhtsCompare = (address, length) => {
        assert.equal(phase, 'inspect');
        assert.equal(length, original.length);
        const actual = Buffer.from(runtime.HEAPU8.subarray(address, address + length));
        compared = actual.equals(original);
        diagnosticLog?.('[simhts-compare]', JSON.stringify({bytes: actual.length, sha256: sha256(actual), compared}));
        return +compared;
    };
    if (collision) {
        const validateCol = require('./col_validation.cjs');
        const copy = (address, length) => Buffer.from(runtime.HEAPU8.subarray(address, address + length));
        runtime.colInspect = (colAddress, ccmAddress, heightsAddress, fieldAddress) => {
            assert.equal(phase, 'inspect');
            const data = new DataView(runtime.HEAPU8.buffer, fieldAddress, 11 * 4);
            const fields = Array.from({length: 11}, (_, index) => data.getUint32(4 * index, true));
            const result = validateCol({
                original: col, live: copy(colAddress, col.length - 16), fields,
                sourceCcm: ccm, ccm: copy(ccmAddress, ccm.length),
                originalHeights: original, heights: copy(heightsAddress, original.length), sha256,
            });
            diagnosticLog?.('[col-structure]', JSON.stringify(result));
            colStructure = result;
            compared = true;
        };
    }
    if (frd) {
        if (worldInit) {
            const sky = inputs.get(path.join(path.dirname(target), 'sky.fsh'));
            runtime.worldSkyCompare = (address, length) => {
                assert.equal(phase, 'load');
                const actual = Buffer.from(runtime.HEAPU8.subarray(address, address + length));
                const matches = actual.equals(sky);
                diagnosticLog?.('[world-sky-compare]', JSON.stringify({bytes: length, sha256: sha256(actual), matches}));
                return +matches;
            };
            runtime.worldSkyWord = offset => sky.readUInt32LE(offset);
        }
        runtime.frdSfxCompare = (address, length) => {
            assert(sfx && phase === 'load');
            const archive = Buffer.from(runtime.HEAPU8.subarray(address, address + length));
            const matches = archive.equals(sfx);
            diagnosticLog?.('[frd-sfx-compare]', JSON.stringify({bytes: archive.length, sha256: sha256(archive), matches}));
            return +matches;
        };
        runtime.frdSfxPixels = (index, address, length) => {
            assert(sfx && (phase === 'load' || phase === 'frd'));
            const name = `lin${index}`;
            const count = sfx.readUInt32LE(8);
            let offset;
            for (let i = 0; i < count; ++i) {
                const entry = 16 + i * 8;
                if (sfx.toString('ascii', entry, entry + 4) === name) {
                    offset = sfx.readUInt32LE(entry + 4);
                    break;
                }
            }
            assert.notEqual(offset, undefined, name);
            assert.equal(sfx[offset], 0x7d);
            const width = sfx.readUInt16LE(offset + 4);
            const height = sfx.readUInt16LE(offset + 6);
            assert.equal(length, width * height * 2);
            const pixels = Buffer.from(runtime.HEAPU8.subarray(address, address + length));
            const expected = Buffer.alloc(length);
            const alpha = new Set();
            for (let i = 0; i < width * height; ++i) {
                const p = sfx.readUInt32LE(offset + 16 + i * 4);
                const argb = p === 0xff00f800 || p === 0xff00fb00 ? 0
                    : ((p >>> 16) & 0xf000) | ((p >>> 12) & 0x0f00) |
                      ((p >>> 8) & 0x00f0) | ((p >>> 4) & 0x000f);
                expected.writeUInt16LE(argb, 2 * i);
                alpha.add(argb >>> 12);
            }
            const matches = pixels.equals(expected);
            diagnosticLog?.('[frd-sfx-pixels]', JSON.stringify({
                name, width, height, pitch: width * 2, bytes: length, alpha: [...alpha].sort((a, b) => a - b),
                sha256: sha256(pixels), expected: sha256(expected), matches,
            }));
            assert(matches && [...alpha].some(value => value > 0 && value < 15), 'EA ARGB4444 source or alpha');
        };
        runtime.frdShpiCompare = (address, length) => {
            assert.equal(phase, 'load');
            const actual = Buffer.from(runtime.HEAPU8.subarray(address, address + length));
            const digest = sha256(actual);
            const matches = actual.length === 1056304 &&
                digest === '8d678851cf84cf99dd248a88da9cb7bb3c287e4740a9d92e0df6ea40cdf8b50c';
            if (matches) {
                const member = actual.readUInt32LE(20);
                assert.equal(actual.readUInt16LE(member + 4), 64);
                assert.equal(actual.readUInt16LE(member + 6), 64);
                firstTexture = actual.subarray(member + 16, member + 16 + 8192);
            }
            diagnosticLog?.('[frd-shpi-compare]', JSON.stringify({bytes: actual.length, sha256: digest, matches}));
            return +matches;
        };
        runtime.frdFirstTexture = (address, length) => {
            const pixels = Buffer.from(runtime.HEAPU8.subarray(address, address + length));
            const matches = pixels.equals(firstTexture);
            diagnosticLog?.('[frd-first-texture]', JSON.stringify({bytes: length, sha256: sha256(pixels), matches}));
            assert(matches, 'CPU texture does not retain the first SHPI payload');
        };
        runtime.frdObserveLink = (sample, blockAddress) => {
            // The same native helper links vehicle data after the CCM scan.
            if (sessionInit && phase === 'frd') return;
            assert.equal(phase, 'load');
            assert(nativeLinks.length < ccm.readUInt32LE(4), 'unexpected CCM-to-FRD references');
            nativeLinks.push({sample, blockAddress});
        };
        runtime.frdInspect = (address, count, stride, guestBase) => {
            assert.equal(phase, 'frd');
            const view = new DataView(runtime.HEAPU8.buffer, address, count * stride);
            const centres = Array.from({length: count}, (_, i) =>
                [0, 4, 8].map(offset => view.getFloat32(i * stride + 0x78 + offset, true)));
            const vertices = Array.from({length: count}, (_, i) => view.getUint32(i * stride + 0x58, true));
            if (nativeLinks.length) {
                const links = nativeLinks.sort((a, b) => a.sample - b.sample);
                assert.deepEqual(links.map(link => link.sample), colStructure.ccmIndices);
                for (const link of links) {
                    const block = link.sample >> 3;
                    assert(block < count && link.blockAddress === guestBase + block * stride);
                    Object.assign(link, {block, centre: centres[block], vertices: vertices[block]});
                }
                diagnosticLog?.('[frd-native-links]', JSON.stringify(links));
            }
            diagnosticLog?.('[frd-native-blocks]', JSON.stringify({centres, vertices}));
            frdObserved = true;
        };
    }
    if (process.env.NET_SERVER_1C_OUTPUT) runtime._nfs_server_1c_set_seed(197);
    if (runtime.authorityOffline) {
        assert.equal(mode, '--live-ipx-native-cpu-thrash');
        assert(!runtime.directNativeLobby && typeof runtime._nfs_server_2a_tick === 'function');
        if (process.env.NET_SERVER_2C_TRACE)
            require('../server-2c/restore_probe.cjs').start(runtime);
        else if (process.env.NET_SERVER_2C_LOOPBACK === '1') {
            const prediction = require('../server-2c/preview.cjs').open(runtime,
                path.dirname(path.resolve(modulePath)), process.env.NET_SERVER_2C_KERNEL);
            require('../server-2a/server.cjs').startHost(runtime, prediction);
        } else
            require('../server-2a/server.cjs').startHost(runtime);
    } else if (liveIpxCreate) {
        const { compileFunction } = require('node:vm');
        const source = fs.readFileSync(path.join(__dirname, '../browser.js'), 'utf8');
        // Use the existing browser relay framing and queues. Its optional
        // diagnostic query is empty in this standalone Node harness.
        const connect = compileFunction(source + '\nreturn connectNetIpx;', ['location'])({search: ''});
        const url = new URL(process.env.NET_SERVER_1B_IPX_URL);
        const ipx17a = process.env.NET_IPX_17A === '1';
        const wideLobby = ipx17a && process.env.NET_IPX_17A_WIDE_LOBBY === '1';
        const packagedPort = Number(process.env.NET_IPX_PACKAGED_ROOM_PORT);
        const packagedOrigin = Number.isInteger(packagedPort) && packagedPort >= 1024 && packagedPort <= 65535
            ? 'ws://127.0.0.1:' + packagedPort : null;
        const expandedEndpoint = (url.origin === packagedOrigin || ['8067', '8068', '8069', '8074'].includes(url.port) ||
            (runtime.ipx18bLobbyTraffic && url.port === '8075') ||
            (runtime.ipx18bRoomRestart && ['8076', '8077', '8078', '8079', '8081', '8088'].includes(url.port))) && url.pathname === '/netipx1/ipx17b';
        const legacyRoomRoster = ipx17a && !wideLobby && !!runtime.ipx17dRoomName &&
            process.env.NET_IPX_17D_LEGACY_ROOM_ROSTER === '1' && expandedEndpoint;
        if (wideLobby)
            assert(runtime.ipx17aDedicatedLobby && runtime.ipx17aObserveFirstJoin &&
                (!runtime.ipx17aTestNoLocalView || runtime.ipx17aTestActiveRace) &&
                (!runtime.ipx17aTestStartBoundary || runtime.ipx17aTestRaceConfiguration),
                'wide transport probe requires native dedicated Join and the active-race flag beyond the camera');
        assert(url.protocol === 'ws:' && url.hostname === '127.0.0.1' &&
            (legacyRoomRoster || (wideLobby ? (url.port === '8064' && url.pathname === '/netipx1/ipx17a' ||
                         expandedEndpoint) :
             ipx17a ? url.port === (runtime.ipx17aObserveLastRaceQuit ? '8065' : '8063') &&
                       url.pathname === '/netipx1/ipx9' :
                       url.port !== '' && url.pathname === '/netipx1/ipx2')) && !url.search && !url.hash &&
            !url.username && !url.password, 'expected the isolated loopback IPX relay');
        if (runtime.ipxVehicleData) url.searchParams.set('vehicleData', runtime.ipxVehicleData);
        let room = null;
        if (runtime.ipx17aCreatorControl) {
            let sendPacket;
            const key = Buffer.from(process.env.NET_IPX_17A_CREATOR_KEY, 'hex');
            assert((wideLobby || legacyRoomRoster || (ipx17a && runtime.ipx17aObserveLastRaceQuit && url.port === '8065')) &&
                key.length === 16 && typeof runtime._nfs_ipx17a_room_request === 'function');
            room = {
                open(send) {
                    sendPacket = send;
                    require('../voice/native-voice-bridge.cjs').attachNativeVoice(runtime, send);
                    runtime.replyDedicatedRoom = (op, id, value, ...node) =>
                        send(Uint8Array.of(0x17, 0x41, op + 16, id, value, ...node));
                    assert(send(Uint8Array.of(0x17, 0x41, 0, ...key)));
                    if (packagedOrigin && runtime.ipx17dRoomName)
                        runtime.publishDedicatedLobbyReady = () => send(Uint8Array.of(0x17, 0x41, 28, 0, 0));
                },
                receiveTracks(bytes) {
                    runtime.receiveDedicatedTracks?.(bytes, sendPacket);
                },
                receive(bytes) {
                    if (bytes.length !== 11) return;
                    const [op, id, value, ...node] = bytes.subarray(2);
                    if (!runtime._nfs_ipx17a_room_request(op, id, value, ...node))
                        runtime.replyDedicatedRoom(op, id, 0, ...node);
                },
            };
        }
        if (process.env.NET_IPX_17C_TRACE)
            runtime.netIpxObserveSend = require('./ipx17c_clock_trace.cjs').open(runtime, process.env.NET_IPX_17C_TRACE);
        const closeBridge = await connect(runtime, url.href, diagnosticLog, room, legacyRoomRoster, false, packagedOrigin);
        if (managedDedicatedExit) {
            runtime.closeDedicatedIpxBridge = () => {
                diagnosticLog?.('[ipx17a-room-exit] closing isolated IPX bridge after native release');
                closeBridge();
            };
            runtime.finishDedicatedIpxHost = code => {
                diagnosticLog?.('[ipx17a-room-exit] application returned to the runtime with status', code);
                setImmediate(() => {
                    try {
                        runtime._nfs_ipx17a_exit_runtime(code);
                    } catch (error) {
                        // Emscripten's Node quit handler throws after onExit.
                        if (error?.name !== 'ExitStatus' || error.status !== code || dedicatedRuntimeExit !== code)
                            throw error;
                    }
                });
            };
        }
        if (runtime.nativeStart) {
            if (runtime.nativeRaceInput) {
                const tickCount = runtime._nfs_server_1b_tick_count;
                const ticks = runtime._nfs_server_1b_ticks;
                assert(tickCount && ticks, 'expected native race tick observers');
                let published = 0;
                let previous = '';
                let savedInitial = false;
                const observeHostTicks = () => {
                    if (process.env.NET_SERVER_1C_OUTPUT && !savedInitial) {
                        const initial = runtime._nfs_server_1c_initial();
                        if (initial) {
                            const size = runtime._nfs_server_1c_initial_bytes();
                            const target = path.join(process.env.NET_SERVER_1C_OUTPUT, 'host-initial.bin');
                            fs.writeFileSync(target + '.tmp',
                                Buffer.from(runtime.HEAPU8.subarray(initial, initial + size)), {flag:'wx'});
                            fs.renameSync(target + '.tmp', target);
                            savedInitial = true;
                        }
                    }
                    const total = tickCount();
                    const data = new DataView(runtime.HEAPU8.buffer, ticks(), total * 936);
                    for (; published < total; ++published) {
                        const start = published * 936;
                        const at = (word) => data.getUint32(start + 4 * word, true);
                        if (!at(16) || !at(24)) continue;
                        const sample = {finishMs: data.getFloat64(start, true), tick: at(10), cursor: at(11),
                            consumed: at(12), credit: at(13), ordinal: at(14), halfSignals: at(15),
                            slot0: at(22), slot1: at(23)};
                        const commands = sample.slot0 + ':' + sample.slot1;
                        if (commands !== previous || sample.tick % 32 === 0)
                            diagnosticLog?.('[server-1b-active-tick]', JSON.stringify(sample));
                        previous = commands;
                    }
                };
                setInterval(observeHostTicks, 100).unref();
            }
            const input = require('node:readline').createInterface({input: process.stdin});
            input.on('line', line => {
                if (line === 'start') runtime._nfs_live_ipx_start();
                else if (line === 'comparison' && process.env.NET_SERVER_1C_OUTPUT) {
                    const count = runtime._nfs_server_1b_tick_count();
                    const directory = process.env.NET_SERVER_1C_OUTPUT;
                    for (const [name, pointer, stride] of [
                        ['ticks', runtime._nfs_server_1b_ticks(), 936],
                        ['comparison', runtime._nfs_server_1c_frames(), runtime._nfs_server_1c_frame_bytes()],
                    ]) {
                        fs.writeFileSync(path.join(directory, 'host-' + name + '.bin'),
                            Buffer.from(runtime.HEAPU8.subarray(pointer, pointer + count * stride)),
                            {flag: 'wx'});
                    }
                    diagnosticLog?.('[server-1c-capture]', count);
                } else if (line === 'stop') {
                    runtime._nfs_live_ipx_finish();
                    input.close();
                } else if (runtime.nativeRaceInput && /^(escape|enter|tab|left|up|right|down) (down|up)$/.test(line)) {
                    const [key, edge] = line.split(' ');
                    const codes = {escape: 27, enter: 13, tab: 9, left: 37, up: 38, right: 39, down: 40};
                    assert(runtime._nfs_live_ipx_menu_key?.(codes[key], +(edge === 'down')),
                        'SDL did not queue the requested test key');
                }
            });
        } else if (runtime.ipx17aTestStartBoundary) {
            const input = require('node:readline').createInterface({input: process.stdin});
            input.on('line', line => {
                if (line === 'start') runtime._nfs_live_ipx_start();
                else if (line === 'stop') {
                    runtime._nfs_live_ipx_finish();
                    input.close();
                }
            });
        } else if (runtime.ipx17aLobbyEmptyGrace && process.env.NET_IPX_17A_TEST_CLOSE_BRIDGE_ON_RELEASE === '1') {
            const input = require('node:readline').createInterface({input: process.stdin});
            input.once('line', line => {
                assert.equal(line, 'close-test-bridge');
                runtime.closeDedicatedIpxBridge();
                input.close();
            });
        } else if (liveIpxCreate === 2 || runtime.directNativeLobby) {
            process.stdin.setEncoding('utf8');
            process.stdin.once('data', () => runtime._nfs_live_ipx_finish());
        }
    }
    runtime.callMain([]);
};
runtime.onExit = code => {
    if (liveIpxCreate) {
        process.stdin.pause();
        process.exitCode = code;
        if (managedDedicatedExit) {
            dedicatedRuntimeExit = code;
            diagnosticLog?.('[ipx17a-room-exit] runtime exited with status', code);
        }
        return;
    }
    const worldBlockedAfterCleanup = sessionInit && !loadingFrontend && code === 78 && phase === 'done';
    if (code !== 0 && !worldBlockedAfterCleanup) {
        process.exitCode = code;
        return;
    }
    assert.equal(phase, 'done');
    assert(compared);
    assert(!frd || frdObserved || texturesOnly);
    const active = new Map(), reads = new Map();
    for (const entry of operations) {
        const expected = inputs.get(entry.path)?.length ?? optionalCatalog.get(entry.path);
        assert(expected !== undefined, entry.path);
        if (entry.op === 'open') {
            assert(!active.has(entry.fd));
            assert.equal(entry.bytes, expected);
            active.set(entry.fd, entry.path);
        } else {
            assert.equal(active.get(entry.fd), entry.path);
            if (entry.op === 'close') active.delete(entry.fd);
            else {
                if (!reads.has(entry.path)) reads.set(entry.path, []);
                reads.get(entry.path).push(entry);
            }
        }
    }
    assert.equal(active.size, 0);
    for (const [file, data] of inputs) {
        if (texturesOnly && file.endsWith('/tr00.frd')) {
            assert(!reads.has(file));
            continue;
        }
        let covered = 0;
        assert(reads.has(file), file + ' never read');
        for (const entry of reads.get(file).sort((a, b) => a.start - b.start)) {
            assert(entry.start <= covered);
            covered = Math.max(covered, entry.start + entry.bytes);
        }
        assert.equal(covered, data.length, file);
    }
    if (worldBlockedAfterCleanup) {
        diagnosticLog?.('SESSION-CARS-RETURNED: original registration and resource cleanup with full file coverage; world blocked');
        process.exitCode = code;
    } else if (texturesOnly) diagnosticLog?.('CPU-THRASH-TRACK-COMPONENT-PASS: original SHPI consumers and resource teardown');
    else if (frd) diagnosticLog?.('FRD-NATIVE-RETURNED: compare block fields against the offline report');
    else if (collision) diagnosticLog?.('COL-STRUCTURAL-PASS: original load and release, file coverage and bounded references');
    else diagnosticLog?.('SIMHTS-PASS: native load and release, full file coverage and byte equality');
};
