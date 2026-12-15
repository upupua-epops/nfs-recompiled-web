'use strict';

const assert = require('node:assert/strict');
const {test} = require('node:test');
const {createGlobalChat} = require('../experiments/netipx1/voice/global-chat.cjs');

function player(chat, name, token) {
  const messages = [];
  const socket = {destroy() { chat.close(client); }};
  const client = {socket};
  chat.open(client, bytes => messages.push(JSON.parse(bytes)));
  function send(value) { return chat.receive(client, Buffer.from(JSON.stringify(value))); }
  assert(send({type: 'join', name, session: token}));
  return {messages, socket, send};
}

test('reconnection replaces presence, sends bounded plain text and cleans disconnected peers', () => {
  const chat = createGlobalChat();
  const h = player(chat, 'HOST A', 'a'.repeat(32));
  const c = player(chat, 'CLIENT B', 'b'.repeat(32));
  assert.equal(h.messages.at(-1).count, 2);
  assert(h.send({type:'name', name:'HOST À'}));
  assert(h.send({type:'send', text:'<hello & good race>'}));
  assert.equal(c.messages.at(-1).name, 'HOST À');
  assert.equal(c.messages.at(-1).text, '<hello & good race>');
  const replacement = player(chat, 'CLIENT B', 'b'.repeat(32));
  assert.equal(replacement.messages.at(-1).count, 2);
  assert(replacement.messages.some(message => message.text === '<hello & good race>'));
  assert.equal(c.send({type:'send', text:'Late'}), false);
  replacement.socket.destroy();
  assert.deepEqual(h.messages.at(-1), {type:'presence', count:1});
  h.socket.destroy();
});

test('validates normalization, native name length and chat budgets', () => {
  const chat = createGlobalChat();
  const visitor = player(chat, '', 'c'.repeat(32));
  assert.equal(visitor.send({type:'send', text:'Still choosing a name'}), false);
  assert.equal(visitor.send({type:'name', name:'bad\nname'}), false);
  assert.equal(visitor.send({type:'name', name:'12345678901'}), false);
  assert(visitor.send({type:'name', name:'Racer'}));
  assert.equal(visitor.send({type:'send', text:'A'.repeat(241)}), false);
  for (let i=0; i<4; i++) assert(visitor.send({type:'send', text:'Message '+i}));
  assert(visitor.send({type:'send', text:'Fifth'}));
  assert.deepEqual(visitor.messages.at(-1), {type:'slow'});
});

test('history evicts older messages and remains bounded across reconnections', () => {
  const chat = createGlobalChat();
  for (let index = 0; index < 45; ++index) {
    const racer = player(chat, 'Racer', index.toString(16).padStart(32, '0'));
    assert(racer.send({type:'send', text:`Message ${index}`}));
    racer.socket.destroy();
  }
  const newcomer = player(chat, 'Newcomer', 'a'.repeat(32));
  const messages = newcomer.messages.filter(event => event.type === 'message');
  assert.equal(messages.length, 40);
  assert.equal(messages[0].text, 'Message 5');
  assert.equal(messages.at(-1).text, 'Message 44');
  assert.equal(newcomer.messages.at(-1).count, 1);
  newcomer.socket.destroy();
});
