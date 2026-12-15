'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const http = require('node:http');
const os = require('node:os');
const path = require('node:path');
const { once } = require('node:events');
const { test } = require('node:test');
const musicRoutes = require('../experiments/netipx1/voice/music-routes.cjs');

function tagged(title, artist) {
  const frame = (id, text) => {
    const value = Buffer.concat([Buffer.from([3]), Buffer.from(text)]);
    const header = Buffer.alloc(10);
    header.write(id);
    header[7] = value.length;
    return Buffer.concat([header, value]);
  };
  const tag = Buffer.concat([frame('TIT2', title), frame('TPE1', artist)]);
  return Buffer.concat([Buffer.from([73,68,51,4,0,0,0,0,0,tag.length]), tag, Buffer.alloc(256, 42)]);
}

test('music discovery stays fresh and streams only an identified file and version', async t => {
  const work = await fs.mkdtemp(path.join(await fs.realpath(os.tmpdir()), 'nfs-music-'));
  const root = path.join(work, 'music');
  await fs.mkdir(path.join(root, 'menu'), {recursive:true});
  await fs.mkdir(path.join(root, 'race'));
  const handler = musicRoutes(root);
  const server = http.createServer((req,res) => {
    if (!handler(req, res)) res.writeHead(404).end();
  });
  server.listen(0, '127.0.0.1');
  await once(server, 'listening');
  t.after(async () => {
    server.closeAllConnections();
    await new Promise(resolve => server.close(resolve));
    await fs.rm(work, {recursive:true});
  });
  const origin = 'http://127.0.0.1:' + server.address().port;
  const get = (route, init) => fetch(origin + '/custom-music/' + route, init);
  const discover = async () => (await get('catalog')).json();
  assert.deepEqual(await discover(), {menu:[],race:[]});

  const menu = path.join(root, 'menu', 'Disk.MP3');
  const race = path.join(root, 'race', 'Plain track.mp3');
  const initial = tagged('Décollage', 'Fixture Composer');
  await fs.writeFile(menu, initial);
  await fs.writeFile(race, Buffer.alloc(320, 7));
  await fs.writeFile(path.join(root, 'race', 'notes.txt'), 'ignored');
  await fs.symlink(menu, path.join(root, 'race', 'symlink.mp3'));
  const catalog = await discover();
  assert.equal(catalog.menu.length, 1);
  assert.equal(catalog.race.length, 1);
  const track = catalog.menu[0];
  assert.equal(track.title, 'Décollage');
  assert.equal(track.artist, 'Fixture Composer');
  assert.equal(catalog.race[0].title, 'Plain track');

  const url = 'menu/' + track.id + '/' + track.version;
  const head = await get(url, {method:'HEAD'});
  assert.equal(head.status, 200);
  assert.equal(head.headers.get('content-length'), String(initial.length));
  assert.equal(head.headers.get('cache-control'), 'private, max-age=86400, immutable');
  assert.equal((await get('catalog')).headers.get('cache-control'), 'no-store');
  const unchanged = await get(url, {headers:{'If-None-Match':head.headers.get('etag')}});
  assert.equal(unchanged.status, 304);
  assert.equal(head.headers.get('content-type'), 'audio/mpeg');
  assert.equal(await head.text(), '');
  const span = await get(url, {headers:{Range:'bytes=3-11'}});
  assert.equal(span.status, 206);
  assert.equal(span.headers.get('content-range'), 'bytes 3-11/' + initial.length);
  assert.deepEqual(Buffer.from(await span.arrayBuffer()), initial.subarray(3, 12));
  const stale = await get(url, {headers:{Range:'bytes=3-11', 'If-Range':'"different"'}});
  assert.equal(stale.status,200);
  assert.deepEqual(Buffer.from(await stale.arrayBuffer()),initial);
  const unsatisfiable = await get(url, {headers:{Range:'bytes=99999-'}});
  assert.equal(unsatisfiable.status, 416);
  assert.equal((await get(url, {method:'POST'})).status, 405);

  await fs.rename(race, path.join(work, 'outside.mp3'));
  await fs.symlink(path.join(work, 'outside.mp3'), race);
  assert.deepEqual((await discover()).race, []);
  await fs.writeFile(menu + '.new', tagged('New edition', 'Fixture Composer'));
  await fs.rename(menu + '.new', menu);
  const replacement = (await discover()).menu[0];
  assert.equal(replacement.id, track.id);
  assert.notEqual(replacement.version, track.version);
  assert.equal(replacement.title, 'New edition');
  assert.equal((await get(url)).status, 404);
  await fs.unlink(menu);
  assert.deepEqual(await discover(), {menu:[],race:[]});
});
