// Pure contract tests. No browser, GL context, translated DLL or game.
#include "../experiments/modern-glide3/texture_arena.h"
#include "../experiments/modern-glide3/open_contract.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <array>
using namespace driver_glide3;
int main() {
    // Independently checked primary ditex.c host-size/tail examples.
    assert(TextureArena::bytes(0,8,0,10)==174768); // (65536+...+1)*2 rounded16
    assert(TextureArena::bytes(8,8,0,5)==65536);
    assert(TextureArena::bytes(9,9,0,11)==524288);
    assert(TextureArena::bytes(6,8,-3,10)==21504); // (8192+2048+512)*2
    assert(TextureArena::bytes(6,8,3,10)==21504);
    assert(TextureArena::bytes(0,0,0,10)==16);
    assert(TextureArena::bytes(0,8,0,10,1)==139824);
    assert(TextureArena::bytes(0,8,0,10,2)==34960);
    assert(TextureArena::bytes(0,3,3,10,2)==48); // split padded 2x1 and8x1
    assert(TextureArena::bytes(0,3,3,10,3)==32); // host1+2+4+8 texels, aligned
    assert(TextureArena::bytes(0,0,0,10,2)==0); // valid mask, no matching level
    for(auto bad:{-1,6,7,15,16,100})assert(!TextureArena::bytes(0,8,0,bad));
    assert(!TextureArena::bytes(-1,8,0,10));assert(!TextureArena::bytes(0,10,0,10));
    assert(!TextureArena::bytes(8,0,0,10));assert(!TextureArena::bytes(0,8,-4,10));
    assert(!TextureArena::bytes(0,8,0,10,0));assert(!TextureArena::bytes(0,8,0,10,4));
    for(int lod=0;lod<=8;++lod) for(int aspect=-3;aspect<=3;++aspect) {
        assert(TextureArena::bytes(lod,lod,aspect,10)==TextureArena::bytes(lod,lod,-aspect,10));
        assert(*TextureArena::bytes(lod,lod,aspect,10)%16==0);
    }
    TextureArena arena(64);assert(arena.valid() && arena.minimum()==0 && arena.maximum()==48);
    assert(arena.reserve(0,16));assert(arena.reserve(32,16));
    assert(arena.overlaps(8,32)==std::vector<uint32_t>({0,32}));
    assert(arena.overlaps(16,16).empty());
    assert(arena.overlaps(48,16).empty());
    assert(!arena.reserve(0,16));assert(!arena.reserve(16,32)); // real overlap both directions
    assert(!arena.reserve(1,16));assert(!arena.reserve(16,1));assert(!arena.reserve(64,16));
    assert(!arena.reserve(0xfffffff0u,32));assert(!arena.reserve(16,0xfffffff0u));
    assert(arena.reserve(48,16));assert(arena.release(32));assert(arena.reserve(16,32));
    assert(!arena.release(32));assert(arena.allocations()==3);
    arena.clear();assert(!arena.allocations() && arena.reserve(0,64));
    assert(!TextureArena(0).valid() && !TextureArena(65).valid() && !TextureArena(0xffffffffu).valid());
    assert(TextureArena(64*1024*1024).valid());
    assert(resolutions({-1,-1,-1,-1}).size()==14);
    const ModeMask fullHD=AllModes & ~(modeBitFor(Packed1440)|modeBitFor(Packed2160));
    const ModeMask qhd=fullHD|modeBitFor(Packed1440);
    assert(resolutions({-1,-1,-1,-1},fullHD).size()==10);
    assert(resolutions({-1,-1,-1,1},qhd).size()==6);
    assert(resolutions({Packed2160,0,2,1},qhd).empty());
    assert(Packed720==0x02d00500 && Packed1080==0x04380780 && !modeFor(0x10000));
    SurfaceLayout hd{};assert(SurfaceLayout::checked(1280,720,hd));
    assert(hd.pitch==2560 && hd.packedBytes==1843200 && hd.rgbaBytes==3686400);
    assert(SurfaceLayout::checked(1920,1080,hd));
    assert(hd.pitch==3840 && hd.packedBytes==4147200 && hd.rgbaBytes==8294400);
    assert(uint64_t(hd.rgbaBytes)*3==framebufferBudget(fullHD) && framebufferBudget(fullHD)==24883200);
    assert(uint64_t(hd.rgbaBytes)*3>16*1024*1024); // Reproduces the old allocation-budget rejection.
    assert(Packed1440==0x05a00a00 && Packed2160==0x08700f00);
    assert(SurfaceLayout::checked(2560,1440,hd));
    assert(hd.pitch==5120 && hd.packedBytes==7372800 && hd.rgbaBytes==14745600);
    assert(framebufferBudget(qhd)==44236800);
    assert(SurfaceLayout::checked(3840,2160,hd));
    assert(hd.pitch==7680 && hd.packedBytes==16588800 && hd.rgbaBytes==33177600);
    assert(FramebufferBudgetBytes==99532800);
    for(auto bad:std::array<std::array<int64_t,2>,8>{{{0,0},{1280,721},{1024,768},{INT64_MAX,720},{1280,-720},{1920,1081},{1921,1080},{65536,65536}}})assert(!SurfaceLayout::checked(bad[0],bad[1],hd));
    for(const auto& mode:Modes)for(int aux=0;aux<=1;++aux) {
        const auto records=resolutions({mode.code,0,2,aux});assert(records.size()==1);
        assert(validOpen(records[0].resolution,records[0].refresh,0,0,records[0].colors,records[0].aux));
    }
    assert(resolutions({0x7fff7fff,0x7fff7fff,-1,1}).empty()); // real DLL initial template
    assert(resolutions({7,1,2,1}).empty());assert(resolutions({7,0,3,1}).empty());
    assert(!validOpen(12,0,0,0,2,1));assert(!validOpen(7,0,1,0,2,1));assert(!validOpen(7,0,0,1,2,1));
    OpenState state;assert(!state.token());
    // Failed validation/allocation does not commit or consume a token.
    assert(!validOpen(7,0,0,0,1,1) && !state.token());
    auto first=state.commit();assert(first && !state.commit());assert(!state.close(first+1));
    assert(state.close(first) && !state.close(first));auto second=state.commit();assert(second!=first);
    state.lose();assert(state.lost() && !state.token() && !state.commit() && !state.close(second));
    std::puts("GLIDE3-RESOURCES-PASS: independent primary-source size cases, masks/tails, invalids, range overlap/reuse/overflow, mode contract, token/loss lifecycle; NO GPU claim");
}
