#pragma once
#include "trace.h"
namespace net4e6 {
struct Callback {bool active=false;U peer=0,connection=0;};inline thread_local Callback callback;
inline thread_local U clearingPeer=0,clearingFrame=0;
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4e4::checkpoint(a,c,pc);observeChain(a,c,pc);
 if(!a->executionContextHeld(c)||!net4d3::bound||net4d3::boundApp!=a||!net4e4::watched)return;
 const U n=uint16_t(a->getMemory<uint16_t>(0x7a2276));if(n<=2||n>8)return;
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;
 if(pc==0x4a6c40){callback={};if(!win32::MemMap::containsRange(c.edx,4)||uint8_t(a->getMemory<uint8_t>(c.edx))!=4||uint16_t(a->getMemory<uint16_t>(c.edx+2))!=1)return;
  U peer=0;if(host){const auto id=net4d3::identity(a,true);peer=0xffffffff;for(U j=1;j<id.count;++j)if(id.peers[j]==c.eax)peer=j;}
  callback={true,peer,U(c.eax)};++callbacks1;trace(a,c,"EA1-callback-enter",pc,peer,c.eax);return;}
 if(pc==0x4a6ccd&&callback.active){++requests1;trace(a,c,"EA1-request-published",pc,callback.peer,callback.connection);return;}
 if(pc==0x4a6c8b&&callback.active){if(callback.peer<8)++ackPublished1[callback.peer];trace(a,c,"EA1-ACK-published",pc,callback.peer,callback.connection);return;}
 if(pc==0x4a6cdd&&callback.active){trace(a,c,"EA1-callback-exit",pc,callback.peer,callback.connection);callback={};return;}
 if(pc==0x4c5a11){trace(a,c,"CLIENT1-call-return",pc);return;}
 if(pc==0x4c4c37){trace(a,c,"native-resume-flags-cleared",pc);return;}
 if(c.ebp<8||!win32::MemMap::containsRange(c.ebp-8,28)||U(a->getMemory<U>(c.ebp-4))!=1)return;
 const U peer=host?U(c.esi):0,conn=host&&peer>0&&peer<n?U(a->getMemory<U>(0x7a21f0+4*peer)):0x7a22e8;
 if(pc==0x4a6b60&&host){clearingPeer=peer;clearingFrame=c.ebp;}
 if(pc==0x4a6b67&&host&&clearingFrame==c.ebp&&clearingPeer>0&&clearingPeer<8){++ackConsumed1[clearingPeer];trace(a,c,"EA1-ACK-consumed",pc,clearingPeer,conn);clearingPeer=clearingFrame=0;return;}
 if(pc==0x4a6c19&&!host){++consumed1;trace(a,c,"EA1-request-consumed",pc,peer,conn);return;}
 if(pc==0x4a6c33&&!host){++replies1;trace(a,c,"EA1-original-reply-send-call",pc,peer,conn);return;}
 if(pc==0x4a6c38){++returns1;trace(a,c,"EA1-native-epilogue",pc,peer,conn);}
}
inline bool pendingAdmission(win32::WinApplication* a,const x86::CPU& c,U pc){if(net4e4::watched&&net4e4::firstWaitFrame!=c.ebp)net4e4::checkpoint(a,c,pc);return admit(a,c,pc);}
inline void milestone(win32::WinApplication* a,const x86::CPU& c,U pc){net4e4::milestone(a,c,pc);}
inline const char* diagnosticSnapshot(){static thread_local std::string value;value=net4e4::diagnosticSnapshot();if(value.empty()||value.back()!='}')return value.c_str();value.pop_back();value+=",\"net4e6\":";value+=snapshot();value+='}';return value.c_str();}
}
