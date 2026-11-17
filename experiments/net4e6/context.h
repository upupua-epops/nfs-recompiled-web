#pragma once
// Facts observed on the original CLIENT9 -> reset -> CLIENT1 path; no guest writes.
#include "../net4e4/observe.h"
namespace net4e6 {
using U=uint32_t;
inline constexpr bool arguments(U site,U timeout,U phase,U count,bool host){return site==0x4c5a0c&&timeout==20&&phase==1&&count>2&&count<=8&&!host;}
struct ChainFacts {bool consumed=false,replied=false,epilogue=false,returned=false,resetEntered=false,resetReturned=false;};
inline constexpr bool complete(const ChainFacts& f){return f.consumed&&f.replied&&f.epilogue&&f.returned&&f.resetEntered&&f.resetReturned;}
struct Predecessor {
 win32::WinApplication* app=nullptr;const x86::CPU* cpu=nullptr;U fs=0,outerFrame=0,stack=0;SDL_ThreadID owner=0;uint64_t pause=0;net4d3::Identity identity;ChainFacts facts;
};
inline uint64_t pauseEpoch=0; // VM-owned; observation epoch, never an EA phase/state.
inline thread_local Predecessor predecessor;
inline bool matches(const Predecessor& p,win32::WinApplication* a,const x86::CPU& c){return p.app==a&&p.cpu==&c&&p.fs==c.efs&&p.owner==SDL_GetCurrentThreadID()&&p.pause&&p.pause==pauseEpoch;}
inline bool outerMatches(const Predecessor& p,win32::WinApplication* a,const x86::CPU& c){return matches(p,a,c)&&p.outerFrame==c.ebp&&p.stack==c.esp;}
inline void observeChain(win32::WinApplication* a,const x86::CPU& c,U pc){
 if(!a->executionContextHeld(c)||!net4d3::bound||net4d3::boundApp!=a)return;
 const U n=uint16_t(a->getMemory<uint16_t>(0x7a2276));if(n<=2||n>8)return;
 if(pc==0x4c4dc4){++pauseEpoch;predecessor={};return;}
 const bool host=uint16_t(a->getMemory<uint16_t>(0x7a22da))!=0;if(host)return;
 if(pc==0x4c59f0){
  predecessor={};if(!pauseEpoch||c.eax!=20||c.edx!=9||c.esp<24||!net1::barriers::current)return;
  predecessor.app=a;predecessor.cpu=&c;predecessor.fs=c.efs;predecessor.owner=SDL_GetCurrentThreadID();predecessor.pause=pauseEpoch;
  predecessor.outerFrame=c.ebp;predecessor.stack=c.esp;predecessor.identity=net4d3::identity(a,false);return;
 }
 auto& p=predecessor;if(!matches(p,a,c))return;
 if(pc==0x4c59f5){p.facts.returned=outerMatches(p,a,c)&&p.facts.consumed&&p.facts.replied&&p.facts.epilogue&&uint16_t(a->getMemory<uint16_t>(0x7a22dc))==0;return;}
 if(pc==0x4c5a02){p.facts.resetEntered=outerMatches(p,a,c)&&p.facts.returned&&c.edx==1&&U(a->getMemory<U>(0x56010c))==0;return;}
 if(pc==0x4c5a07){p.facts.resetReturned=outerMatches(p,a,c)&&p.facts.resetEntered&&c.edx==1;return;}
 if(c.ebp!=p.stack-24||!win32::MemMap::containsRange(c.ebp-4,4)||U(a->getMemory<U>(c.ebp-4))!=9)return;
 if(pc==0x4a6c19)p.facts.consumed=uint16_t(a->getMemory<uint16_t>(0x7a229c))==0;
 if(pc==0x4a6c33&&p.facts.consumed)p.facts.replied=true;
 if(pc==0x4a6c38&&p.facts.replied)p.facts.epilogue=true;
}
}
