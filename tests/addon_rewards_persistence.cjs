// Exercise the real rewards UI and storage adapter with isolated DOM and IDBFS doubles.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const {backend, session, config} = require('./storage_fixture.cjs');

const root = '/nfs3-storage-test-addon-career-fixture';
const profilePath = '/game/fedata/save/addon-career.txt';
const configPath = '/game/fedata/config/config.dat';
const viewPath = '/nfs3-addon-rewards-view.tsv';
const metadataPath = '/game/vehicle-addons.json';
const earnedProfile = 'NFS3-CAREER-1\n0 0 0\nU a003\nU a026\nF 2 0 0 0 7\nK 2 0 0 0 1\n';
const decode = bytes => new TextDecoder().decode(bytes);

function node() {
  return {
    value: '', textContent: '', children: [], events: {}, open: false,
    append(...items) { this.children.push(...items); },
    replaceChildren(...items) { this.children = items; },
    addEventListener(event, listener) { this.events[event] = listener; },
    showModal() { this.open = true; },
    close() { this.open = false; },
  };
}

function rewardView(FS) {
  const elements = new Map();
  const document = {
    getElementById(id) {
      if (!elements.has(id)) elements.set(id, node());
      return elements.get(id);
    },
    createElement: node,
  };
  let refresh;
  let online = false;
  const window = {setInterval(callback) { refresh = callback; }};
  const Module = {
    FS: {analyzePath: FS.analyzePath, readFile: path => decode(FS.readFile(path))},
    _nfs_touch_online: () => online,
  };
  const code = fs.readFileSync('web/addon-rewards.js', 'utf8');
  const context = vm.createContext({window, document, Module});
  vm.runInContext(code + '\nbindNfsAddonRewards(window, document, Module, () => true);', context);
  const get = id => document.getElementById('addon-' + id);
  const update = (unlocked, currentAward) => {
    const header = currentAward ? '2\t1\t1\n+\ta003\n+\ta026\n' : '1\t0\t1\n';
    const rows = ['a003', 'a026'].map(id =>
      `@\t${id}\t${+unlocked}\t2\nK\t4\t511\t3\t15\t0\t1\t${+unlocked}\n`);
    FS.writeFile(viewPath, header + rows.join(''));
    get('reward-car').value = 'a003';
    refresh();
    return get('reward-details').children[1].children[0].textContent;
  };
  FS.writeFile(metadataPath, JSON.stringify({newCars: {
    a003: {name:'Toyota Supra RZ', class:2, police:false},
    a026: {name:'Ford Falcon GT', class:2, police:false},
  }}));
  return {get, update, enterIpx() { online = true; refresh(); }};
}

async function main() {
  const shared = backend();
  let current = session(shared, root);
  assert.equal(await current.storage.initialize(), true);
  const nativeConfig = config(17);
  current.FS.writeFile(configPath, nativeConfig);
  current.storage.fileClosed(configPath);
  assert.equal(await current.storage.flush(), true);

  const rewards = rewardView(current.FS);
  assert.equal(rewards.update(false, false), 'Advance in Knockout · 0/1');
  assert.equal(rewards.update(true, true), 'Advance in Knockout · 1/1');
  assert.equal(rewards.get('reward-notice').textContent, 'Unlocked: Toyota Supra RZ, Ford Falcon GT');

  current.FS.writeFile(profilePath, earnedProfile);
  current.storage.fileClosed(profilePath);
  assert.equal(current.storage.info().hasUnconfirmedChanges, true);
  assert.equal(await current.storage.flush(), true);
  assert.deepEqual(Array.from(current.storage.info().lastSavedPaths), ['fedata/save/addon-career.txt']);
  await current.storage.dispose();

  current = session(shared, root);
  assert.equal(await current.storage.initialize(), true);
  assert.equal(decode(current.FS.readFile(profilePath)), earnedProfile);
  assert.deepEqual(current.FS.readFile(configPath), nativeConfig);
  const reopened = rewardView(current.FS);
  assert.equal(reopened.update(true, false), 'Advance in Knockout · 1/1');
  assert.equal(reopened.get('reward-notice').textContent, '');
  reopened.enterIpx();
  assert.equal(reopened.get('rewards').hidden, true);

  current.FS.writeFile(profilePath, earnedProfile + 'U a003\n');
  current.storage.fileClosed(profilePath);
  assert.equal(await current.storage.flush(), false);
  assert.equal(current.storage.info().state, 'save-error');
  await current.storage.dispose();
  current = session(shared, root);
  assert.equal(await current.storage.initialize(), true);
  assert.equal(decode(current.FS.readFile(profilePath)), earnedProfile);
  assert.deepEqual(current.FS.readFile(configPath), nativeConfig);
  await current.storage.dispose();
  console.log('PASS addon rewards notice, progress, isolated save/reopen, malformed fixture rejection and native config bytes');
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
