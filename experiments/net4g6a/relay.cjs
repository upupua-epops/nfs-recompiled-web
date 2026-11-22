'use strict';

const {parseArgs}=require('node:util');
const {createRelay}=require('../net1/relay.cjs');

function createExperimentalRelay({port=8014,maxEndpoints=8,...options}={}){
 if(!Number.isInteger(port)||port<0||port>65535||(port>=8001&&port<=8004)){
  throw new Error('Choose a port outside 8001..8004 (or 0 for an ephemeral port)');
 }
 return createRelay({...options,port,maxEndpoints,experimental:true});
}

async function main(){
 const {values}=parseArgs({options:{
  port:{type:'string'},
  'max-endpoints':{type:'string'},
  origin:{type:'string',multiple:true}
 }});
 if(!/^\d+$/.test(values.port||'')||!/^\d+$/.test(values['max-endpoints']||'')){
  throw new Error('Usage: node experiments/net4g6a/relay.cjs --port 8014 --max-endpoints 8 [--origin http://127.0.0.1:8001]');
 }
 const origins=values.origin||['http://127.0.0.1:8001'];
 for(const origin of origins){
  const url=new URL(origin);
  if(!['http:','https:'].includes(url.protocol)||url.origin!==origin)throw new Error('Use an exact HTTP(S) origin');
 }
 const maxEndpoints=Number(values['max-endpoints']);
 const relay=createExperimentalRelay({port:Number(values.port),maxEndpoints,origins});
 const port=await relay.listen();
 const stop=()=>{
  process.off('SIGINT',stop);
  process.off('SIGTERM',stop);
  void relay.close();
 };
 process.on('SIGINT',stop);
 process.on('SIGTERM',stop);
 console.log(`[net4g6a-relay] ws://127.0.0.1:${port}/net1 maxEndpoints=${maxEndpoints} one transport session`);
}

module.exports={createExperimentalRelay};
if(require.main===module)main().catch(error=>{console.error(error.message);process.exitCode=1;});
