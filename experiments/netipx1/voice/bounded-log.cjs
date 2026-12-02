'use strict';

const fs = require('node:fs');
const path = require('node:path');

function boundedLog(file, limit) {
  let remaining = limit;
  return value => {
    if (remaining <= 0) return;
    const bytes = Buffer.isBuffer(value) ? value : Buffer.from(value);
    if (!bytes.length) return;
    const clipped = bytes.subarray(0, remaining);
    try {
      fs.appendFileSync(file, clipped, { mode: 0o600 });
      remaining -= clipped.length;
    } catch {
      // A log must not keep a room or the relay from working.
      remaining = 0;
    }
  };
}

function pruneLogs(directory, pattern, keep, active = new Set()) {
  const matches = fs.readdirSync(directory, { withFileTypes: true })
    .filter(entry => !entry.isSymbolicLink() && pattern.test(entry.name))
    .map(entry => path.join(directory, entry.name))
    .filter(entry => !active.has(entry))
    .sort((a, b) => fs.statSync(b).mtimeMs - fs.statSync(a).mtimeMs);
  for (const entry of matches.slice(keep))
    fs.rmSync(entry, { recursive: true, force: true });
}

module.exports = { boundedLog, pruneLogs };
