'use strict';

// Preload only for the G6A native component runs. The historical harness,
// pinned WASM, fixtures and protocol assertions are used without edits.
const relayPath=require.resolve('../experiments/net4d1/relay.cjs');
const overlay=require(relayPath);
const {createExperimentalRelay}=require('../experiments/net4g6a/relay.cjs');
require.cache[relayPath].exports={
 ...overlay,
 createRelay:options=>createExperimentalRelay({...options,maxEndpoints:8})
};
