#pragma once
// Harness-only independent native witnesses; real original memory is never written.
#include "admission.h"
namespace net4d5btest {
using U=uint32_t;
inline std::array<std::atomic<unsigned>,36> calls{},returns{},callbacks{},requests{},replies{};
inline std::array<std::array<std::atomic<unsigned>,8>,36> published{},consumed{};
inline std::atomic<U> configBytes{0},configChunks{0},configCursor{0},configHash{0},inputCredit{0},inputEnabled{0};
inline std::array<std::atomic<uint8_t>,2192> configData{};
inline std::atomic<bool> configCaptured{false};
inline std::string configHex(){std::string value;if(!configCaptured)return value;constexpr char hex[]="0123456789abcdef";for(const auto& b:configData){const U v=b.load();value+=hex[v>>4];value+=hex[v&15];}return value;}
inline thread_local U clearPhase=0,clearPeer=0;
inline U hash(win32::WinApplication* a,U p,U n){U h=2166136261u;for(U i=0;i<n;++i)h=(h^uint8_t(a->getMemory<uint8_t>(p+i)))*16777619u;return h;}
inline void checkpoint(win32::WinApplication* a,const x86::CPU& c,U pc){
 net4d5b::checkpoint(a,c,pc);if(!a->executionContextHeld(c))return;
 if(pc==0x4a6a10){if(c.edx<36)++calls[c.edx];return;}
 if(pc==0x4a6c40){if(win32::MemMap::containsRange(c.edx,4)&&uint8_t(a->getMemory<uint8_t>(c.edx))==4){const U p=uint16_t(a->getMemory<uint16_t>(c.edx+2));if(p<36)++callbacks[p];}return;}
 if(pc==0x4a6c8b&&c.edx>0&&c.edx<16&&!(c.edx&1)){const U p=uint16_t(a->getMemory<uint16_t>(0x7a22ba+c.edx));if(p<36)++published[p][c.edx/2];return;}
 if(pc==0x4c6080){if(c.ebx>0){++configChunks;configBytes+=c.ebx-1;}return;}
 if(pc==0x4c60b2){configCursor=a->getMemory<U>(0x7d36d0);return;}
 if(pc==0x4c5fa3){configHash=hash(a,0x6fd39c,0x890);configCaptured=false;for(U i=0;i<0x890;++i)configData[i]=uint8_t(a->getMemory<uint8_t>(0x6fd39c+i));configCaptured=true;return;}
 if(pc==0x4c64cd){inputCredit=a->getMemory<U>(0x560104);return;}
 if(pc==0x4c64d3){inputEnabled=a->getMemory<U>(0x560108);return;}
 if(c.ebp<8||!win32::MemMap::containsRange(c.ebp-8,28))return;
 const U p=a->getMemory<U>(c.ebp-4);if(p>=36)return;
 if(pc==0x4a6b60){clearPhase=p;clearPeer=c.esi;}
 if(pc==0x4a6b67&&p==clearPhase&&clearPeer>0&&clearPeer<8){NFS2_ASSERT(uint16_t(a->getMemory<uint16_t>(0x7a22ba+2*clearPeer))==0);++consumed[p][clearPeer];clearPhase=clearPeer=0;}
 if(pc==0x4a6c19&&!uint16_t(a->getMemory<uint16_t>(0x7a229c)))++requests[p];
 if(pc==0x4a6c33)++replies[p];
 if(pc==0x4a6c38)++returns[p];
}
inline const char* snapshot(){static std::string result;std::ostringstream o;o<<"{\"scope\":\"passive-native-component-only\",\"phases\":[";
 for(U p=0;p<36;++p){if(p)o<<',';o<<"{\"phase\":"<<p<<",\"calls\":"<<calls[p]<<",\"returns\":"<<returns[p]<<",\"callbacks\":"<<callbacks[p]<<",\"requests\":"<<requests[p]<<",\"replies\":"<<replies[p]<<",\"published\":[";
  for(U j=0;j<8;++j){if(j)o<<',';o<<published[p][j];}o<<"],\"consumed\":[";for(U j=0;j<8;++j){if(j)o<<',';o<<consumed[p][j];}o<<"]}";}
 o<<"],\"configBytes\":"<<configBytes<<",\"configChunks\":"<<configChunks<<",\"configCursor\":"<<configCursor<<",\"configHashBeforeLocalRestore\":"<<configHash<<",\"configHexBeforeLocalRestore\":\""<<configHex()<<"\",\"inputCredit\":"<<inputCredit<<",\"inputEnabledAfterReturn\":"<<inputEnabled<<'}';result=o.str();return result.c_str();}
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* net4d5btest_snapshot(){return net4d5btest::snapshot();}
