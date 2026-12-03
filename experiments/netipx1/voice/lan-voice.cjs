'use strict';

const fs = require('node:fs');
const http = require('node:http');
const https = require('node:https');
const { isIPv4 } = require('node:net');
const { networkInterfaces } = require('node:os');
const path = require('node:path');

function readLanVoice(file, configuredPorts = null, container = false) {
  if (!file) return null;
  const config = JSON.parse(fs.readFileSync(file, 'utf8'));
  if (configuredPorts) {
    for (const key of ['httpsPort', 'turnPort', 'relayStart', 'relayEnd']) {
      if (config[key] !== undefined && config[key] !== configuredPorts[key])
        throw Error('Set LAN ports in production-ports.json before compiling');
      config[key] = configuredPorts[key];
    }
  }
  const ports = [config.httpsPort, config.turnPort, config.relayStart, config.relayEnd];
  const ownsAddress = () => Object.values(networkInterfaces()).flat().some(interfaceAddress =>
    interfaceAddress.address === config.address && !interfaceAddress.internal);
  const privateAddress = /^(10\.|192\.168\.|172\.(1[6-9]|2\d|3[01])\.)/.test(config.address);
  if (!isIPv4(config.address) || !(container ? ownsAddress() : privateAddress) ||
      !ports.every(port => Number.isInteger(port) && port >= 1024 && port <= 65535) ||
      config.relayEnd < config.relayStart || config.relayEnd - config.relayStart > 127 ||
      config.httpsPort === config.turnPort ||
      [config.httpsPort, config.turnPort].some(port => port >= config.relayStart && port <= config.relayEnd) ||
      ![config.certificate, config.key].every(name => typeof name === 'string' &&
        path.isAbsolute(name) && fs.statSync(name).isFile()))
    throw Error('Invalid dedicated LAN voice settings');
  const hostname = container ? config.hostname ?? config.address : config.address;
  if (typeof hostname !== 'string' || hostname.length > 253 ||
      !(isIPv4(hostname) || /^(?:[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?\.)+[a-z](?:[a-z0-9-]{0,61}[a-z0-9])?$/i.test(hostname)))
    throw Error('Use an IPv4 address or DNS name for HTTPS');
  return {...config, origin: `https://${hostname.toLowerCase()}:${config.httpsPort}`};
}

function livekitRtc(udp, lan) {
  const address = lan?.address ?? '127.0.0.1';
  return [
    'rtc:', '  use_external_ip: false', '  node_ip: ' + address, '  udp_port: ' + udp,
    '  tcp_port: ' + (lan ? udp : 0), ...(lan ? ['  use_ice_lite: false'] : []),
    // TURN permissions use the announced peer address. In LAN mode a
    // second media socket on loopback can send from a different address.
    '  enable_loopback_candidate: ' + !lan, '  ips:',
    '    includes: [' + (lan ? address + '/32' : '127.0.0.0/8') + ']',
    ...(lan ? ['turn:', '  enabled: true', '  bind_addresses: [' + address + ']',
      '  udp_port: ' + lan.turnPort, '  relay_range_start: ' + lan.relayStart,
      '  relay_range_end: ' + lan.relayEnd, '  per_user_relay_allocation_limit: 4',
      '  allow_restricted_peer_cidrs: [' + address + '/32]'] : []),
  ];
}

async function startLanVoiceGateway(lan, relay, loopbackOrigin, livekitPort, mainPort = null) {
  if (!Number.isInteger(livekitPort) || livekitPort < 1024 || livekitPort > 65535)
    throw Error('Invalid local LiveKit signaling port');
  const base = '/room-voice';
  const knownOrigin = [loopbackOrigin, lan.origin];
  const target = req => req.url.slice(base.length);
  const isValidation = req => req.method === 'GET' && /^\/room-voice\/rtc(?:\/v1)?\/validate$/.test(req.url.split('?', 1)[0]);
  const isSignal = req => /^\/room-voice\/rtc(?:\/v1)?$/.test(req.url.split('?', 1)[0]);
  const request = relay.listeners('request')[0];
  const upgrade = relay.listeners('upgrade')[0];
  if (!request || !upgrade || relay.listenerCount('request') !== 1 || relay.listenerCount('upgrade') !== 1)
    throw Error('Unexpected dedicated relay handlers');
  const sockets = new Set();
  function forward(req, res, port, upstreamPath) {
    const proxy = http.request({host: '127.0.0.1', port, path: upstreamPath, method: req.method, headers: req.headers}, upstream => {
      res.writeHead(upstream.statusCode, upstream.headers);
      upstream.on('error', () => res.destroy());
      upstream.pipe(res);
    });
    proxy.on('error', () => {
      if (!res.headersSent && !res.destroyed) res.writeHead(503).end();
      else res.destroy();
    });
    res.on('close', () => proxy.destroy());
    proxy.end();
  }
  function route(req, res) {
    const pathname = req.url.split('?', 1)[0];
    if (mainPort && req.socket.encrypted) {
      if (pathname === '/' || pathname === '/play')
        return res.writeHead(307, {Location: '/play/' + req.url.slice(pathname.length)}).end();
      if (pathname.startsWith('/play/')) {
        if (!['GET', 'HEAD'].includes(req.method)) return res.writeHead(405).end();
        return forward(req, res, mainPort, req.url);
      }
    }
    if (!isValidation(req)) return request(req, res);
    if (req.headers.origin && !knownOrigin.includes(req.headers.origin)) return res.writeHead(403).end();
    forward(req, res, livekitPort, target(req));
  }
  function routeUpgrade(req, socket, head) {
    if (!isSignal(req)) return upgrade(req, socket, head);
    if (!knownOrigin.includes(req.headers.origin)) return socket.destroy();
    sockets.add(socket);
    socket.once('close', () => sockets.delete(socket));
    const proxy = http.request({host: '127.0.0.1', port: livekitPort, path: target(req), headers: req.headers},
      response => { response.resume(); socket.destroy(); });
    proxy.on('error', () => socket.destroy());
    proxy.on('upgrade', (response, peer, peerHead) => {
      const headers = ['HTTP/1.1 101 Switching Protocols'];
      for (let i = 0; i < response.rawHeaders.length; i += 2)
        headers.push(response.rawHeaders[i] + ': ' + response.rawHeaders[i + 1]);
      socket.write(headers.join('\r\n') + '\r\n\r\n');
      if (peerHead.length) socket.write(peerHead);
      if (head.length) peer.write(head);
      socket.on('error', () => peer.destroy());
      socket.once('close', () => peer.destroy());
      peer.on('error', () => socket.destroy());
      peer.once('close', () => socket.destroy());
      socket.pipe(peer).pipe(socket);
    });
    proxy.end();
  }
  const server = https.createServer({key: fs.readFileSync(lan.key), cert: fs.readFileSync(lan.certificate)}, route);
  server.on('upgrade', routeUpgrade);
  await new Promise((resolve, reject) => {
    server.once('error', reject);
    server.listen(lan.httpsPort, lan.address, () => {
      server.off('error', reject);
      resolve();
    });
  });
  relay.removeListener('request', request).on('request', route);
  relay.removeListener('upgrade', upgrade).on('upgrade', routeUpgrade);
  return {close() {
    for (const socket of sockets) socket.destroy();
    server.closeAllConnections();
    return new Promise(resolve => server.close(resolve));
  }};
}

module.exports = { readLanVoice, livekitRtc, startLanVoiceGateway };
