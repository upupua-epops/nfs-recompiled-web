'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs');
const source=fs.readFileSync('experiments/net1/guest.cpp','utf8');
const body=source.match(/const int selected=EM_ASM_INT\(\{([^\n]+)\}\);/)[1];
const parse=new Function('location',body);
for(const [search,expected] of [['',0],['?graphicsAudit=1',0],['?netRole=host',1],['?netRole=client',2],['?netRole=',-1],['?netRole=invalid',-1]])
 assert.equal(parse({search}),expected);
console.log('NET3-ROLE-QUERY-PASS: actual browser query expression, absent/host/client/empty/invalid overrides');
