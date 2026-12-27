'use strict';

const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const roomAssets = require('../experiments/netipx1/server-1b/room-assets.cjs');

assert.equal(process.argv.length, 3, 'Pass the generated dedicated HOST JS path.');
const runtime = require(path.resolve(process.argv[2]));
runtime.noInitialRun = true;
runtime.onRuntimeInitialized = () => {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'nfs-room-assets-'));
    try {
        const original = Buffer.from('EA asset contents');
        const file = path.join(dir, 'asset');
        const link = path.join(dir, 'link');
        fs.writeFileSync(file, original);
        fs.symlinkSync(file, link);

        const { FS } = runtime;
        const assets = roomAssets(FS);
        const guest = '/game/assets/one.viv';
        assert.equal(assets.stage(guest, file), original.length);
        assert.throws(() => assets.stage('/game/assets/link', link), /regular/);
        assert.equal(FS.stat(guest).size, original.length);
        assert.equal(FS.stat(guest).mode & 0o777, 0o444);
        assert.deepEqual(FS.readdir('/game/assets').sort(), ['.', '..', 'one.viv']);
        assert.equal(assets.sha256(guest), createHash('sha256').update(original).digest('hex'));
        assert.deepEqual(Buffer.from(FS.readFile(guest)), original);
        assert.throws(() => FS.writeFile(guest, new Uint8Array([1])));
        assert.equal(FS.stat(guest).size, original.length);

        const stream = FS.open(guest, 'r');
        const duplicate = FS.dupStream(stream);
        const independent = FS.open(guest, 'r');
        const dest = new Uint8Array(new SharedArrayBuffer(32), 8, 16);
        const count = FS.read(stream, dest, 2, 3);
        assert.equal(count, 3);
        assert.equal(duplicate.position, 3);
        assert.equal(independent.position, 0);
        assert.deepEqual(Buffer.from(dest.subarray(2, 5)), original.subarray(0, 3));
        FS.close(stream);
        assert.equal(FS.llseek(duplicate, -2, 2), original.length - 2);
        assert.equal(FS.read(duplicate, dest, 0, dest.length), 2);
        assert.deepEqual(Buffer.from(dest.subarray(0, 2)), original.subarray(-2));
        assert.equal(FS.read(duplicate, dest, 0, dest.length), 0);
        FS.close(independent);
        FS.close(duplicate);

        const hometown = 'gamedata/tracks/trk000';
        const trackDir = '/game/' + hometown;
        const simulation = Buffer.from('EA bootstrap simulation data');
        const sky = Buffer.from('EA sky data');
        FS.mkdirTree(trackDir);
        FS.writeFile(trackDir + '/simhts.dat', simulation, {mode: 0o444});
        fs.mkdirSync(path.join(dir, hometown), {recursive: true});
        fs.writeFileSync(path.join(dir, hometown, 'sky.fsh'), sky);
        const metadata = data => ({size: data.length, sha256: createHash('sha256').update(data).digest('hex')});
        const track = {id: 'trk000', files: {'simhts.dat': metadata(simulation), 'sky.fsh': metadata(sky)}};
        assert.deepEqual(assets.stageOriginalTrack(dir, track), sky);
        assert.deepEqual(assets.stageOriginalTrack(dir, track), sky);
        assert.throws(() => assets.stageOriginalTrack(dir, {
            ...track, files: {...track.files, 'simhts.dat': {...metadata(simulation), sha256: '0'.repeat(64)}},
        }), /simhts\.dat/);

        fs.writeFileSync(file, Buffer.from('replaced contents'));
        assert.throws(() => FS.open(guest, 'r'));
        assert.throws(() => assets.sha256(guest), /changed/);
        console.log('Dedicated HOST assets: PASS');
        process.exitCode = 0;
    } finally {
        fs.rmSync(dir, { recursive: true });
    }
    process.exit(0);
};
