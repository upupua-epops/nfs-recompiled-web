'use strict';

const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');

// Project only the files selected by the HOST bootstrap into its private FS.
// File data stays in the OS page cache and reads copy just the requested bytes.
module.exports = function roomAssets(FS) {
    const assets = new Map();
    const hashBuffer = Buffer.allocUnsafe(256 * 1024);
    const wasi = { io: 29, noEntry: 44, permission: 2, readOnly: 69 };
    const toGuestError = error => new FS.ErrnoError(error.code === 'ENOENT' ? wasi.noEntry :
        error.code === 'EACCES' || error.code === 'EPERM' ? wasi.permission : wasi.io);

    function openAsset(asset) {
        const fd = fs.openSync(asset.source, fs.constants.O_RDONLY | fs.constants.O_NOFOLLOW);
        try {
            const current = fs.fstatSync(fd, { bigint: true });
            if (!current.isFile() || current.dev !== asset.stat.dev || current.ino !== asset.stat.ino ||
                current.size !== asset.stat.size || current.mtimeNs !== asset.stat.mtimeNs ||
                current.ctimeNs !== asset.stat.ctimeNs)
                throw Error('Dedicated HOST asset changed: ' + asset.source);
            return fd;
        } catch (error) {
            fs.closeSync(fd);
            throw error;
        }
    }

    function stage(guest, source) {
        assert(!assets.has(guest), 'Duplicate dedicated HOST asset: ' + guest);
        const stat = fs.lstatSync(source, { bigint: true });
        assert(stat.isFile(), 'Expected a regular dedicated HOST asset: ' + source);
        const size = Number(stat.size);
        assert(Number.isSafeInteger(size));
        const asset = { source, stat, size };
        FS.mkdirTree(path.posix.dirname(guest));
        const node = FS.create(guest, 0o444);
        node.usedBytes = size;
        const { setattr } = node.node_ops;
        node.node_ops = {
            ...node.node_ops,
            setattr(file, attr) {
                if (attr.size !== undefined) throw new FS.ErrnoError(wasi.readOnly);
                setattr(file, attr);
            },
        };
        node.stream_ops = {
            llseek: node.stream_ops.llseek,
            open(stream) {
                if ((stream.flags & 3) !== 0) throw new FS.ErrnoError(wasi.readOnly);
                try {
                    stream.roomAsset = { fd: openAsset(asset), references: 1 };
                } catch (error) {
                    throw toGuestError(error);
                }
            },
            dup(stream) {
                stream.roomAsset.references += 1;
            },
            close(stream) {
                const handle = stream.roomAsset;
                if (--handle.references === 0) fs.closeSync(handle.fd);
            },
            read(stream, buffer, offset, length, position) {
                const count = Math.min(length, size - position);
                if (count <= 0) return 0;
                try {
                    return fs.readSync(stream.roomAsset.fd, buffer, offset, count, position);
                } catch (error) {
                    throw toGuestError(error);
                }
            },
        };
        assets.set(guest, asset);
        return size;
    }

    function sha256(guest) {
        const hash = createHash('sha256');
        const asset = assets.get(guest);
        if (!asset) return hash.update(FS.readFile(guest)).digest('hex');
        const fd = openAsset(asset);
        try {
            for (let position = 0; position < asset.size;) {
                const count = fs.readSync(fd, hashBuffer, 0, Math.min(hashBuffer.length, asset.size - position), position);
                assert(count > 0, 'Truncated dedicated HOST asset: ' + asset.source);
                hash.update(hashBuffer.subarray(0, count));
                position += count;
            }
            return hash.digest('hex');
        } finally {
            fs.closeSync(fd);
        }
    }

    function stageTrackPlan(directory, catalogue, plan) {
        const verified = new Set();
        for (const round of plan.rounds) {
            if (round.row < 9) continue;
            const index = round.row - 9;
            const track = catalogue.addons[index];
            assert(track && track.id === round.id && track.revision === round.revision &&
                track.engineProfile === round.profile, 'HOST track differs from agreed race');
            for (const [name, resource] of Object.entries(track.files)) {
                assert(/^[a-z0-9][a-z0-9_]{0,23}\.[a-z0-9]{1,3}$/.test(name) &&
                    /^[0-9a-f]{64}$/.test(resource.sha256), 'Invalid HOST track path');
                const guest = '/nfs3-custom-tracks/' + index + '/' + name;
                const source = path.join(directory, 'objects', resource.sha256);
                if (!assets.has(guest)) assert.equal(stage(guest, source), resource.size, name);
                if (!verified.has(resource.sha256)) {
                    assert.equal(sha256(guest), resource.sha256, name);
                    verified.add(resource.sha256);
                }
            }
        }
    }

    function stageOriginalTrack(data, track) {
        assert(/^trk00[0-8]$/.test(track.id), 'Invalid original circuit ID');
        for (const [name, resource] of Object.entries(track.files)) {
            assert(/^[a-z0-9][a-z0-9_]{0,23}\.[a-z0-9]{1,3}$/.test(name) &&
                /^[0-9a-f]{64}$/.test(resource.sha256), 'Invalid original HOST track path');
            const relative = path.join('gamedata/tracks', track.id, name);
            const guest = '/game/' + relative;
            // The native bootstrap already places Hometown's simhts.dat in
            // MEMFS. Reuse it only if it matches the published track revision.
            if (!FS.analyzePath(guest).exists) {
                const stock = path.join(data, '../track-stock', relative);
                const source = fs.existsSync(stock) ? stock : path.join(data, relative);
                stage(guest, source);
            }
            assert.equal(FS.stat(guest).size, resource.size, name);
            assert.equal(sha256(guest), resource.sha256, name);
        }
        return Buffer.from(FS.readFile('/game/gamedata/tracks/' + track.id + '/sky.fsh'));
    }

    return { stage, sha256, stageTrackPlan, stageOriginalTrack };
};
