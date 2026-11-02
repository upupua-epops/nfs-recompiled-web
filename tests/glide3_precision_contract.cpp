#include "../experiments/modern-glide3/draw_contract.h"
#include <cassert>
#include <cstdio>
using namespace driver_glide3;
int main() {
    assert(ditherEnabled(0)==false && ditherEnabled(1)==true && ditherEnabled(2)==true);
    assert(!ditherEnabled(3) && !ditherEnabled(-1) && !ditherEnabled(2,5));
    auto state=DrawState::opened(640,480);
    assert(!state.ready() && state.alphaRef==0 && state.renderBuffer==1 && state.depthWrite==false);
    for(uint32_t mode:{0u,1u,2u,0u}) {assert(state.set("grDitherMode",{mode}));assert(state.dither==int(mode));}
    const auto revision=state.revision;assert(!state.set("grDitherMode",{3}) && state.revision==revision && state.dither==0);
    assert(state.set("guGammaCorrectionRGB",{0x3f800000,0x3f800000,0x3f800000}));
    assert(!state.set("guGammaCorrectionRGB",{0x40000000,0x40000000,0x40000000}));
    assert(state.set("grFogColorValue",{0xff86868c}) && state.fog==0 && state.fogData.color==0xff86868c);
    assert(state.set("grDisable",{1}) && state.orderedAA==false && !state.set("grEnable",{1}));
    assert(referenceDepth(1,16384,1,100)==.25f && referenceDepth(1,65535,1,100)==1.f-1.f/65536);
    assert(!referenceDepth(1,65536,1,100) && !referenceDepth(2,0,0,100) && !referenceDepth(2,0,1,2048));
    auto near=referenceDepth(2,50000,.75f,100),far=referenceDepth(2,10000,.25f,100);
    assert(near && far && *near<*far && std::abs(*near-1.f/7.2f)<1e-7);
    assert(referenceDepth(2,0,65536,100)==1.f-1.f/65536);
    ReferenceWState w;assert(w.scale==1);w.triangle(1,2,4);assert(w.scale==4);
    assert(referenceDepth(2,0,4,100,w.scale)==0 && *referenceDepth(2,0,1,100,w.scale)>.4f);
    w.triangle(65536,65536,65536);assert(w.scale==4);w.triangle(11,1,2);assert(w.scale==1);
    auto reopened=DrawState::opened(800,600);assert(reopened.dither==2 && (*reopened.clip)[2]==800 && !reopened.ready());
    std::puts("GLIDE3-PRECISION-PASS: conditional dither mapping, preserved enums, unsupported profile/params, documented open defaults, identity gamma, W/Z distinction, sentinel/scaling, reopen");
}
