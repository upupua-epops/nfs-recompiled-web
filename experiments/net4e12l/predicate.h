#pragma once
// Runtime8-private scalar alternative approved in NET-4E12K; no native writes.
#include <array>
#include <cstdint>
namespace net4e2b::retirement {
using U=uint32_t;
struct Peer {U pointer=0,status=0,gate=0;bool mapped=false;};
struct Input {U count=0,current=0,hostGate=0,arenaLive=0;std::array<Peer,8> peers{};};
inline constexpr bool address(U p){return p>=0x7a22e8&&p-0x7a22e8<7*108&&(p-0x7a22e8)%108==0;}
inline constexpr bool completed(const Input& i){
 if(i.count!=3||i.current==0||i.current>=i.count||i.hostGate!=0)return false;
 for(U j=1;j<3;++j){if(!address(i.peers[j].pointer)||!i.peers[j].mapped)return false;
  for(U k=1;k<j;++k)if(i.peers[k].pointer==i.peers[j].pointer)return false;}
 const auto& survivor=i.peers[i.current];
 const U d=i.current==1?2:1;const auto& departed=i.peers[d];
 return survivor.gate==0&&survivor.status!=0&&departed.gate==1&&departed.status==0&&i.arenaLive+1u+1u==i.count;
}
}
