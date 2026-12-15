'use strict';

const {createHash} = require('node:crypto');
const fs = require('node:fs/promises');
const path = require('node:path');
const {brotliCompress, gzip, constants} = require('node:zlib');
const {promisify} = require('node:util');
const {contentDefinedLengths} = require('./startup-boundaries.cjs');

const brotli = promisify(brotliCompress);
const deflate = promisify(gzip);
const chunkSize = 8 * 1024 * 1024;
const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
const types = ['nfs3hp.html', 'nfs3hp.js', 'nfs3hp.wasm', 'voice.js', 'livekit-client.umd.js'];

async function prepare(directory) {
  const manifestPath = path.join(directory, 'build-info.json');
  const info = JSON.parse(await fs.readFile(manifestPath, 'utf8'));
  const sidecars = path.join(directory, 'transfer');
  await fs.mkdir(sidecars);
  const representations = {};
  async function variants(bytes, hash, compareBrotli = false) {
    if (Object.hasOwn(representations, hash)) return;
    const [br, gz] = await Promise.all([
      brotli(bytes, {params: {[constants.BROTLI_PARAM_QUALITY]: 4}}),
      deflate(bytes, {level: 6}),
    ]);
    const stronger = compareBrotli ? await brotli(bytes,{params:{[constants.BROTLI_PARAM_QUALITY]:5}}) : br;
    const selectedBrotli = stronger.length < br.length ? stronger : br;
    const coded = {};
    for (const [encoding, data] of [['br', selectedBrotli], ['gzip', gz]]) {
      if (data.length >= bytes.length) continue;
      await fs.writeFile(path.join(sidecars, hash + '.' + encoding), data);
      coded[encoding] = {size: data.length, sha256: sha256(data)};
    }
    representations[hash] = coded;
  }
  for (const name of types) {
    if (!info.artifacts[name]) continue;
    const bytes = await fs.readFile(path.join(directory, name));
    const record = info.artifacts[name];
    if (bytes.length !== record.size || sha256(bytes) !== record.sha256)
      throw new Error('Startup artifact mismatch: ' + name);
    await variants(bytes, record.sha256);
  }
  const chunks = [];
  const data = await fs.open(path.join(directory, 'nfs3hp.data'));
  try {
    const size = info.artifacts['nfs3hp.data'].size;
    const digest = createHash('sha256');
    const lengths = await contentDefinedLengths(path.join(directory, 'nfs3hp.data'));
    if (!lengths.every(n=>Number.isSafeInteger(n)&&n>0&&n<=chunkSize) ||
        lengths.reduce((sum,n)=>sum+n,0)!==size) throw Error('Invalid CDC sizes');
    let offset=0;
    for (const length of lengths) {
      const bytes = Buffer.alloc(length);
      let filled = 0;
      while (filled < bytes.length) {
        const {bytesRead} = await data.read(bytes, filled, bytes.length - filled, offset + filled);
        if (!bytesRead) throw new Error('Incomplete startup data');
        filled += bytesRead;
      }
      const hash = sha256(bytes);
      digest.update(bytes);
      await variants(bytes, hash, true);
      chunks.push({size: bytes.length, sha256: hash});
      offset+=length;
    }
    if ((await data.stat()).size !== size || digest.digest('hex') !== info.artifacts['nfs3hp.data'].sha256)
      throw new Error('Startup data hash mismatch');
  } finally {
    await data.close();
  }
  info.transfer = {version: 1, chunks, representations};
  await fs.writeFile(manifestPath, JSON.stringify(info, null, 2) + '\n');
}

if (require.main === module) {
  prepare(process.argv[2]).catch(error => {console.error(error); process.exitCode = 1;});
}
