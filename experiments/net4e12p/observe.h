#pragma once
#include "state.h"
#include "../net4e12n/observe.h"
namespace net4e12p {
inline void nativeSample(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!armed.load(std::memory_order_relaxed)||a!=application.load())return;
 // All these callsites ALREADY own VM; static original image data only.
 machine=uint16_t(a->getMemory<uint16_t>(0x7a2278));machines=uint16_t(a->getMemory<uint16_t>(0x7a2276));hostRole=uint16_t(a->getMemory<uint16_t>(0x7a22da));epoch=net4d3::epoch.load();
 NFS2_USE(c);const int t=threadSlot();if(t<0)return;
 threads[t].lanes[8].put({++sequence,now(),win32::pauseaudit::entry(),pc,1,0,
  U(a->getMemory<U>(0x79c1a4)),U(a->getMemory<U>(0x7d3684)),U(a->getMemory<U>(0x7d36a0)),U(a->getMemory<U>(0x560108)),U(a->getMemory<U>(0x7d36c0)),U(a->getMemory<U>(0x7d36c8)),U(a->getMemory<U>(0x7d36cc)),U(a->getMemory<U>(0x7d5714)),U(a->getMemory<U>(0x7d5718)),uint16_t(a->getMemory<uint16_t>(0x7a22dc)),uint16_t(a->getMemory<uint16_t>(0x7a229c)),U(a->getMemory<U>(0x7d3680)),machines.load(),machine.load()});
}
inline void timer(win32::WinApplication* a,const x86::CPU& c,U pc){nativeSample(a,c,pc);}
class Scope {
 win32::WinApplication* app;const x86::CPU* cpu;U pc,lane;bool observed=false;
public:
 Scope(win32::WinApplication* a,const x86::CPU& c,U p,U l):app(a),cpu(&c),pc(p),lane(l){
  if(!enabled.load()||a!=application.load())return;
  if(pc==0x4c48d0)arm(); // Original world entry; remote machines need no synthetic Esc.
  if(pc==0x4c55a0&&(c.eax||U(a->getMemory<U>(0x7d36c0)))){arm();bool no=false;if(triggerClaimed.compare_exchange_strong(no,true))firstTrigger.put({++sequence,now(),win32::pauseaudit::entry(),pc,1,0,U(c.eax),U(c.edx),U(c.ebx),U(c.ecx),U(c.esi),U(c.edi),U(c.ebp),U(c.esp),0,0,0,0,0,0});}
  if(!armed.load())return;observed=true;note(1);if(pc==0x4c48d0||pc==0x4c55a0||pc==0x4c566d||pc==0x4a6a10)nativeSample(a,c,pc);
 }
 void note(U stage){const auto& c=*cpu;
  if(pc==0x4c566d&&stage==1&&U(c.edx)==U(c.ebp)-12&&c.ebx==12){
   // Original audited caller has just written this live stack buffer.
   record(lane,pc,stage,0,U(c.eax),U(c.edx),U(c.ebx),U(aGet<U>(c.edx)),U(aGet<U>(c.edx+4)),U(aGet<U>(c.edx+8)),U(c.ebp),U(c.esp));
  }else record(lane,pc,stage,0,U(c.eax),U(c.edx),U(c.ebx),U(c.ecx),U(c.esi),U(c.edi),U(c.ebp),U(c.esp),c.terminate);
 }
 template<class T>T aGet(U p){return app->getMemory<T>(p);}
 ~Scope(){if(observed)note(cpu->terminate?3:2);}
 Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
};
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc,U lane,U stage){if(enabled.load()&&armed.load()&&a==application.load())record(lane,pc,stage,0,U(c.eax),U(c.edx),U(c.ebx),U(c.ecx),U(c.esi),U(c.edi),U(c.ebp),U(c.esp));}
inline void priorCheckpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 checkpoint(a,c,pc,9,1);net4e12n::checkpoint(a,c,pc);checkpoint(a,c,pc,9,2);
}
class Session {Installation installation;public:explicit Session(win32::WinApplication* a):installation(a){win32::nativewaitaudit::cpuHook=timer;}};
inline const char* diagnosticSnapshot(){static thread_local std::string value;value=net4e12n::diagnosticSnapshot();if(!value.empty()&&value.back()=='}'){value.pop_back();value+=",\"net4e12p\":"+snapshot()+"}";}return value.c_str();}
}
