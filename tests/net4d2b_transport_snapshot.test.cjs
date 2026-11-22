'use strict';

const assert = require('node:assert/strict');
const {test} = require('node:test');
const {completeTransportSnapshot,maxAttempts} = require('../scripts/net4d2b-transport-snapshot.cjs');

const busy = {busy:true};
const valid = {
 dead:0,
 streams:[{id:1,state:5,error:0,queued:0,rxBytes:12,rxHash:34,txBytes:12,txHash:56}],
 waits:[{entry:0x4df730,stage:4,transportWake:2,vmReacquired:2}]
};
const unexpectedRead = () => assert.fail('Unexpected retry');

test('returns the first complete observation as-is', async()=>{
 assert.equal(await completeTransportSnapshot(valid,unexpectedRead,'m6'),valid);
});

test('recovers from one or several busy observations, including at the limit', async()=>{
 for(const busyCount of [1,2,maxAttempts-1]){
  let reads=0;
  const read=()=>++reads===busyCount?valid:busy;
  assert.equal(await completeTransportSnapshot(busy,read,'m6'),valid);
  assert.equal(reads,busyCount);
 }
});

test('persistent busy fails after the bounded number of reads', async()=>{
 let reads=0;
 await assert.rejects(completeTransportSnapshot(busy,()=>{
  reads++;
  return busy;
 },'m6'), /still busy for m6 after 5 attempts/);
 assert.equal(reads,maxAttempts-1);
});

test('missing, incomplete and mixed busy snapshots fail immediately', async()=>{
 for(const snapshot of [null,{}, {dead:0,waits:[]}, {...valid,streams:[{}]}, {...valid,waits:[null]}, {...valid,busy:true}]){
  await assert.rejects(completeTransportSnapshot(snapshot,unexpectedRead,'m6'), /Malformed transport snapshot for m6/);
 }
 let reads=0;
 await assert.rejects(completeTransportSnapshot(busy,()=>{
  assert.equal(++reads,1);
  return {dead:0,waits:[]};
 },'m6'), /Malformed transport snapshot for m6/);
});

test('transport and IPC errors fail without retrying', async()=>{
 for(const snapshot of [{dead:1}, {error:'socket closed'}]){
  await assert.rejects(completeTransportSnapshot(snapshot,unexpectedRead,'m6'), /Transport error for m6/);
 }
 const error=new Error('Command timeout m6/snapshot');
 let reads=0;
 await assert.rejects(completeTransportSnapshot(busy,async()=>{
  assert.equal(++reads,1);
  throw error;
 },'m6'),e=>e===error);
});
