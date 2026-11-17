#pragma once
#include "trace.h"
namespace net4e8 {
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4e6::checkpoint(a,c,pc);observeChain(a,c,pc);
 if(!a->executionContextHeld(c)||!net4d3::bound||net4d3::boundApp!=a||!net4e4::watched)return;
 const U n=uint16_t(a->getMemory<uint16_t>(0x7a2276));if(n<=2||n>8||!uint16_t(a->getMemory<uint16_t>(0x7a22da)))return;
 if(pc==0x4c58b4)trace(a,c,"HOST1-call-return",pc,0,0);
}
inline bool pendingAdmission(win32::WinApplication* a,const x86::CPU& c,U pc){if(net4e4::watched&&net4e4::firstWaitFrame!=c.ebp)checkpoint(a,c,pc);return admit(a,c,pc);}
inline const char* diagnosticSnapshot(){static thread_local std::string value;value=net4e6::diagnosticSnapshot();if(value.empty()||value.back()!='}')return value.c_str();value.pop_back();value+=",\"net4e8\":";value+=snapshot();value+='}';return value.c_str();}
}
