// Check the generated runtime and asset package without invoking game main().
// Uses only Node built-ins; it does not replace browser interaction testing.
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const path = require('node:path');
const disk = require('node:fs');

const build = path.resolve(process.argv[2] || path.join(__dirname, '../build/web-modern-debug'));
const metadata = JSON.parse(disk.readFileSync(path.join(build, 'build-info.json'), 'utf8'));
assert.equal(metadata.configuration.variant, 'modern', 'Only Modern is an active build target');
const layout = JSON.parse(disk.readFileSync(path.join(__dirname, 'modern-layout.json'), 'utf8'));
process.chdir(build); // Emscripten's Node package loader resolves .data from cwd.
const timer = setTimeout(() => {
    console.error('Runtime initialization timed out');
    process.exit(1);
}, 45000);
const runtime = require(path.join(build, 'nfs3hp.js'));
runtime.onRuntimeInitialized = () => {
    try {
        const expectedBuild = disk.readFileSync(path.join(build, 'web-build-id.txt'), 'utf8').trim();
        assert.equal(runtime.UTF8ToString(runtime._nfs_web_build_id()), expectedBuild);
        const fs = runtime.FS;
        const layer = JSON.parse(fs.readFile('/game/modern-layer.json', {encoding: 'utf8'}));
        assert.equal(layer.variant, 'modern');
        assert.deepEqual(layer.translationInputs, layout.binaries);
        for (const [binary, filename] of Object.entries({
            'nfs3.exe': 'nfs3.exe', 'eacsnd.dll': 'eacsnd.dll',
            'softtria.dll': 'drivers/softtri/softtria.dll',
            'voodoo2a.dll': 'drivers/webglide2/voodoo2a.dll'
        })) {
            const bytes = fs.readFile('/game/' + filename);
            assert.equal(bytes.length, layout.binaries[binary].size, filename);
            assert.equal(crypto.createHash('sha256').update(bytes).digest('hex'), layout.binaries[binary].sha256, filename);
        }
        const lines = fs.readFile('/game/install.win', {encoding: 'utf8'}).trim().split(/\r?\n/);
        assert.equal(lines.length, 27);
        assert.deepEqual(lines.slice(0, 2), ['english', 'local']);
        // Slots consumed by the translated game, including its second text root.
        for (const [slot, root, filename] of [
            [17, '.\\fedata\\text\\', 'text.eng'],
            [19, '.\\fedata\\stats\\', 'records.dat'],
            [20, '.\\fedata\\config\\', 'platcfg.dat'],
            [25, '.\\fedata\\movies\\', 'titleav.mad']
        ]) {
            assert.equal(lines[slot], root, 'install.win slot ' + slot);
            assert.ok(fs.stat('/game/' + root.replaceAll('\\', '/') + filename).size > 0);
        }
        const manifest = JSON.parse(fs.readFile('/game/asset-manifest.json', {encoding: 'utf8'}));
        assert.ok(manifest.length > 0);
        let bytes = 0;
        for (const asset of manifest) {
            const data = fs.readFile('/game/' + asset.path);
            assert.equal(data.byteLength, asset.size, asset.path);
            assert.equal(crypto.createHash('sha256').update(data).digest('hex'), asset.sha256, asset.path);
            bytes += data.byteLength;
        }
        for (const directory of ['save', 'speeds', 'stats/prh'])
            fs.mkdirTree('/game/fedata/' + directory);
        const probe = '/game/fedata/save/browser-write-check.tmp';
        fs.writeFile(probe, 'write check');
        assert.equal(fs.readFile(probe, {encoding: 'utf8'}), 'write check');
        fs.unlink(probe);
        console.log(`PASS: build ${expectedBuild}, WASM runtime, pthread pool, ${manifest.length} assets (${bytes} bytes), configuration and writable MEMFS.`);
        console.log('Game main was not invoked. Browser graphics, audio, input and a completed race remain unvalidated.');
        clearTimeout(timer);
        process.exit(0);
    } catch (error) {
        console.error(error);
        process.exit(1);
    }
};
