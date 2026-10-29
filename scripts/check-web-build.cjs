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
        if(typeof runtime._nfs_web_visibility_snapshot==='function') {
            const snapshot=JSON.parse(runtime.UTF8ToString(runtime._nfs_web_visibility_snapshot()));
            assert.equal(snapshot.status,'waiting-for-native-view');
            console.log('PASS: visibility download export reports no native view before game main.');
        }
        if(disk.readFileSync(path.join(build,'nfs3hp.html'),'utf8').includes('_nfs_web_arm_wall_capture')) {
            assert.equal(typeof runtime._nfs_web_arm_wall_capture,'function');
            const first=runtime._nfs_web_arm_wall_capture();
            assert.equal(runtime._nfs_web_arm_wall_capture(),first+1);
            console.log('PASS: diagnostic capture requests increment without invoking game main.');
        }
        if(typeof runtime._nfs_web_set_fog_level==='function') {
            assert.equal(typeof runtime._nfs_web_set_fog_level,'function');
            for(const level of [0,1,2,3,4])assert.equal(runtime._nfs_web_set_fog_level(level),1);
            assert.equal(runtime._nfs_web_set_fog_level(5),0);
            assert.equal(runtime._nfs_web_set_fog_level(1),1);
            console.log('PASS: compiled atomic fog-level exports accept five values and reject invalid requests without game main.');
        }
        const fs = runtime.FS;
        const fogMenu=JSON.parse(fs.readFile('/game/web-fog-menu.json',{encoding:'utf8'}));
        assert.deepEqual(fogMenu.labels,['Off','Original','Medium','High','Extreme']);
        assert.equal(fogMenu.firstTextId,1955);
        assert.equal(fogMenu.version,2);
        assert.equal(fogMenu.placement,'advanced-only');
        assert.deepEqual(fogMenu.selectors,{'graphics.mnu':0,'advgrph.mnu':1,'psgraph.mnu':0});
        for(const name of ['graphics.mnu','advgrph.mnu','psgraph.mnu']) {
            const text=fs.readFile('/game/fedata/menus/'+name,{encoding:'utf8'});
            const sections=text.split(/(?=^\[)/m).filter(Boolean).map(chunk=> {
                const lines=chunk.split('\r\n');
                return {kind:lines[0],fields:Object.fromEntries(lines.slice(1).filter(Boolean).map(line=> {
                    const split=line.indexOf('=');assert.ok(split>0);return [line.slice(0,split),line.slice(split+1)];
                }))};
            });
            const fog=sections.filter(s=>s.fields.listname==='fog');
            if(name==='advgrph.mnu') {
                assert.deepEqual(fog.map(s=>s.kind),['[button]','[cascade]']);
                assert.equal(fog[0].fields.buttontype,'arrowtab');assert.equal(fog[1].fields.maxvisitem,'5');
            } else assert.equal(fog.length,0,name+' must not expose Fog');
            if(name==='graphics.mnu') {
                const rows=sections.filter(s=>s.kind==='[button]' && 'ypos' in s.fields).map(s=>s.fields);
                assert.deepEqual(rows.map(f=>Number(f.ypos)),[0,1,2,3,4,5,6,7,8]);
                assert.equal(rows[8].nextmenu,'advgrph');assert.equal(rows[8].buttontype,'tab');
            }
        }
        for(const language of fogMenu.languages) {
            const bytes=fs.readFile('/game/fedata/text/text.'+language);
            const view=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
            assert.equal(view.getUint32(0,true)/4,1960);
            for(let i=0;i<5;i++) {
                const begin=view.getUint32((1955+i)*4,true);let end=begin;while(bytes[end]!==0)++end;
                assert.equal(new TextDecoder().decode(bytes.slice(begin,end)),fogMenu.labels[i]);
            }
        }
        assert.ok(!disk.readFileSync(path.join(build,'nfs3hp.html'),'utf8').includes('id="fog-level"'));
        console.log('PASS: packaged menus have zero main/pause Fog controls and one five-level Advanced selector; original main row/link order, six language tables, external selector absent. Visual layout remains a manual check.');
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
