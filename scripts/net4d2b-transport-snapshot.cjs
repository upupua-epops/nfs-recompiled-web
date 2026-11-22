'use strict';

const maxAttempts = 5;
const streamFields = ['id','state','error','queued','rxBytes','rxHash','txBytes','txHash'];
const waitFields = ['entry','stage','transportWake','vmReacquired'];
const hasNumbers = (row, fields) => row && fields.every(field => Number.isFinite(row[field]));

async function completeTransportSnapshot(transport, readNext, peer) {
 for(let attempt=1;attempt<=maxAttempts;attempt++){
  if(!transport || typeof transport!=='object' || Array.isArray(transport)){
   throw Error('Malformed transport snapshot for '+peer);
  }
  if(Object.keys(transport).length===1 && transport.busy===true){
   if(attempt===maxAttempts)throw Error('Transport snapshot still busy for '+peer+' after '+maxAttempts+' attempts');
   transport=await readNext();
   continue;
  }
  if(Object.hasOwn(transport,'error') || transport.dead===1){
   throw Error('Transport error for '+peer+': '+JSON.stringify(transport.error ?? {dead:transport.dead}));
  }
  if(Object.hasOwn(transport,'busy') || transport.dead!==0 ||
     !Array.isArray(transport.streams) || !transport.streams.every(row=>hasNumbers(row,streamFields)) ||
     !Array.isArray(transport.waits) || !transport.waits.every(row=>hasNumbers(row,waitFields))){
   throw Error('Malformed transport snapshot for '+peer);
  }
  return transport;
 }
}

module.exports={completeTransportSnapshot,maxAttempts};
