'use strict';

const {performance} = require('node:perf_hooks');
const decoder = new TextDecoder('utf-8', {fatal: true});

function plainText(value, limit) {
  if (typeof value !== 'string' || /[\p{C}\p{Zl}\p{Zp}]/u.test(value)) return null;
  const text = value.normalize('NFC').trim();
  return text && [...text].length <= limit ? text : null;
}

function createGlobalChat() {
  const clients = new Map(), sessions = new Map();
  const history = [];
  let sequence = 0;

  function broadcast(event) {
    const bytes = Buffer.from(JSON.stringify(event));
    for (const client of sessions.values()) clients.get(client)?.send(bytes);
  }

  function welcome(peer) {
    // Send history in individual bounded messages. A large room history does
    // not become a single large frame or exhaust the shared transmit queue.
    for (const message of history) peer.send(Buffer.from(JSON.stringify(message)));
    peer.send(Buffer.from(JSON.stringify({type: 'ready', count: sessions.size})));
  }

  return {
    limit: 192,
    open(client, send) {
      clients.set(client, {send, connected: performance.now(), commands: 0,
        window: performance.now(), available: 4, lastToken: performance.now()});
    },
    close(client) {
      const peer = clients.get(client);
      clients.delete(client);
      if (!peer?.token || sessions.get(peer.token) !== client) return;
      sessions.delete(peer.token);
      broadcast({type: 'presence', count: sessions.size});
    },
    maintain() {
      const now = performance.now();
      for (const [client, peer] of clients) {
        if ((!peer.token && now - peer.connected > 10000) ||
            (now - peer.connected > 20000 && client.latency() === null)) client.socket.destroy();
        else client.probe();
      }
    },
    receive(client, data) {
      const peer = clients.get(client);
      if (!peer || data.length > 1024) return false;
      let message;
      try { message = JSON.parse(decoder.decode(data)); }
      catch { return false; }
      if (!message || typeof message !== 'object' || Array.isArray(message)) return false;
      const now = performance.now();
      if (now - peer.window >= 1000) { peer.window = now; peer.commands = 0; }
      if (++peer.commands > 12) return false;
      if (!peer.token) {
        const name = message.name === '' ? '' : plainText(message.name, 10);
        const token = message.session;
        if (message.type !== 'join' || typeof token !== 'string' ||
            !/^[a-f0-9]{32}$/.test(token) || name === null) return false;
        const existing = sessions.get(token);
        peer.token = token;
        peer.name = name;
        sessions.set(token, client);
        if (existing) existing.socket.destroy();
        welcome(peer);
        if (!existing) broadcast({type: 'presence', count: sessions.size});
        return true;
      }
      if (sessions.get(peer.token) !== client) return false;
      if (message.type === 'name') {
        const name = message.name === '' ? '' : plainText(message.name, 10);
        if (name === null) return false;
        peer.name = name;
        return true;
      }
      if (message.type !== 'send') return false;
      const text = plainText(message.text, 240);
      if (!text || !peer.name) return false;
      peer.available = Math.min(4, peer.available + (now - peer.lastToken) / 2500);
      peer.lastToken = now;
      if (peer.available < 1) {
        peer.send(Buffer.from('{"type":"slow"}'));
        return true;
      }
      --peer.available;
      const event = {type: 'message', id: ++sequence, name: peer.name, time: Date.now(), text};
      if (history.length === 40) history.shift();
      history.push(event);
      broadcast(event);
      return true;
    },
  };
}

module.exports = {createGlobalChat};
