'use strict';

const { execFileSync } = require('node:child_process');
const { X509Certificate } = require('node:crypto');
const fs = require('node:fs');
const https = require('node:https');
const tls = require('node:tls');

async function healthcheck() {
  const status = JSON.parse(execFileSync('./service', ['status'], { timeout: 2500 }));
  if (status.voice !== 'ready' || !status.lanMain || !status.lanRooms)
    throw Error('The supervisor, gateway or LiveKit is unavailable');
  const lan = JSON.parse(fs.readFileSync(process.env.NFS_DOCKER_LAN_CONFIG));
  const expected = new X509Certificate(fs.readFileSync(lan.certificate)).fingerprint256;
  const gateway = new URL(status.lanMain);

  function request(pathname) {
    return new Promise((resolve, reject) => {
      // Trust the explicitly mounted leaf for this local probe. The browser
      // still performs its normal certificate and trust-chain validation.
      const query = https.get({ host: lan.address, port: gateway.port, path: pathname,
        ...(gateway.hostname === lan.address ? {} : { servername: gateway.hostname }),
        rejectUnauthorized: false, agent: false }, response => {
        const peer = response.socket.getPeerCertificate();
        if (peer.fingerprint256 !== expected || tls.checkServerIdentity(gateway.hostname, peer)) {
          response.destroy();
          reject(Error('The HTTPS gateway certificate does not match the deployment'));
          return;
        }
        let text = '';
        response.setEncoding('utf8');
        response.on('data', chunk => {
          text += chunk;
          if (text.length > 262144) response.destroy(Error('Unexpected health response size'));
        });
        response.on('error', reject);
        response.on('end', () => resolve({ code: response.statusCode, headers: response.headers, text }));
      });
      query.setTimeout(2000, () => query.destroy(Error('HTTPS health probe timed out')));
      query.on('error', reject);
    });
  }

  const [main, rooms] = await Promise.all([request('/play/'), request('/build-info.json')]);
  if (main.code !== 307 || !/^\/play\/glide3-main\/[a-zA-Z0-9-]+\/nfs3hp\.html$/.test(main.headers.location ?? '') ||
      rooms.code !== 200 || !JSON.parse(rooms.text).netIpx1.sameOrigin)
    throw Error('One Player or IPX did not return its HTTPS service metadata');
  const page = await request(main.headers.location);
  if (page.code !== 200 || page.headers['cross-origin-embedder-policy'] !== 'require-corp')
    throw Error('One Player did not return its isolated HTML');
}

healthcheck().catch(error => { console.error(error.message); process.exitCode = 1; });
