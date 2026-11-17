'use strict';
// Preserve queue/CALL witnesses; all original orchestration and criteria remain.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const read=fs.readFileSync;
fs.readFileSync=function(file,...args){
 let value=read.call(this,file,...args);
 if(path.resolve(String(file))===path.join(__dirname,'run-net4d5b-loading.cjs')){
  const needle="line.startsWith('NET4D1B-')||line==='NET4D1-READY'";
  assert.equal(typeof value,'string');assert.equal(value.split(needle).length,2);
  value=value.replace(needle,"line.startsWith('NET4S2-')||"+needle);
 }
 return value;
};
require('./run-net4s2-loading.cjs');
