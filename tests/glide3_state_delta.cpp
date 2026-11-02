#include "../experiments/modern-glide3/state_delta.h"
#include "../experiments/modern-glide3/epoch_ownership.h"
#include <cassert>
#include <cstdio>
using namespace driver_glide3;
int main(){
    auto a=DrawState::opened(640,480);auto b=a;
    auto d=StateDelta::between(true,a,b,1,2);
    assert(!d.full && d.texture && d.filter && d.clampS && d.clampT);
    assert(!d.target && !d.clip && !d.depthMode && !d.depthFunction && !d.depthWrite && !d.blend && !d.combine && !d.fogTable && !d.fogColor && !d.fogLevel && !d.alphaReference);
#define MUTATE(field,...) b=a;__VA_ARGS__;assert(StateDelta::between(true,a,b,1,1).field);
    MUTATE(target,b.renderBuffer=0) MUTATE(clip,b.clip=std::array<uint32_t,4>{1,2,3,4})
    MUTATE(depthMode,b.depthMode=2) MUTATE(depthFunction,b.depthFunc=7) MUTATE(depthWrite,b.depthWrite=true)
    MUTATE(blend,b.blend=std::array<uint32_t,4>{1,5,4,0}) MUTATE(dither,b.dither=0)
    MUTATE(combine,b.alphaCombine=1) MUTATE(combine,b.colorCombine=1)
    MUTATE(alphaFunction,b.alphaFunc=4) MUTATE(alphaReference,b.alphaRef=128)
    MUTATE(fogEnabled,b.fogData.mode=2) MUTATE(fogEnabled,b.fogData.tableLoaded=true)
    MUTATE(fogTable,b.fogData.table[32]=190) MUTATE(fogColor,b.fogData.color=0x102030)
    MUTATE(fogLevel,b.fogData.level=win32::FogLevel::Extreme)
    assert(!a.sameGPUState(b));
    MUTATE(filter,b.filter=1) MUTATE(clampS,b.clampS=0) MUTATE(clampT,b.clampT=0)
#undef MUTATE
    d=StateDelta::between(false,a,a,1,1);assert(d.full && d.target && d.clip && d.fogTable && d.texture && d.alphaReference);
    unsigned calls=0;auto full=[&]{++calls;return false;};bool reused=false;
    assert(epochOwnershipHeld(true,7,7,100,100,true,full,reused) && reused && calls==0);
    assert(!epochOwnershipHeld(true,7,7,100,200,true,full,reused) && reused && calls==0);
    assert(!epochOwnershipHeld(true,7,7,100,100,false,full,reused));
    assert(!epochOwnershipHeld(true,7,8,100,100,true,full,reused) && !reused && calls==1);
    assert(!epochOwnershipHeld(true,0,7,100,100,true,full,reused) && !reused && calls==2);
    assert(!epochOwnershipHeld(false,7,7,100,100,true,full,reused) && !reused && calls==3);
    std::puts("GLIDE3-STATE-DELTA-PASS: source-only sampler init, each consumed state transition, full invalidation; epoch proof rejects foreign FS/thread/lost context and falls back when retired/disabled");
}
