'use strict';
// TEST ONLY: capacity overlay for the existing byte relay. No production edit,
// EA payload hook, protocol replacement or connection-response fabrication.
const fs = require('node:fs'), Module = require('node:module');
const sourcePath = require.resolve('../net1/relay.cjs');
const source = fs.readFileSync(sourcePath, 'utf8');
const replacements = [
 ["if(maxEndpoints!==2&&maxEndpoints!==3)throw Error('Only audited endpoint capacities 2/3 are available');",
  "if(!Number.isInteger(maxEndpoints)||maxEndpoints<2||maxEndpoints>8)throw Error('Test capacity must be 2..8');"],
 ['const multipeer=maxEndpoints===3;', 'const multipeer=maxEndpoints>2;'],
 ['const neutral=multipeer?[0x0300000a,0x0400000a,0x0500000a]:[0x0300000a,0x0400000a];',
  'const neutral=multipeer?Array.from({length:maxEndpoints},(_,i)=>((i+3)*0x1000000+10)>>>0):[0x0300000a,0x0400000a];'],
];
let testSource = source;
for (const [before, after] of replacements) {
 if (testSource.split(before).length !== 2) throw Error('Relay overlay anchor changed: '+before);
 testSource = testSource.replace(before, after);
}
const isolated = new Module(sourcePath+'-net4d1-test', module);
isolated.filename = sourcePath;
isolated.paths = Module._nodeModulePaths(require('node:path').dirname(sourcePath));
isolated._compile(testSource, sourcePath);
module.exports = {...isolated.exports, capacityOverlay:replacements, sourcePath};
