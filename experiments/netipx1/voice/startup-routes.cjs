'use strict';

const {createReadStream, readFileSync} = require('node:fs');
const {createHash} = require('node:crypto');
const path = require('node:path');

const isolation = {
  'Cross-Origin-Opener-Policy': 'same-origin',
  'Cross-Origin-Embedder-Policy': 'require-corp',
  'Cross-Origin-Resource-Policy': 'same-origin',
};
const isHash = value => typeof value === 'string' && /^[0-9a-f]{64}$/.test(value);

function negotiate(header, representations) {
  if (!header) return 'identity';
  const qualities = new Map();
  for (const item of header.toLowerCase().split(',')) {
    const [coding, ...parameters] = item.trim().split(';');
    if (!coding) continue;
    const quality = parameters.find(parameter => /^\s*q\s*=/.test(parameter));
    const value = quality ? Number(quality.split('=')[1]) : 1;
    qualities.set(coding.trim(), value >= 0 && value <= 1 ? value : 0);
  }
  let result, best = 0;
  for (const coding of ['br', 'gzip', 'identity']) {
    if (coding !== 'identity' && !representations[coding]) continue;
    const wildcard = qualities.get('*');
    const quality = qualities.get(coding) ?? (coding === 'identity' ? (wildcard === 0 ? 0 : 0.001) : wildcard ?? 0);
    if (quality > best) {
      best = quality;
      result = coding;
    }
  }
  return result;
}

function readTrackCatalogue(directory, catalogue) {
  if (!catalogue) return undefined;
  const source = readFileSync(path.join(directory, '../assets/tracks/catalogue.json'));
  if (source.length !== catalogue.size || createHash('sha256').update(source).digest('hex') !== catalogue.sha256)
    throw Error('Custom track catalogue differs from the build manifest');
  const decoded = JSON.parse(source);
  if (decoded.schema !== 1 || !Array.isArray(decoded.addons) || decoded.addons.length > 55)
    throw Error('Invalid custom track catalogue');
  return decoded;
}

function createStartupRoutes(directory, manifest, types, trackCatalogue = readTrackCatalogue(directory, manifest.trackCatalogue)) {
  if (!manifest.transfer) return () => false;
  const {version, chunks, representations} = manifest.transfer;
  if (version !== 1 || !Array.isArray(chunks) || chunks.length === 0)
    throw Error('Unsupported startup data description');
  const segments = new Map();
  let offset = 0;
  for (const chunk of chunks) {
    if (!isHash(chunk.sha256) || !Number.isSafeInteger(chunk.size) || chunk.size <= 0)
      throw Error('Invalid startup data segment');
    if (!segments.has(chunk.sha256)) segments.set(chunk.sha256, {...chunk, offset});
    offset += chunk.size;
  }
  if (offset !== manifest.artifacts['nfs3hp.data'].size)
    throw Error('Invalid startup data length');

  const tracks = new Map();
  const catalogue = manifest.trackCatalogue;
  if (trackCatalogue) {
    tracks.set('catalogue/' + catalogue.sha256, [catalogue, 'catalogue.json', 'application/json']);
    for (const track of trackCatalogue.addons) {
      for (const file of Object.values(track.files)) {
        if (!isHash(file.sha256) || !Number.isSafeInteger(file.size) || file.size < 1 ||
            file.size > 128 * 1024 * 1024)
          throw Error('Invalid custom track object');
        const filename = 'objects/' + file.sha256;
        const previous = tracks.get(filename);
        if (previous && previous[0].size !== file.size) throw Error('Conflicting custom track object size');
        tracks.set(filename, [file, filename, 'application/octet-stream']);
      }
    }
  }

  function serve(request, response, mime, asset, filename, immutable, span) {
    const variants = representations[asset.sha256] ?? {};
    const coding = negotiate(request.headers['accept-encoding'], variants);
    const headers = {...isolation, Vary: 'Accept-Encoding',
      'Content-Type': mime, 'X-NFS-Build-ID': manifest.id};
    if (!coding) {
      response.writeHead(406, {...headers, 'Cache-Control': 'no-store'}).end();
      return;
    }
    const coded = coding === 'identity' ? asset : variants[coding];
    const tag = '"' + coded.sha256 + '"';
    headers.ETag = tag;
    headers['Cache-Control'] = immutable ? 'public, max-age=31536000, immutable' : 'no-cache';
    if (coding !== 'identity') headers['Content-Encoding'] = coding;
    const conditional = request.headers['if-none-match']?.split(',').map(s => s.trim().replace(/^W\//, ''));
    if (conditional?.some(value => value === tag || value === '*')) {
      response.writeHead(304, headers).end();
      return;
    }
    headers['Content-Length'] = coded.size;
    response.writeHead(200, headers);
    if (request.method === 'HEAD') response.end();
    else {
      const source = coding === 'identity'
        ? createReadStream(path.join(directory, filename), span)
        : createReadStream(path.join(directory, 'transfer', asset.sha256 + '.' + coding));
      response.once('close', () => source.destroy());
      source.on('error', () => response.destroy()).pipe(response);
    }
  }

  return (request, response, pathname) => {
    const name = pathname.slice(1);
    const query = request.url.slice(pathname.length);
    if (name.startsWith('nfs-track-assets/')) {
      const object = tracks.get(name.slice('nfs-track-assets/'.length));
      if (!object || query || !['GET', 'HEAD'].includes(request.method))
        response.writeHead(404, {...isolation, 'Cache-Control': 'no-store'}).end();
      else serve(request, response, object[2], object[0], '../assets/tracks/' + object[1], true);
      return true;
    }
    const segmentRequest = /^nfs-assets\/([0-9a-f]{64})$/.exec(name);
    if (segmentRequest) {
      const segment = segments.get(segmentRequest[1]);
      if (!segment || query || !['GET', 'HEAD'].includes(request.method))
        response.writeHead(404, {...isolation, 'Cache-Control': 'no-store'}).end();
      else serve(request, response, 'application/octet-stream', segment, 'nfs3hp.data', true,
        {start: segment.offset, end: segment.offset + segment.size - 1});
      return true;
    }
    const asset = Object.hasOwn(types, name) && manifest.artifacts[name];
    if (!asset || !['GET', 'HEAD'].includes(request.method) ||
        !Object.hasOwn(representations, asset.sha256)) return false;
    const immutable = query === '?v=' + asset.sha256 && name !== 'nfs3hp.html';
    if (query.startsWith('?v=') && !immutable) response.writeHead(404, {...isolation, 'Cache-Control': 'no-store'}).end();
    else serve(request, response, types[name], asset, name, immutable);
    return true;
  };
}

module.exports = {createStartupRoutes, readTrackCatalogue};
