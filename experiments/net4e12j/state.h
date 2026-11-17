#pragma once
// Diagnostic state only: never authorizes admission or changes native counters.
namespace net4e12j {
using U=uint32_t;
inline uint64_t resetObservation=0,scopeSequence=0;
struct ScopeState {
 uint64_t ordinal=0,reset=0;bool first=false,later=false;U evaluatedArenaLive=0;
 win32::Mutex* evaluatedVm=nullptr;
 uint64_t callbacksAtEntry=0;std::array<uint64_t,8> publishedAtEntry{},consumedAtEntry{};
 void start(){ordinal=++scopeSequence;reset=resetObservation;callbacksAtEntry=net4e2b::callbacks8.load();
  for(U j=0;j<8;++j){publishedAtEntry[j]=net4e2b::ackPublished8[j].load();consumedAtEntry[j]=net4e2b::ackConsumed8[j].load();}}
 bool finished()const{return first&&later;}
 unsigned observation(bool connectionRejected,bool contenders){
  if(!connectionRejected)return 0;
  if(!first){first=true;later=contenders;return 1;}
  if(!later&&contenders){later=true;return 2;}return 0;
 }
};
inline void rejected(win32::WinApplication*,const x86::CPU&,U,const net4d3::Guards&,unsigned);
}
