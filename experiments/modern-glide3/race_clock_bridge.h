#pragma once
#include <lib/winapp.h>
namespace driver_glide3 {struct DrawState;struct GPUVertex;}
// Implemented once in game_preview.cpp, inserted by the preview adapter only.
namespace glide3_race {
void enter();void leave();
void sample(win32::WinApplication*,bool update,bool presentation=false);
void hud(win32::WinApplication*,uint32_t car,uint32_t displayedTicks);
void native(uint32_t entry);
void inputResync(win32::WinApplication*);
void observeVisibility(win32::WinApplication*,const x86::CPU&,unsigned pc);
bool needsWitness();
bool activeRace();
void witness(const driver_glide3::DrawState&,const driver_glide3::GPUVertex*,unsigned,
             uint32_t source,int format,unsigned alphaMin,unsigned alphaMax,float wScale,bool culled);
struct Scope {Scope(){enter();}~Scope(){leave();}};
struct NativeBlockScope {double start;NativeBlockScope();~NativeBlockScope();};
struct UpdateScope {double start;UpdateScope();~UpdateScope();};
}
