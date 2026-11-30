#include "server-1b/ipx17d_traffic_probe.h"
#include <cassert>
#include <cstdio>
namespace ipx16b {
uint32_t liveSlotMap(win32::WinApplication*) { return slotMapStorage; }
unsigned lobbyCapacity(win32::WinApplication*) { return legacyMachines; }
bool dedicatedLobbyCapacity(win32::WinApplication*) { return false; }
}
int main() {
 win32::WinApplication app; x86::CPU cpu{};cpu.ebp=0x900000;
 const auto put=[&](unsigned a,unsigned n){app.getMemory<uint32_t>(a)=n;};
 for(unsigned role:{5u,11u,36u,128u,129u,137u,18u,146u}) {
  constexpr uint32_t car=0xa00000;
  app.getMemory<uint8_t>(car+0x200)=role;
  assert(ipx17d::trafficActor(&app,car)==(role==18||role==146));
 }
 unsigned cases=0;
 for(unsigned localMode:{0u,1u}) for(unsigned mode:{0u,1u,2u,3u}) for(int level=0;level<5;++level) {
  put(0x6fd3b0,localMode);put(0x7a22e0,0);put(0x6fd3b8,mode);
  ipx17d::offlineTrafficLevel.store(level);put(0x6fd4e8,level?1:0);
  ipx17d::applyOfflineTrafficOption(&app);
  const auto expected=netipx1::lobby_options::trafficPools[level];
  assert(app.getMemory<uint32_t>(0x6fd4e8)==unsigned(expected==0));
  for(unsigned track=0;track<9;++track) {
   cpu.eax=0x56ef80+32*track;cpu.edx=0;cpu.ebx=0;cpu.ecx=0x55;cpu.flags.eflags=0x246;
   ipx17d::applyOfflineChampionshipTrafficParameters(&app,cpu);
   constexpr unsigned caps[]={8,6,9,5,7,6,5,5,12},intervals[]={40,120,80,100,40,120,80,80,20};
   const bool enabled=level&&(mode==1||mode==2);
   assert(cpu.edx==(enabled?caps[track]:0)&&cpu.ebx==(enabled?intervals[track]:0));
   assert(cpu.ecx==0x55&&cpu.eax==0x56ef80+32*track&&cpu.flags.eflags==0x246);
   cpu.edx=1;cpu.ebx=100; // native conditional Rocky Pass override stays original
   ipx17d::applyOfflineChampionshipTrafficParameters(&app,cpu);
   assert(cpu.edx==1&&cpu.ebx==100);
  }
  put(0x6fd518,1);put(0x6fd51c,1);put(0x6fd520,6);put(0x6fd524,3);
  if(mode==3) {
   ipx17d::applyPursuitPopulation(&app,cpu);
   assert(app.getMemory<uint32_t>(0x6fd528)==expected);
   assert(app.getMemory<uint32_t>(0x6fd520)==6&&app.getMemory<uint32_t>(0x6fd524)==3);
  } else if(mode==0) {
   put(cpu.ebp-4,7);cpu.edx=123;ipx17d::applyTrafficConstructorLimit(&app,cpu);
   assert(cpu.edx==expected);assert(app.getMemory<uint32_t>(0x6fd520)==6);
  } else {
   put(0x6fd51c,0);put(0x6fd524,0);put(0x6fd528,0);put(0x6fd510,7);
   cpu.esp=0x880000;cpu.eax=0x123;cpu.edx=0x234;cpu.flags.eflags=0x246;cpu.ip=0x474cec;
   unsigned calls=0;
   put(ipx17d::configRows+6*ipx17d::configStride+0x18,0xabcdef);
   ipx17d::appendOfflineChampionshipTraffic(&app,cpu,[&](win32::WinApplication*,x86::CPU& c){
    assert(c.edx==7+calls&&c.eax==ipx17d::configRows+(7+calls)*ipx17d::configStride);
    assert(c.esp==0x880000-4);++calls;
    put(c.eax+0x18,4);c.eax=99;c.edx=88;c.flags.eflags=0;c.ip=0x473abb;c.esp+=4;
   });
   assert(calls==expected&&app.getMemory<uint32_t>(0x6fd510)==7+expected);
   assert(app.getMemory<uint32_t>(0x6fd528)==expected&&app.getMemory<uint32_t>(0x6fd520)==6);
   assert(app.getMemory<uint32_t>(ipx17d::configRows+6*ipx17d::configStride+0x18)==0xabcdef);
   assert(cpu.eax==0x123&&cpu.edx==0x234&&cpu.flags.eflags==0x246&&cpu.ip==0x474cec&&cpu.esp==0x880000);
  }
  ++cases;
 }
 ipx17d::offlineTrafficLevel.store(-1);assert(!ipx17d::offlineTrafficPool(&app));
 ipx17d::offlineTrafficLevel.store(4);
 for(unsigned networkMode:{2u,3u,4u}) {put(0x6fd3b0,networkMode);assert(!ipx17d::offlineTrafficPool(&app));}
 put(0x6fd3b0,0);put(0x7a22e0,3);assert(!ipx17d::offlineTrafficPool(&app));
 std::printf("PASS %u local mode/traffic cases; native AI counts intact; no offline override in IPX\n",cases);
}
