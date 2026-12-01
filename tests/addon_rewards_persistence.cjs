// Exercise the real career storage adapter with an isolated IDBFS double.
const assert = require('node:assert/strict');
const {backend, session, config} = require('./storage_fixture.cjs');

const root = '/nfs3-storage-test-addon-career-fixture';
const profilePath = '/game/fedata/save/addon-career.txt';
const configPath = '/game/fedata/config/config.dat';
const earnedProfile = 'NFS3-CAREER-1\n0 0 0\nU a003\nU a026\nF 2 0 0 0 7\nK 2 0 0 0 1\n';
const decode = bytes => new TextDecoder().decode(bytes);

async function main() {
  const shared = backend();
  let current = session(shared, root);
  assert.equal(await current.storage.initialize(), true);
  const nativeConfig = config(17);
  current.FS.writeFile(configPath, nativeConfig);
  current.storage.fileClosed(configPath);
  assert.equal(await current.storage.flush(), true);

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
  console.log('PASS isolated career save/reopen, malformed fixture rejection and native config bytes');
}

main().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
