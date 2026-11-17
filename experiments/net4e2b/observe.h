#pragma once
#include "admission.h"
namespace net4e2b {
struct Callback {bool active=false;U phase=0,peer=0,connection=0;};inline thread_local Callback callback;
inline thread_local U consumingPhase=0,consumingPeer=0;
inline bool awaitWorld=false;
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d5b::checkpoint(a,c,pc);
 if(!a->executionContextHeld(c)||!net4d3::bound||net4d3::boundApp!=a)return;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 const U count=uint16_t(a->getMemory<uint16_t>(0x7a2276));if(count<=2||count>8)return;
 if(pc==0x4a6c40){
  callback={};if(!win32::MemMap::containsRange(c.edx,4)||uint8_t(a->getMemory<uint8_t>(c.edx))!=4)return;
  const U phase=uint16_t(a->getMemory<uint16_t>(c.edx+2));if(phase!=8&&!(watched&&(phase==9||phase==1)))return;
  if(phase==8){watched=true;++callbacks8;}U peer=0;if(host){const auto id=net4d3::identity(a,true);peer=0xffffffff;for(U j=1;j<id.count;++j)if(id.peers[j]==c.eax)peer=j;}
  callback={true,phase,peer,U(c.eax)};trace(a,c,"EA-type4-callback-enter",pc,peer,c.eax,phase);return;
 }
 if(pc==0x4a6ccd&&callback.active){if(callback.phase==8)++requests8;trace(a,c,"EA-request-published",pc,callback.peer,callback.connection,callback.phase);return;}
 if(pc==0x4a6c8b&&callback.active){if(callback.phase==8&&callback.peer<8)++ackPublished8[callback.peer];trace(a,c,"EA-ACK-published",pc,callback.peer,callback.connection,callback.phase);return;}
 if(pc==0x4a6cdd&&callback.active){if(callback.phase==8)++callbackExits8;trace(a,c,"EA-type4-callback-exit",pc,callback.peer,callback.connection,callback.phase);callback={};return;}
 if(!watched)return;
 if(pc==0x4c4dc4){trace(a,c,"native-pause-activated",pc);return;}
 if(pc==0x4c4c37){awaitWorld=true;trace(a,c,"native-resume-flags-cleared",pc,0,0,1);return;}
 if(pc==0x4c48d0){if(awaitWorld){awaitWorld=false;trace(a,c,"native-world-after-resume",pc,0,0,1);}return;}
 for(U site:{0x4c588du,0x4c59f0u,0x4c58afu,0x4c5a0cu})if(pc==site||pc==site+5){trace(a,c,pc==site?"Continue-native-call":"Continue-native-call-return",pc,0,0,(site==0x4c588d||site==0x4c59f0)?9:1);return;}
 if(c.ebp<8||!win32::MemMap::containsRange(c.ebp-8,28))return;
 const U phase=a->getMemory<U>(c.ebp-4);if(phase!=8&&phase!=9&&phase!=1)return;
 const U peer=host?U(c.esi):0;const U conn=host&&peer>0&&peer<count?U(a->getMemory<U>(0x7a21f0+peer*4)):0x7a22e8;
 if(pc==0x4a6b60){consumingPhase=phase;consumingPeer=peer;}
 if(pc==0x4a6b67&&consumingPhase==phase){if(phase==8&&consumingPeer<8)++ackConsumed8[consumingPeer];trace(a,c,"EA-ACK-consumed",pc,consumingPeer,conn,phase);consumingPhase=0;return;}
 if(pc==0x4a6c19){if(phase==8)++consumedRequests8;trace(a,c,"EA-request-consumed",pc,peer,conn,phase);return;}
 if(pc==0x4a6c33){if(phase==8)++replyCalls8;trace(a,c,"EA-original-reply-send-call",pc,peer,conn,phase);return;}
 if(pc==0x4a6c38){if(phase==8)++epilogues8;trace(a,c,"EA-barrier-epilogue",pc,peer,conn,phase);return;}
 for(U p:{0x4a6b13u,0x4a6af9u,0x4a6ad8u,0x4a6bd5u,0x4a6bb2u})if(pc==p){trace(a,c,"native-timeout-inactive-or-cancel",pc,peer,conn,phase);return;}
}
inline void milestone(win32::WinApplication* a,const x86::CPU& c,U pc){net4d5b::milestone(a,c,pc);checkpoint(a,c,pc);}
}
