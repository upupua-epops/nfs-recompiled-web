'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {test} = require('node:test');
const vm = require('node:vm');

const bind = vm.runInNewContext(
  fs.readFileSync(path.join(__dirname, '../experiments/netipx1/browser.js'), 'utf8') +
  '\nbindUnifiedIpxTransport;',
);

test('Game Setup consumes no IPX endpoint and repeated visits release the same slot', async () => {
  const actions = [];
  const update = bind(async () => {
    actions.push('connect');
    return async () => actions.push('close');
  }, assert.fail);
  await update(false);
  assert.deepEqual(actions, []);
  await update(true);
  await update(true);
  await update(false);
  await update(true);
  await update(false);
  assert.deepEqual(actions, ['connect', 'close', 'connect', 'close']);
});

test('a fast return to Game Setup releases the endpoint as soon as registration completes', async () => {
  let completeRegistration;
  let closeCount = 0;
  const update = bind(() => new Promise(resolve => {
    completeRegistration = () => resolve(async () => { ++closeCount; });
  }), assert.fail);
  const registered = update(true);
  await update(false);
  completeRegistration();
  await registered;
  assert.equal(closeCount, 1);
});

test('an unavailable relay can be retried after returning to Game Setup', async () => {
  const errors = [];
  let attempted = 0;
  const update = bind(async () => {
    if (++attempted === 1) throw Error('unavailable');
    return async () => {};
  }, error => errors.push(error.message));
  await update(true);
  await update(false);
  await update(true);
  assert.equal(attempted, 2);
  assert.deepEqual(errors, ['unavailable']);
});
