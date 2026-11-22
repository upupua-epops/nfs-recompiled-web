'use strict';
// Reuse R/N's native frontend, transport and unchanged acceptance checks.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
let adapter=fs.readFileSync(path.join(__dirname,'run-net4e12r-loading.cjs'),'utf8');
assert.equal(adapter.split('net4e12r_loading.js').length,2);
adapter=adapter.replace('net4e12r_loading.js','net4s2_loading.js');
const s2patch=String.raw`
const s2Sizes='assert([2,3,4,8].includes(n)||';assert.equal(source.split(s2Sizes).length,2);
source=source.replace(s2Sizes,'assert([2,3,4,8].includes(n)|| (/^(?:summary33|earlyquit32)$/.test(process.argv[9]) && n>=5 && n<=7)||');
source=source.replace("'finish7-host-only'].includes(loading)","'finish7-host-only','summary33','summary33-old','earlyquit32','earlyquit32-old'].includes(loading)");
assert(source.includes("'summary33-old'"));
source=source.replace("if(loading.startsWith('host'))for(const p of peers)","if(loading.startsWith('host')||loading.startsWith('summary33')||loading.startsWith('earlyquit32'))for(const p of peers)");
assert.equal(source.split('barriers:read(runtime._nfs_net2i_barrier_snapshot)').length,2);
source=source.replace('barriers:read(runtime._nfs_net2i_barrier_snapshot)','barriers:read(runtime._net4s2_snapshot)');
const s2token="   if(loading.startsWith('finish7')){";assert.equal(source.split(s2token).length,2);
source=source.replace(s2token,fs.readFileSync(path.join(__dirname,'net4s2-menu-component.inc.cjs'),'utf8')+" else if(loading.startsWith('finish7')){");
`;
assert.equal(adapter.split('module._compile(adapter,__filename);').length,2);
adapter=adapter.replace('module._compile(adapter,__filename);',
 'adapter=adapter.replace("module._compile(source,__filename);",'+JSON.stringify(s2patch)+'+"\\nmodule._compile(source,__filename);");\nmodule._compile(adapter,__filename);');
module._compile(adapter,__filename);
