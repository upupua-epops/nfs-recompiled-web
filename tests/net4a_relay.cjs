'use strict';
// Handshake/capacity regressions only. No EA payloads or participant state.
const assert=require('node:assert/strict'),http=require('node:http'),crypto=require('node:crypto');
const {createRelay}=require('../experiments/net1/relay.cjs');
function upgrade(port,origin='http://127.0.0.1:8001'){
 return new Promise((resolve,reject)=>{
  const req=http.request({hostname:'127.0.0.1',port,path:'/net1',headers:{Origin:origin,Connection:'Upgrade',Upgrade:'websocket','Sec-WebSocket-Version':'13','Sec-WebSocket-Key':crypto.randomBytes(16).toString('base64')}},res=>{res.resume();resolve({status:res.statusCode});});
  req.setTimeout(3000,()=>req.destroy(Error('Handshake timeout')));req.on('error',reject);req.on('upgrade',(res,socket)=>resolve({status:res.statusCode,socket}));req.end();
 });
}
(async()=>{
 for(const n of [0,1,4,8,-1,NaN])assert.throws(()=>createRelay({maxEndpoints:n}),/capacities/);
 for(const limit of [2,3]){
  const relay=createRelay(limit===2?{port:0,log:()=>{}}:{port:0,maxEndpoints:3,log:()=>{}}),sockets=[];
  try{
   const port=await relay.listen();assert.equal((await upgrade(port,'http://example.invalid')).status,403);
   for(let i=0;i<limit;i++){const r=await upgrade(port);assert.equal(r.status,101);sockets.push(r.socket);}
   assert.equal((await upgrade(port)).status,503);
   console.log('NET4A-CAPACITY-PASS maxEndpoints='+limit+'; default origin policy and WebSocket endpoint limit preserved');
  }finally{sockets.forEach(s=>s.destroy());await relay.close();}
 }
})().catch(e=>{console.error(e);process.exitCode=1;});
