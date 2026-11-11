#pragma once
#include "guest.h"
#include "lobby_audit.h"
#include <lib/mutex.h>
#include <lib/pauseaudit.h>
#include <SDL3/SDL.h>
#include <array>
#include <atomic>
#include <deque>
#include <mutex>
#include <sstream>

namespace net1::transition {
struct Thread { std::atomic<uint64_t> host{0},samples{0},polls{0};std::atomic<uint32_t> entry{0};std::string latest; };
inline std::array<Thread,16> threads;
inline std::mutex gate;
inline std::deque<std::string> events;
inline std::deque<std::string> phase1Milestones; // First 32 survive later event-ring turnover.
inline uint64_t phase1MilestonesOmitted=0;
inline std::deque<std::string> resourceSyncMilestones; // First 32, independent of phase 1.
inline uint64_t resourceSyncMilestonesOmitted=0;
inline std::atomic<uint64_t> drops{0},invalid{0};
inline std::array<std::atomic<uint64_t>,19> dispatch{};
inline std::atomic<bool> enabled{false};
inline std::array<std::atomic<uint64_t>,2> phase1Handoffs{}; // Host, client; no guest state.
inline std::atomic<uint64_t> phase1RecursiveSkips{0};
inline std::atomic<uint64_t> hostAck15Handoffs{0},hostAck15RecursiveSkips{0};
inline uint64_t sequence=0;
inline Thread* slot(){
 static thread_local Thread* p=nullptr;if(p)return p;
 const uint64_t host=SDL_GetCurrentThreadID();
 for(auto& s:threads){uint64_t zero=0;if(s.host.compare_exchange_strong(zero,host)){s.entry=win32::pauseaudit::entry();return p=&s;}}
 ++drops;return nullptr;
}
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,uint32_t pc){
 enabled=true;auto* s=slot();if(!s)return;
 const bool loop=pc==0x4a6ab0||pc==0x4a6b87;
 const bool network=pc==0x4f6a1e||pc==0x4f6a23||pc==0x4f6640||pc==0x4f667f||pc==0x4f676e;
 static thread_local uint64_t loops=0;
 static thread_local uint64_t networkHits=0;
 static thread_local double last=-1000;
 if(loop){++loops;if((loops&16383)!=1)return;}
 if(network){++networkHits;if((networkHits&127)!=1)return;}
 const double now=emscripten_get_now();if((loop||network)&&now-last<200)return;if(loop||network)last=now;
 if(!a->executionContextHeld(c)){++invalid;return;}
 auto word=[&](uint32_t p){return uint16_t(a->getMemory<uint16_t>(p));};
 auto dword=[&](uint32_t p){return uint32_t(a->getMemory<uint32_t>(p));};
 std::ostringstream o;o.precision(15);o<<"{\"ms\":"<<now<<",\"host\":"<<s->host.load()<<",\"entry\":"<<s->entry.load()
  <<",\"pc\":"<<pc<<",\"registersEaxEdxEbxEbpEsp\":["<<c.eax<<','<<c.edx<<','<<c.ebx<<','<<c.ebp<<','<<c.esp<<"]"
  <<",\"registersEcxEsiEdi\":["<<c.ecx<<','<<c.esi<<','<<c.edi<<"]"
  <<",\"phase\":"<<dword(0x7a22e0)<<",\"hostRole\":"<<word(0x7a22da)<<",\"cancelled\":"<<word(0x7a22dc)
  <<",\"nativeClock79c1a4\":"<<dword(0x79c1a4)<<",\"barrierRequest229c\":"<<word(0x7a229c)
  <<",\"playerDirty229a\":"<<word(0x7a229a)<<",\"readyConfig\":"<<dword(0x6fd508)<<",\"pendingNativeCallbacks\":"<<dword(0x7a01ec);
 if((loop||pc==0x4a6c38)&&c.ebp>=4&&win32::MemMap::containsRange(c.ebp-4,4))o<<",\"expectedBarrier\":"<<dword(c.ebp-4)<<",\"deadline\":"<<c.edi;
 o<<",\"acks22ba\":[";for(unsigned i=0;i<8;++i){if(i)o<<',';o<<word(0x7a22ba+i*2);}o<<"],\"gates22ca\":[";
 for(unsigned i=0;i<8;++i){if(i)o<<',';o<<word(0x7a22ca+i*2);}o<<']';
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot meta;
 if(vm->tryAdmissionSnapshot(meta))o<<",\"vm\":{\"owner\":"<<meta.ownerHost<<",\"entry\":"<<meta.ownerEntry
   <<",\"depth\":"<<meta.depth<<",\"waiting\":"<<meta.waiting<<",\"holdMs\":"<<meta.holdMs<<'}';
 else o<<",\"vmMetadataBusy\":true";
 if(pc==0x4a645e&&c.ecx<19)++dispatch[c.ecx];
 unsigned payloadBarrier=0;
 if(pc==0x4a60e0||pc==0x4a6c40){
  if(win32::MemMap::containsRange(c.edx,4)){
   const uint8_t* p=&a->getMemory<uint8_t>(c.edx);
   if(p[0]==4){payloadBarrier=lobby::le(p+2,2);o<<",\"type4Raw\":\""<<lobby::hex(p,4)<<"\",\"barrierWord\":"<<payloadBarrier;}
  }
 }
 o<<'}';std::unique_lock<std::mutex> lock(gate,std::try_to_lock);if(!lock.owns_lock()){++drops;return;}
 s->latest=o.str();++s->samples;s->polls=loops;
 const bool phase1Published=(pc==0x4a6ccd&&word(0x7a229c)==1)||
  (pc==0x4a6c8b&&c.edx<16&&word(0x7a22ba+c.edx)==1);
 const bool phase1Returned=pc==0x4a6c38&&c.ebp>=4&&win32::MemMap::containsRange(c.ebp-4,4)&&dword(c.ebp-4)==1;
 if(phase1Published||phase1Returned||pc==0x49acc5||pc==0x49acd0||pc==0x49acef||pc==0x4c55a0){
  if(phase1Milestones.size()<32)phase1Milestones.push_back(s->latest);else ++phase1MilestonesOmitted;
 }
 auto resourcePhase=[](unsigned phase){return phase==15||phase==16;};
 const bool resourcePublication=(pc==0x4a6ccd&&resourcePhase(word(0x7a229c)))||
  (pc==0x4a6c8b&&c.edx<16&&resourcePhase(word(0x7a22ba+c.edx)));
 const bool resourceReturn=pc==0x4a6c38&&c.ebp>=4&&win32::MemMap::containsRange(c.ebp-4,4)&&resourcePhase(dword(c.ebp-4));
 if(resourcePhase(payloadBarrier)||resourcePublication||resourceReturn||
    (pc==0x4a6a10&&resourcePhase(c.edx))||pc==0x49bc70||pc==0x49acea||pc==0x49acef){
  if(resourceSyncMilestones.size()<32)resourceSyncMilestones.push_back(s->latest);else ++resourceSyncMilestonesOmitted;
 }
 if(!loop){if(events.size()==64)events.pop_front();events.push_back(s->latest);++sequence;}
}
inline const char* snapshot(){
 static std::string result;std::unique_lock<std::mutex> lock(gate,std::try_to_lock);
 if(!lock.owns_lock())return "{\"schema\":1,\"busy\":true}";
 std::ostringstream o;o.precision(15);o<<"{\"schema\":1,\"nowMs\":"<<emscripten_get_now()<<",\"enabled\":"<<(enabled?"true":"false")
  <<",\"drops\":"<<drops.load()<<",\"invalid\":"<<invalid.load()<<",\"sequence\":"<<sequence
  <<",\"phase1HandoffsHostClient\":["<<phase1Handoffs[0].load()<<','<<phase1Handoffs[1].load()<<"],\"phase1RecursiveSkips\":"<<phase1RecursiveSkips.load()
  <<",\"hostAck15Handoffs\":"<<hostAck15Handoffs.load()<<",\"hostAck15RecursiveSkips\":"<<hostAck15RecursiveSkips.load()
  <<",\"pollSampling\":\"barrier visits inspected 1/16384; network PCs 1/128; at most 5Hz per sampled thread; loop count exact at publication, not API invocations; elapsed includes waits, not CPU/GPU time\",\"threads\":[";
 bool first=true;for(auto& t:threads){if(t.latest.empty())continue;if(!first)o<<',';first=false;
  o<<"{\"samples\":"<<t.samples.load()<<",\"pollsAtPublication\":"<<t.polls.load()<<",\"latest\":"<<t.latest<<'}';}
 o<<"],\"dispatchKinds\":[";for(unsigned i=0;i<19;++i){if(i)o<<',';o<<dispatch[i].load();}
 o<<"],\"events\":[";first=true;for(auto& e:events){if(!first)o<<',';first=false;o<<e;}
 o<<"],\"phase1MilestonesOmitted\":"<<phase1MilestonesOmitted<<",\"phase1Milestones\":[";
 first=true;for(auto& e:phase1Milestones){if(!first)o<<',';first=false;o<<e;}
 o<<"],\"resourceSyncMilestonesOmitted\":"<<resourceSyncMilestonesOmitted<<",\"resourceSyncMilestones\":[";
 first=true;for(auto& e:resourceSyncMilestones){if(!first)o<<',';first=false;o<<e;}o<<"],\"transport\":"<<receiveSnapshot()<<'}';
 result=o.str();return result.c_str();
}
}
