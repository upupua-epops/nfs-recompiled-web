'use strict';
const { test } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { boundedLog, pruneLogs } = require('../experiments/netipx1/voice/bounded-log.cjs');

test('lazy logging, byte cap and pruning within the owned log directory', t => {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'nfs-bounded-log-'));
  t.after(() => fs.rmSync(root, { recursive: true }));
  const file = path.join(root, 'critical.log');
  const write = boundedLog(file, 5);
  write('');
  assert(!fs.existsSync(file));
  write('abc');
  write('def');
  write('ghi');
  assert.equal(fs.readFileSync(file, 'utf8'), 'abcde');
  for (const name of ['session-old', 'session-middle', 'session-current']) {
    fs.mkdirSync(path.join(root, name));
  }
  fs.symlinkSync(file, path.join(root, 'session-link'));
  pruneLogs(root, /^session-/, 2);
  assert.equal(fs.readdirSync(root, { withFileTypes: true }).filter(entry => entry.isDirectory()).length, 2);
  assert.equal(fs.readFileSync(file, 'utf8'), 'abcde');
  assert(fs.lstatSync(path.join(root, 'session-link')).isSymbolicLink());
});

test('packaged 17-endpoint policy accepts configured ports without changing experiment policy', () => {
  const { createRelay } = require('../experiments/net1/relay.cjs');
  const base = {port:8118,experimental:true,ipxSession:'ipx17b',maxEndpoints:17};
  assert.throws(() => createRelay(base), /isolated test endpoint/);
  assert.doesNotThrow(() => createRelay({...base,packaged:true}));
  assert.throws(() => createRelay({...base,packaged:true,maxEndpoints:11}), /17-endpoint/);
});
