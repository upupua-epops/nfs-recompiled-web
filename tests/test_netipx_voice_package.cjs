'use strict';

const assert = require('node:assert/strict');
const { spawnSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { test } = require('node:test');

const voice = 'experiments/netipx1/voice/';
const contract = require('../' + voice + 'room-package-files.json');

test('a release inventory cannot omit files required to create a room', t => {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'nfs-voice-package-'));
  t.after(() => fs.rmSync(root, { recursive: true }));
  const menu = 'assets/game/fedata/menus/connect.mnu';
  const browser = 'experiments/netipx1/browser.js';
  const entry = 'build/ipx17b-host-release/simhts_probe.wasm';
  const revision = '1'.repeat(40);
  const files = {};
  function write(name, value = 'fixture') {
    const file = path.join(root, name);
    fs.mkdirSync(path.dirname(file), { recursive: true });
    fs.writeFileSync(file, value);
    files[name] = createHash('sha256').update(value).digest('hex');
  }
  for (const name of [...contract.sources, ...contract.runtime, menu]) write(name);
  for (const name of ['service.cjs', 'room-package-files.json', 'voice.cjs',
    'voice-routing.cjs', 'voice-proximity.cjs', 'lan-voice.cjs', 'bounded-log.cjs', 'music-routes.cjs']) {
    const destination = name === 'service.cjs' ? name : voice + name;
    write(destination, fs.readFileSync(path.join(__dirname, '..', voice, name)));
  }
  const browserArtifact = 'main/voice.js';
  write(browserArtifact);
  write('main/build-info.json', JSON.stringify({
    revision, unified: true, artifacts: {'voice.js': {sha256: files[browserArtifact]}},
  }));
  write('settings.json', JSON.stringify({
    mainPort: 8001, roomsPort: 8074, livekitHttpPort: 7920, livekitUdpPort: 7922, voiceStartupMs: 12000,
  }));
  write('assets/game/asset-manifest.json', JSON.stringify([{ path: 'fedata/menus/connect.mnu' }]));
  const platform = process.platform === 'darwin' ? 'macos' : process.platform;
  function verify() {
    fs.writeFileSync(path.join(root, 'release.json'), JSON.stringify({
      target: platform + '-' + process.arch, revision, files,
    }));
    return spawnSync(process.execPath, [path.join(root, 'service.cjs'), 'verify'], { encoding: 'utf8' });
  }
  const intact = verify();
  assert.equal(intact.status, 0, intact.stderr);
  for (const name of [browser, entry, menu, browserArtifact]) {
    const file = path.join(root, name);
    const value = fs.readFileSync(file);
    fs.unlinkSync(file);
    delete files[name];
    const incomplete = verify();
    assert.equal(incomplete.status, 1);
    assert(incomplete.stderr.includes('Missing room package file: ' + name), incomplete.stderr);
    write(name, value);
  }
});
