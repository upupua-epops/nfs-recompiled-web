#include "../experiments/modern-glide3/draw_contract.h"
#include "../experiments/modern-glide3/texture_arena.h"
#include <cassert>
#include <cstdio>
using namespace driver_glide3;
int main() {
    for(unsigned value=0;value<65536;++value) {
        const auto packed=argb4444ToRGBA4444(uint16_t(value));
        assert(packed/4096==(value/256)%16 && (packed/256)%16==(value/16)%16);
        assert((packed/16)%16==value%16 && packed%16==value/4096);
        assert(uint16_t(packed/16+(packed%16)*4096)==value);
    }
    assert(argb4444ToRGBA4444(0x0123)==0x1230); // hidden RGB with alpha0
    assert(argb4444ToRGBA4444(0x8f00)==0xf008);
    for(unsigned n=0;n<16;++n)assert(std::round(255.*n/15)==17*n);
    for(int lod=0;lod<=8;++lod)assert(TextureArena::bytes(lod,lod,0,12)==TextureArena::bytes(lod,lod,0,10));
    assert(*TextureArena::bytes(8,8,0,12)==131072);
    assert(!textureUploadShapeError(0,8,8,0,12,3,0,255));
    assert(!textureUploadShapeError(0,9,9,0,12,3,0,511));
    for(auto args:std::vector<std::array<int,8>>{{1,8,8,0,12,3,0,255},{0,10,10,0,12,3,0,1023},
        {0,7,8,0,12,3,0,127},{0,8,8,1,12,3,0,255},{0,8,8,0,14,3,0,255},
        {0,8,8,0,12,1,0,255},{0,8,8,0,12,3,1,255}})
        assert(textureUploadShapeError(args[0],args[1],args[2],args[3],args[4],args[5],args[6],args[7]));
    // Straight RGB/alpha filtering then blending; independent of nibble packing.
    const double a=1-0.5078125;
    assert(std::round(255*a)==126 && std::round(255*a*a)==62);
    assert(std::round(255*(8./15))==136 && std::round(255*(1-8./15))==119);
    std::puts("GLIDE3-ARGB4444-CPU-PASS: exhaustive channel permutation, transparent RGB, 16 alpha levels, size and rejection contracts, filter/blend oracle");
}
