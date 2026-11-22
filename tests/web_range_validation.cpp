// Synthetic mappings only; never executes NFS or a graphics driver.
#include <lib/winapp.h>
#include <lib/memmap.h>
#include <lib/webperformance.h>
#include <SDL3/SDL.h>
#include <emscripten/emscripten.h>
#include <array>
#include <vector>
#include <memory>
#include <cstdio>
class RangeApp:public win32::WinApplication {
public:RangeApp():WinApplication("range-contract",0x400000,{{nullptr,0x400000,4096},{nullptr,0x402000,4096}}){}
};
int main(){
 using win32::MemMap;
 NFS2_ASSERT(SDL_Init(SDL_INIT_EVENTS));
 {
 RangeApp app;
 auto scalar=[](const std::array<uint32_t,3>& a,uint32_t size){uint32_t mask=0;for(unsigned i=0;i<3;++i)if(MemMap::containsRange(a[i],size))mask|=1u<<i;return mask;};
 auto check=[&](std::array<uint32_t,3> a,uint32_t size){NFS2_ASSERT(MemMap::containsRanges(a.data(),3,size)==scalar(a,size));};
 MemMap a(4096),b(4096);auto x=a.getBlockStart(),y=b.getBlockStart();
 std::vector<uint32_t> cases={0,0x400000,0x400fff,0x401000,0x402000,0x402fff,x,x+1,x+4000,x+4095,y,y+4095,0xfffffff0,0xffffffff};
 for(auto size:{0u,1u,16u,32u,4096u,4097u})for(auto i:cases)for(auto j:cases)for(auto k:cases)check({i,j,k},size);
 NFS2_ASSERT(!MemMap::containsRanges(nullptr,3,16));
 NFS2_ASSERT(!MemMap::containsRanges(cases.data(),0,16));
 NFS2_ASSERT(!MemMap::containsRanges(cases.data(),33,16));
 std::array<uint32_t,32> full;full.fill(x);
 NFS2_ASSERT(MemMap::containsRanges(full.data(),32,16)==0xffffffffu);
#ifdef NFS_WEB_PERFORMANCE
 // The sampled draw observer must still see real range-mutex wait cost.
 {
  win32::webperf::WaitCapture observation;
  NFS2_ASSERT(!win32::webperf::hasWaitCapture());
  auto* previous=win32::webperf::exchangeWaitCapture(&observation);
  for(unsigned i=0;i<2048;++i)
   NFS2_ASSERT(MemMap::containsRanges(full.data(),3,16,MemMap::RangeLockTiming::Sampled)==7);
  win32::webperf::exchangeWaitCapture(previous);
  NFS2_ASSERT(observation.other>0 && observation.vm==0 && !win32::webperf::hasWaitCapture());
 }
#endif
 const std::array<uint32_t,3> crosses={x+4095,x,y};
 NFS2_ASSERT(!(MemMap::containsRanges(crosses.data(),3,2)&1)); // adjacent allocation is not a combined mapping
 uint32_t freed;
 {MemMap transient(4096);freed=transient.getBlockStart();check({freed,freed+16,freed+32},16);}
 NFS2_ASSERT(!MemMap::containsRange(freed,16));check({freed,freed+16,freed+32},16);
 {MemMap recycled(4096);NFS2_ASSERT(recycled.getBlockStart()==freed);check({freed,freed+16,freed+32},16);}
 std::vector<std::unique_ptr<MemMap>> maps;
 for(unsigned i=0;i<128;++i)maps.emplace_back(new MemMap(4096));
 for(unsigned scenario=0;scenario<2;++scenario)for(unsigned round=0;round<4;++round){
  const bool grouped=round&1;uint64_t checksum=0;const double start=emscripten_get_now();
  for(unsigned i=0;i<200000;++i){const auto p=maps[i%maps.size()]->getBlockStart();
   const std::array<uint32_t,3> v={p+16,scenario?maps[(i+17)%maps.size()]->getBlockStart()+32:p+32,p+64};
   checksum+=grouped?MemMap::containsRanges(v.data(),3,32):scalar(v,32);
  }
  const double elapsed=emscripten_get_now()-start;NFS2_ASSERT(checksum==1400000);
  std::printf("[range-validation-AB] scenario=%u grouped=%u queries=200000 vertices=600000 checksum=%llu elapsedMs=%.3f\n",scenario,unsigned(grouped),(unsigned long long)checksum,elapsed);
 }
 std::puts("RANGE-VALIDATION-PASS: scalar masks equal, independent mappings, sections/gaps/unaligned/overflow/zero/invalid count, release/reuse, no retained mapping cache; synthetic CPU time only");
 }
 SDL_Quit();return 0;
}
