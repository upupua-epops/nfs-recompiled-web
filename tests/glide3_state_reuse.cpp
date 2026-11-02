#include "../experiments/modern-glide3/draw_contract.h"
#include <cassert>
#include <cstdio>
using driver_glide3::DrawState;
int main(){
    auto a=DrawState::opened(640,480);auto b=a;
    b.revision+=100;assert(a.sameGPUState(b));
    // Changes to every represented GPU input must invalidate reuse.
#define CHANGED(...) b=a;__VA_ARGS__;assert(!a.sameGPUState(b));
    CHANGED(b.renderBuffer=0) CHANGED(b.colorCombine=1) CHANGED(b.alphaCombine=1)
    CHANGED(b.filter=1) CHANGED(b.clampS=0) CHANGED(b.clampT=0)
    CHANGED(b.depthMode=2) CHANGED(b.depthFunc=7) CHANGED(b.depthWrite=true)
    CHANGED(b.clip=std::array<uint32_t,4>{1,2,3,4})
    CHANGED(b.blend=std::array<uint32_t,4>{1,5,4,0})
    CHANGED(b.dither=0) CHANGED(b.alphaFunc=0) CHANGED(b.alphaRef=3)
    CHANGED(b.fogData.mode=2) CHANGED(b.fogData.tableLoaded=true)
    CHANGED(b.fogData.color=0x112233) CHANGED(b.fogData.table[17]=23)
#undef CHANGED
    b=a;assert(b.set("grDepthBufferMode",{0}));assert(b.revision!=a.revision && a.sameGPUState(b));
    puts("GLIDE3-STATE-REUSE-PASS: value equality, repeated setters and every consumed GPU input; no GL or game");
}
