'use strict';
// Controller-side evidence only. No WASM callbacks, messages or guest state writes.
const fs = require('node:fs');
const path = require('node:path');
const cp = require('node:child_process');
const directory = process.env.NFS_SCENARIO_CAPTURE;
if (directory) {
  const original = cp.fork;
  let sequence = 0;
  cp.fork = function (...args) {
    const child = original.apply(this, args);
    const stem = path.join(directory, `parent-${process.pid}-child-${++sequence}-${child.pid}`);
    const events = fs.createWriteStream(stem + '.jsonl', {flags: 'wx'});
    const record = data => events.write(JSON.stringify({receiptMonotonicMs: performance.now(), ...data}) + '\n');
    record({event: 'spawn', pid: child.pid, parent: process.pid, arguments: args.slice(0, 2)});
    for (const [name, pipe] of [['stdout', child.stdout], ['stderr', child.stderr]]) {
      if (!pipe) continue;
      const file = fs.createWriteStream(stem + '.' + name, {flags: 'wx'});
      // Additional data listener: do not consume/replace the runner's listeners.
      pipe.on('data', bytes => file.write(bytes));
      pipe.on('end', () => file.end());
      file.on('error', error => { console.error('NET4E15-CAPTURE-ERROR', error.message); process.exitCode = 1; });
    }
    child.on('message', message => record({event: 'ipc', message}));
    child.on('error', error => record({event: 'error', error: error.message}));
    child.on('close', (code, signal) => {
      record({event: 'close', code, signal});
      events.end();
    });
    events.on('error', error => { console.error('NET4E15-CAPTURE-ERROR', error.message); process.exitCode = 1; });
    return child;
  };
}
