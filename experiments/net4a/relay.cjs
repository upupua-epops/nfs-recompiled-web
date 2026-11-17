'use strict';
// Separate transport experiment; never replaces running NET-1/NET-3 relays.
const {createRelay}=require('../net1/relay.cjs');
if(require.main===module)createRelay({port:8004,maxEndpoints:3}).listen()
 .then(port=>console.log('[net4a-relay] ws://127.0.0.1:'+port+'/net1; HOST + two CLIENT transports; native three-machine VM admission NOT enabled'))
 .catch(error=>{console.error(error);process.exitCode=1;});
