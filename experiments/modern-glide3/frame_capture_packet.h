#pragma once
#include "draw_contract.h"
#include <atomic>
#include <array>
#include <cstring>
namespace driver_glide3::frame_capture {
inline std::atomic<unsigned> phase{0}; // 0 idle,1 request,2 record,3 GPU pending,4 region discovery
inline uint32_t nativeEntry=0,nativeCall=0,primitive=0,culled=0,stored=0;
struct Rejected {std::array<uint32_t,10> info;std::array<GPUVertex,3> vertices;};
static_assert(sizeof(Rejected)==160);
inline std::array<Rejected,256> rejected;
inline bool recording(){return phase.load(std::memory_order_relaxed)==2;}
inline void native(uint32_t entry){if(phase.load(std::memory_order_relaxed)){nativeEntry=entry;if(entry)++nativeCall;}}
inline void reset(){nativeEntry=nativeCall=primitive=culled=stored=0;}
template<size_t N> struct Packet {
    std::array<GPUVertex,N> vertices;
    std::array<uint32_t,8> metadata;
};
static_assert(sizeof(Packet<3>)==152 && offsetof(Packet<3>,metadata)==120);
template<size_t N> inline Packet<N> packet(const std::array<GPUVertex,N>& v,const DrawState& state,uint32_t source){
    return {v,{0x4e465343,1,nativeEntry,nativeCall,primitive,uint32_t(*state.renderBuffer),source,uint32_t(N)}};
}
template<size_t N> inline void attempt(const std::array<GPUVertex,N>& v,const DrawState& s,uint32_t source,bool rejectedByCPU){
    ++primitive;if(!rejectedByCPU)return;++culled;
    if constexpr(N==3)if(stored<rejected.size())rejected[stored++]={{nativeEntry,nativeCall,primitive,uint32_t(*s.renderBuffer),uint32_t(*s.cull),(*s.clip)[0],(*s.clip)[1],(*s.clip)[2],(*s.clip)[3],source},v};
}
void boundary(int context,int width,int height,bool raceActive);
}
