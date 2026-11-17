'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
let source=fs.readFileSync(path.join(__dirname,'run-net4e12n-loading.cjs'),'utf8');
assert.equal(source.split('net4e12n_loading.js').length,2);
source=source.replace('net4e12n_loading.js','net4e12p_loading.js');
module._compile(source,__filename);
