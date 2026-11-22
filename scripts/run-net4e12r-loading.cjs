'use strict';
// Reuse the pinned N/P runner. Only the new teardown component orchestration differs.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
let adapter=fs.readFileSync(path.join(__dirname,'run-net4e12n-loading.cjs'),'utf8');
assert.equal(adapter.split('net4e12n_loading.js').length,2);adapter=adapter.replace('net4e12n_loading.js','net4e12r_loading.js');
const patch=String.raw`
const finishNames=['finish7','finish7-old','finish7-client-only','finish7-host-only'];
const sizes='assert([2,3,4,8].includes(n)||';assert.equal(source.split(sizes).length,2);
source=source.replace(sizes,'assert([2,3,4,8].includes(n)|| (process.argv[9]?.startsWith("finish7") && n>=5 && n<=7)||');
source=source.replace("['whole','source','redistribute','done','scene','config','input','host11','host10','host11-old','host10-old'].includes(loading)","['whole','source','redistribute','done','scene','config','input','host11','host10','host11-old','host10-old','finish7','finish7-old','finish7-client-only','finish7-host-only'].includes(loading)");
const token="   if(loading.startsWith('host')){";assert.equal(source.split(token).length,2);
source=source.replace(token,fs.readFileSync(path.join(__dirname,'net4e12r-finish-component.inc.cjs'),'utf8')+" else if(loading.startsWith('host')){");
`;
assert.equal(adapter.split('module._compile(source,__filename);').length,2);
adapter=adapter.replace('module._compile(source,__filename);',patch+'\nmodule._compile(source,__filename);');
module._compile(adapter,__filename);
