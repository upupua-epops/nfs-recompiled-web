'use strict';
// Same native component runner and criteria; only the expected binary changes.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
let source=fs.readFileSync(path.join(__dirname,'run-net4d5b-loading.cjs'),'utf8');
assert.equal(source.split('net4d5b_loading.js').length,2);
source=source.replace('net4d5b_loading.js','net4e12e_loading.js');
module._compile(source,__filename);
