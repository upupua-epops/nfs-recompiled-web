#pragma once
// Observations of the original HOST9 -> reset -> HOST1 path. No guest writes.
#include "../net4e6/observe.h"
namespace net4e8 {
using U=uint32_t;
struct ChainFacts {bool epilogue=false,returned=false,resetEntered=false,resetReturned=false;};
inline constexpr bool complete(const ChainFacts& f){return f.epilogue&&f.returned&&f.resetEntered&&f.resetReturned;}
struct Predecessor {
 win32::WinApplication* app=nullptr;const x86::CPU* cpu=nullptr;U fs=0,outerFrame=0,stack=0;SDL_ThreadID owner=0;uint64_t pause=0;net4d3::Identity identity;ChainFacts facts;
};
inline thread_local Predecessor predecessor;
inline bool matches(const Predecessor& p,win32::WinApplication* a,const x86::CPU& c){return p.app==a&&p.cpu==&c&&p.fs==c.efs&&p.owner==SDL_GetCurrentThreadID()&&p.pause&&p.pause==net4e6::pauseEpoch;}
inline bool outerMatches(const Predecessor& p,win32::WinApplication* a,const x86::CPU& c){return matches(p,a,c)&&p.outerFrame==c.ebp&&p.stack==c.esp;}
inline void observeChain(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!a->executionContextHeld(c)||!net4d3::bound||net4d3::boundApp!=a)return;
 const U n=uint16_t(a->getMemory<uint16_t>(0x7a2276));if(n<=2||n>8)return;
 if(pc==0x4c4dc4){predecessor={};return;}
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;if(!host)return;
 if(pc==0x4c588d){
  predecessor={};if(!net4e6::pauseEpoch||c.eax!=20||c.edx!=9||c.esp<24||!net4e4::current||!net4e4::current->valid)return;
  predecessor.app=a;predecessor.cpu=&c;predecessor.fs=c.efs;predecessor.owner=SDL_GetCurrentThreadID();predecessor.pause=net4e6::pauseEpoch;
  predecessor.outerFrame=c.ebp;predecessor.stack=c.esp;predecessor.identity=net4d3::identity(a,true);return;
 }
 auto& p=predecessor;if(!matches(p,a,c))return;
 if(pc==0x4a6c38){
  if(c.ebp==p.stack-24&&win32::MemMap::containsRange(c.ebp-4,4)&&U(a->getMemory<U>(c.ebp-4))==9)
   p.facts.epilogue=c.esi==p.identity.count&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0;
  return;
 }
 if(pc==0x4c5892){p.facts.returned=outerMatches(p,a,c)&&p.facts.epilogue&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0;return;}
 if(pc==0x4c58a5){p.facts.resetEntered=outerMatches(p,a,c)&&p.facts.returned&&c.edx==1&&U(a->getMemory<U>(0x56010c))==0&&U(a->getMemory<U>(0x7d36c4))==0;return;}
 if(pc==0x4c58aa){p.facts.resetReturned=outerMatches(p,a,c)&&p.facts.resetEntered&&c.edx==1;return;}
}
}
