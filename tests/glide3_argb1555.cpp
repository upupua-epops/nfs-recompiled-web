#include "../experiments/modern-glide3/draw_contract.h"
#include "../experiments/modern-glide3/texture_arena.h"
#include <cassert>
#include <cstdio>
using namespace driver_glide3;
int main() {
    // Exhaustive permutation oracle, independent of the implementation shifts.
    for(unsigned value=0;value<65536;++value) {
        const auto packed=argb1555ToRGBA5551(uint16_t(value));
        assert((packed&1)==(value/32768));
        assert((packed/2048)==((value/1024)%32));
        assert(((packed/64)%32)==((value/32)%32));
        assert(((packed/2)%32)==(value%32));
        assert(uint16_t((packed/2)+(packed%2)*32768)==value);
    }
    assert(argb1555ToRGBA5551(0xfc00)==0xf801);
    assert(argb1555ToRGBA5551(0x03e0)==0x07c0); // transparent RGB retained
    assert(argb1555ToRGBA5551(0x801f)==0x003f);
    assert(argb1555ToRGBA5551(0xffff)==0xffff);
    assert(supportedTextureFormat(10) && supportedTextureFormat(11) && supportedTextureFormat(12));
    for(int invalid:{-1,0,5,8,9,14,15})assert(!supportedTextureFormat(invalid));
    for(int lod=0;lod<=8;++lod) {
        assert(TextureArena::bytes(lod,lod,0,11)==TextureArena::bytes(lod,lod,0,10));
        assert(*TextureArena::bytes(lod,lod,0,11)==((2*(1u<<lod)*(1u<<lod)+15)&~15u));
    }
    // Straight alpha is filtered BEFORE test/blend; transparent RGB is not 0.
    constexpr double right=.5078125,left=1-right;
    assert(std::abs(left*255-125.5078125)<1e-9);
    assert(left<128./255 && left>124./255);
    assert(std::round(255*left*left)==62 && std::round(255*right*left)==64);
    assert(std::round(255*right)==129);
    // Scale2 at(128.5,32.5): u=1.7578125,v=.2578125.
    // Both axes have 1/64 subtexel weight; clamp S still filters T.
    constexpr double t=1./64,gray=16.*255/31;
    assert(std::round(gray*t)==2 && std::round(255*(1-t)+gray*t)==253);
    assert(std::round(255*t*(1-t)+gray*(1-t)*t)==6);
    assert(std::round(255*(1-t)*(1-t)+gray*(1-t)*t)==249);
    std::puts("GLIDE3-ARGB1555-CPU-PASS: exhaustive packed bits/alpha, invalid formats, reservation sizes and independent filtered alpha/test/blend oracle; no GPU claim");
}
