'use strict';

const assert = require('node:assert/strict');
const {createHash} = require('node:crypto');
const fs = require('node:fs/promises');
const http = require('node:http');
const os = require('node:os');
const path = require('node:path');
const {test} = require('node:test');
const {brotliCompressSync} = require('node:zlib');
const {createStartupRoutes} = require('../experiments/netipx1/voice/startup-routes.cjs');

const hash = bytes => createHash('sha256').update(bytes).digest('hex');

test('content-addressed startup segments verify and cache independently of the game build', async t => {
  const directory = await fs.mkdtemp(path.join(os.tmpdir(), 'nfs-startup-'));
  t.after(() => fs.rm(directory, {recursive:true, force:true}));
  const first = Buffer.from('first'.repeat(200));
  const second = Buffer.from('second'.repeat(200));
  const br = brotliCompressSync(second);
  const data = Buffer.concat([first, second]);
  const asset = bytes => ({size: bytes.length, sha256: hash(bytes)});
  const info = {id:'test-build',artifacts:{'nfs3hp.data':asset(data)},transfer:{
    version:1,chunks:[asset(first),asset(second)],representations:{[hash(second)]:{br:asset(br)}},
  }};
  await fs.writeFile(path.join(directory,'nfs3hp.data'), data);
  await fs.mkdir(path.join(directory,'transfer'));
  await fs.writeFile(path.join(directory,'transfer',hash(second)+'.br'),br);
  const serve = createStartupRoutes(directory,info,{});
  const server = http.createServer((req,res) => {
    if (!serve(req,res,req.url.split('?')[0])) res.writeHead(404).end();
  });
  await new Promise(resolve => server.listen(0,'127.0.0.1',resolve));
  t.after(async () => {
    server.closeAllConnections();
    await new Promise(resolve => server.close(resolve));
  });
  const url = 'http://127.0.0.1:'+server.address().port+'/nfs-assets/'+hash(second);

  const coded = await fetch(url,{headers:{'Accept-Encoding':'br,gzip'}});
  assert.equal(coded.headers.get('Content-Encoding'),'br');
  assert.equal(coded.headers.get('Content-Length'),String(br.length));
  assert.equal(coded.headers.get('Vary'),'Accept-Encoding');
  assert.match(coded.headers.get('Cache-Control'),/immutable/);
  assert.deepEqual(Buffer.from(await coded.arrayBuffer()),second);

  const identity = await fetch(url,{headers:{'Accept-Encoding':'identity'}});
  assert.equal(identity.headers.get('ETag'),'"'+hash(second)+'"');
  assert.equal(identity.headers.get('Content-Encoding'),null);
  assert.deepEqual(Buffer.from(await identity.arrayBuffer()),second);

  const hit = await fetch(url,{headers:{'Accept-Encoding':'br','If-None-Match':coded.headers.get('ETag')}});
  assert.equal(hit.status,304);
  const refused = await fetch(url,{headers:{'Accept-Encoding':'br;q=0,identity;q=0'}});
  assert.equal(refused.status,406);
  const missing = await fetch(url.replace(hash(second),hash(data)));
  assert.equal(missing.status,404);
  assert.equal(missing.headers.get('Cache-Control'),'no-store');
});
