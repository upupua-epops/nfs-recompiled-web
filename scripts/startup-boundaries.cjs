'use strict';

const {createReadStream} = require('node:fs');

const minimumSize = 6 * 1024 * 1024;
const maximumSize = 8 * 1024 * 1024;
const boundaryMask = (1 << 20) - 1;
const gear = makeGearTable();

function makeGearTable() {
  let seed = 0x43de7b92c7d11481n;
  const bits = (1n << 64n) - 1n;
  return Array.from({length:256}, () => {
    seed ^= (seed << 13n) & bits;
    seed ^= seed >> 7n;
    seed ^= (seed << 17n) & bits;
    return Number(seed & 0xffffffffn) | 0;
  });
}

async function contentDefinedLengths(file) {
  const lengths = [];
  let fingerprint = 0;
  let length = 0;
  for await (const bytes of createReadStream(file, {highWaterMark:1024 * 1024})) {
    for (let i=0;i<bytes.length;i++) {
      fingerprint = ((fingerprint << 1) + gear[bytes[i]]) | 0;
      length++;
      if (length >= minimumSize && ((fingerprint & boundaryMask) === 0 || length === maximumSize)) {
        lengths.push(length);
        fingerprint = 0;
        length = 0;
      }
    }
  }
  if (length) lengths.push(length);
  return lengths;
}

module.exports = {contentDefinedLengths};
