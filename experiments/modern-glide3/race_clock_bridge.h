#pragma once
#include <lib/winapp.h>
#include <lib/webperformance.h>
namespace driver_glide3 {struct DrawState;struct GPUVertex;}
// Implemented once in game_preview.cpp, inserted by the preview adapter only.
namespace glide3_race {
void enter();void leave();
void sample(win32::WinApplication*,bool update,bool presentation=false);
void beginSwap();
void hud(win32::WinApplication*,uint32_t car,uint32_t displayedTicks);
void native(uint32_t entry);
void inputResync(win32::WinApplication*);
void observeVisibility(win32::WinApplication*,const x86::CPU&,unsigned pc);
bool needsWitness();
bool activeRace();
#ifdef NFS_GLIDE3_HOST_RANGE_TIMING
bool sampleHostRangeTiming(win32::WinApplication&);
#endif
void witness(const driver_glide3::DrawState&,const driver_glide3::GPUVertex*,unsigned,
             uint32_t source,int format,unsigned alphaMin,unsigned alphaMax,float wScale,bool culled);
struct Scope {
    Scope(){enter();}~Scope(){leave();}
    win32::webperf::OwnerScope work{win32::webperf::OwnerWork::RaceLoop};
};
struct NativeBlockScope {win32::webperf::OwnerScope work;double start;NativeBlockScope();~NativeBlockScope();};
struct UpdateScope {win32::webperf::OwnerScope work;double start;UpdateScope();~UpdateScope();};
}
