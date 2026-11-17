#pragma once
#include "../net4d5b/harness_observer.h"
// Harness-only passive witnesses. Every native-memory read occurs with VM held.
namespace net4e2a {
using U=uint32_t;
inline std::array<std::atomic<unsigned>,7> counts{};
inline void observe(win32::WinApplication* a,const x86::CPU& c,U pc){
 NFS2_ASSERT(a->executionContextHeld(c));
 constexpr U pcs[]={0x41d7e4,0x48f550,0x48fa10,0x4c65f3,0x4c6797,0x4c682d,0x4c56c7};
 for(unsigned j=0;j<7;++j)if(pc==pcs[j])++counts[j];
}
inline void sample(win32::WinApplication* a,const x86::CPU& c){
 NFS2_ASSERT(a->executionContextHeld(c));auto read=[&](U p){return U(a->getMemory<U>(p));};
 win32::Mutex* vm=a->getMemory<win32::Mutex*>(c.efs+8);win32::Mutex::AdmissionSnapshot ownership;const bool ok=vm->tryAdmissionSnapshot(ownership);
 std::printf("NET4D1B-E2A {\"clock128\":%u,\"inputWorker\":%u,\"inputEvent\":%u,\"timerRegistered\":%u,\"samples\":%u,\"consumer\":%u,\"producer\":%u,\"lastPauseCursor\":%u,\"pending\":%u,\"target\":%u,\"inputDisabled\":%u,\"credit\":%u,\"players\":%u,\"worldTicks\":%u,\"flag7d3698\":%u,\"mode\":%u,\"vmSampled\":%s,\"vmDepth\":%u,\"vmWaiting\":%u,\"counts\":[",read(0x79c1a4),read(0x7a3aac),read(0x5efdf0),read(0x5537a4),read(0x79c4ac),read(0x7d5714),read(0x7d5718),read(0x7d36cc),read(0x7d36c0),read(0x7d36c8),read(0x560108),read(0x560104),read(0x6fd514),read(0x7d3684),read(0x7d3698),read(0x6fd3b0),ok?"true":"false",ownership.depth,ownership.waiting);
 for(unsigned j=0;j<7;++j)std::printf("%s%u",j?",":"",counts[j].load());std::puts("]}");std::fflush(stdout);
}
}
