'use strict';

const { constants } = require('node:fs');
const { lstat, open, readdir, realpath } = require('node:fs/promises');
const { createHash } = require('node:crypto');
const { pipeline } = require('node:stream/promises');
const path = require('node:path');

const categories = ['menu', 'race'];
const prefix = '/custom-music/';
const textLimit = 240;
const digest = data => createHash('sha256').update(data).digest('hex').slice(0, 32);
const identity = stat => [stat.dev, stat.ino, stat.size, stat.mtimeNs, stat.ctimeNs].join(':');
const headers = {'Cache-Control': 'no-store', 'Cross-Origin-Resource-Policy': 'same-origin',
  'X-Content-Type-Options': 'nosniff'};

function syncSafe(bytes) {
  if (bytes.length !== 4 || bytes.some(b => b & 128)) return -1;
  return bytes.reduce((value, byte) => value * 128 + byte, 0);
}

function clean(value) {
  return [...value.replace(/[\p{Cc}\p{Cf}\p{Zl}\p{Zp}]+/gu, ' ').trim()].slice(0, textLimit).join('');
}

function decodeText(data) {
  const encoding = data[0];
  const bytes = data.subarray(1);
  if (encoding === 0) return clean(new TextDecoder('windows-1252').decode(bytes));
  if (encoding === 3) return clean(new TextDecoder('utf-8').decode(bytes));
  if (encoding === 2) return clean(new TextDecoder('utf-16be').decode(bytes));
  if (encoding === 1 && bytes.length >= 2) {
    if (bytes[0] === 255 && bytes[1] === 254)
      return clean(new TextDecoder('utf-16le').decode(bytes.subarray(2)));
    if (bytes[0] === 254 && bytes[1] === 255)
      return clean(new TextDecoder('utf-16be').decode(bytes.subarray(2)));
  }
  return '';
}

function deUnsync(data) {
  const bytes = Buffer.allocUnsafe(data.length);
  let length = 0;
  for (let i = 0; i < data.length; i++) {
    bytes[length++] = data[i];
    if (data[i] === 255 && data[i + 1] === 0) i++;
  }
  return bytes.subarray(0, length);
}

async function tags(file, size) {
  const fields = {};
  const head = Buffer.alloc(10);
  await file.read(head, 0, head.length, 0);
  const version = head[3];
  const length = syncSafe(head.subarray(6));
  // ID3 padding and large cover images are optional. Keep metadata reads
  // bounded and fall back to the filename when no usable title is found.
  if (head.toString('ascii', 0, 3) === 'ID3' && [2, 3, 4].includes(version) &&
      length > 0 && (version !== 2 || !(head[5] & 64))) {
    let data = Buffer.alloc(Math.min(length, 256 * 1024));
    const {bytesRead} = await file.read(data, 0, data.length, 10);
    data = data.subarray(0, bytesRead);
    if (version < 4 && head[5] & 128) data = deUnsync(data);
    let offset = 0;
    if (version > 2 && head[5] & 64 && data.length >= 4)
      offset = version === 3 ? 4 + data.readUInt32BE(0) : syncSafe(data.subarray(0, 4));
    const frameHeader = version === 2 ? 6 : 10;
    for (; offset >= 0 && offset + frameHeader <= data.length;) {
      const idWidth = version === 2 ? 3 : 4;
      const id = data.toString('ascii', offset, offset + idWidth);
      if (!/^[A-Z0-9]{3,4}$/.test(id)) break;
      const frameSize = version === 2 ? data.readUIntBE(offset + 3, 3) :
        version === 3 ? data.readUInt32BE(offset + 4) : syncSafe(data.subarray(offset + 4, offset + 8));
      const format = version === 2 ? 0 : data[offset + 9];
      offset += frameHeader;
      if (frameSize <= 0 || offset + frameSize > data.length) break;
      const field = {TIT2:'title', TT2:'title', TPE1:'artist', TP1:'artist'}[id];
      if (field && !(version === 3 ? format & 224 : format & 76)) {
        let frame = data.subarray(offset, offset + frameSize);
        if (version === 4 && (format & 2 || head[5] & 128)) frame = deUnsync(frame);
        if (version === 4 && format & 1) frame = frame.subarray(4);
        const value = decodeText(frame);
        if (value) fields[field] ??= value;
      }
      offset += frameSize;
    }
  }
  if ((!fields.title || !fields.artist) && size >= 128) {
    const tail = Buffer.alloc(128);
    await file.read(tail, 0, tail.length, size - tail.length);
    if (tail.toString('ascii', 0, 3) === 'TAG') {
      fields.title ||= clean(new TextDecoder('windows-1252').decode(tail.subarray(3, 33)));
      fields.artist ||= clean(new TextDecoder('windows-1252').decode(tail.subarray(33, 63)));
    }
  }
  return fields;
}

function range(header, size) {
  if (header === undefined) return [0, size - 1];
  const match = /^bytes=(\d*)-(\d*)$/.exec(header);
  if (!match || !(match[1] || match[2])) return null;
  const start = match[1] ? Number(match[1]) : Math.max(0, size - Number(match[2]));
  const end = match[1] && match[2] ? Math.min(size - 1, Number(match[2])) : size - 1;
  return Number.isSafeInteger(start) && Number.isSafeInteger(end) && start <= end ? [start, end] : null;
}

function musicRoutes(root) {
  async function files(category) {
    const directory = path.join(root, category);
    try {
      if (!(await lstat(root)).isDirectory() || !(await lstat(directory)).isDirectory()) return [];
      if (await realpath(directory) !== directory) return [];
      const list = await readdir(directory, {withFileTypes:true});
      return list.filter(item => item.isFile() && /\.mp3$/i.test(item.name)).map(item => item.name);
    } catch { return []; }
  }

  async function asset(category, filename) {
    const name = path.join(root, category, filename);
    let file;
    try {
      if (await realpath(name) !== name) return null;
      const before = await lstat(name, {bigint:true});
      if (!before.isFile()) return null;
      file = await open(name, constants.O_RDONLY | constants.O_NOFOLLOW | constants.O_NONBLOCK);
      const stat = await file.stat({bigint:true});
      const size = Number(stat.size);
      if (!stat.isFile() || !Number.isSafeInteger(size) || size <= 0 ||
          identity(stat) !== identity(before) || await realpath(name) !== name) {
        await file.close();
        return null;
      }
      return {file, size, version: digest(identity(stat))};
    } catch {
      if (file) await file.close();
      return null;
    }
  }

  async function serve(req, res, pathname) {
    if (req.method !== 'GET' && req.method !== 'HEAD') {
      res.writeHead(405, {...headers, Allow:'GET, HEAD'}).end();
      return;
    }
    if (pathname === prefix + 'catalog') {
      const catalog = {menu: [], race: []};
      for (const category of categories) {
        for (const filename of await files(category)) {
          if (res.destroyed) return;
          const opened = await asset(category, filename);
          if (!opened) continue;
          try {
            const fields = await tags(opened.file, opened.size);
            catalog[category].push({id:digest(filename), version:opened.version,
              title:fields.title || clean(filename.slice(0, -4)) || 'Untitled', artist:fields.artist || ''});
          } catch { /* The file disappeared or became unreadable. */ }
          finally { await opened.file.close(); }
        }
        catalog[category].sort((a,b) => a.title.localeCompare(b.title, 'en') || a.id.localeCompare(b.id));
      }
      const body = Buffer.from(JSON.stringify(catalog));
      res.writeHead(200, {...headers, 'Content-Type':'application/json; charset=utf-8', 'Content-Length':body.length});
      res.end(req.method === 'HEAD' ? undefined : body);
      return;
    }
    const match = /^\/custom-music\/(menu|race)\/([0-9a-f]{32})\/([0-9a-f]{32})$/.exec(pathname);
    if (!match) return res.writeHead(404, headers).end();
    const [, category, id, version] = match;
    const name = (await files(category)).find(filename => digest(filename) === id);
    const opened = name && await asset(category, name);
    if (!opened) return res.writeHead(404, headers).end();
    try {
      if (opened.version !== version) return res.writeHead(404, headers).end();
      const tag = '"' + opened.version + '"';
      const requested = req.headers['if-range'] && req.headers['if-range'] !== tag
        ? undefined : req.headers.range;
      const span = range(requested, opened.size);
      const partial = requested !== undefined;
      const media = {...headers, 'Cache-Control':'private, max-age=86400, immutable',
        'Content-Type':'audio/mpeg', 'Accept-Ranges':'bytes', ETag:tag};
      if (!partial && req.headers['if-none-match']?.split(',').some(value => {
        const candidate = value.trim().replace(/^W\//, '');
        return candidate === '*' || candidate === tag;
      })) return res.writeHead(304, media).end();
      if (!span) return res.writeHead(416, {...media, 'Cache-Control':'no-store', 'Content-Range': 'bytes */' + opened.size}).end();
      const [start,end] = span;
      if (partial) media['Content-Range'] = `bytes ${start}-${end}/${opened.size}`;
      res.writeHead(partial ? 206 : 200, {...media, 'Content-Length': end - start + 1});
      if (req.method === 'HEAD') res.end();
      else await pipeline(opened.file.createReadStream({start,end,autoClose:false}), res);
    } finally { await opened.file.close(); }
  }

  return (req, res) => {
    const pathname = req.url.split('?', 1)[0];
    if (!pathname.startsWith(prefix)) return false;
    serve(req, res, pathname).catch(() => {
      if (res.headersSent) res.destroy();
      else res.writeHead(503, headers).end();
    });
    return true;
  };
}

module.exports = musicRoutes;
