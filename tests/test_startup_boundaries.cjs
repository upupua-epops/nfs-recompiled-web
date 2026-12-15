'use strict';

const assert = require('node:assert/strict');
const {createCipheriv, createHash} = require('node:crypto');
const fs = require('node:fs/promises');
const os = require('node:os');
const path = require('node:path');
const {test} = require('node:test');
const {contentDefinedLengths} = require('../scripts/startup-boundaries.cjs');

const MiB = 1024 * 1024;

function hashes(bytes, lengths) {
  let offset = 0;
  const result = lengths.map(length => {
    assert(length > 0 && length <= 8 * MiB);
    const end = offset + length;
    const digest = createHash('sha256').update(bytes.subarray(offset, end)).digest('hex');
    offset = end;
    return digest;
  });
  assert.equal(offset, bytes.length);
  return result;
}

test('startup boundaries resynchronize after an insertion that changes every subsequent file offset', async t => {
  const directory = await fs.mkdtemp(path.join(os.tmpdir(), 'nfs-cdc-'));
  t.after(() => fs.rm(directory, {recursive:true, force:true}));

  const cipher = createCipheriv('aes-128-ctr', Buffer.alloc(16, 41), Buffer.alloc(16, 68));
  const initial = cipher.update(Buffer.alloc(32 * MiB));
  const edit = 7 * MiB + 413;
  const changed = Buffer.concat([initial.subarray(0, edit), Buffer.alloc(3168, 255), initial.subarray(edit)]);
  const initialFile = path.join(directory, 'original');
  const changedFile = path.join(directory, 'updated');
  await fs.writeFile(initialFile, initial);
  await fs.writeFile(changedFile, changed);

  const initialLengths = await contentDefinedLengths(initialFile);
  const changedLengths = await contentDefinedLengths(changedFile);
  assert.deepEqual(await contentDefinedLengths(initialFile), initialLengths);
  const oldHashes = new Set(hashes(initial, initialLengths));
  const changedHashes = hashes(changed, changedLengths);
  const shared = changedHashes.filter(digest => oldHashes.has(digest));
  assert(shared.length >= 3, 'unchanged data beyond the insertion must recover its original hashes');
});
