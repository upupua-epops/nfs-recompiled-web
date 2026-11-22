#include "../experiments/modern-glide3/draw_contract.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace driver_glide3;
int main() {
    DrawState state;assert(!state.ready() && !state.vertexBytes());
    assert(state.layout(1,0,1) && state.layout(2,8,1) && state.layout(4,12,1) && state.layout(0x30,16,1) && state.layout(0x40,24,1));
    assert(state.vertexBytes()==32);
    const auto layoutRevision=state.revision;
    assert(!state.layout(3,12,1) && !state.layout(1,1,1) && !state.layout(1,0,2) && !state.layout(0x40,228,1));
    assert(state.vertexBytes()==32 && state.revision==layoutRevision);
    auto old=state;assert(state.layout(2,0,1) && !state.vertexBytes());state=old;
    assert(state.layout(0x40,24,0) && !state.vertexBytes());state=old;
    assert(state.layout(0x40,224,1) && state.vertexBytes()==232 && old.vertexBytes()==32);
    const auto wide=state;
    assert(state.layout(1,220,1) && !state.vertexBytes() && !state.decode(nullptr));
    assert(state.layout(1,0,1) && state.vertexBytes()==232 && wide.vertexBytes()==232);
    assert(state.layout(0x40,224,0) && !state.vertexBytes() && !state.decode(nullptr));
    assert(state.layout(0x40,24,1) && state.vertexBytes()==32);
    auto set=[&](const char* name,std::vector<uint32_t> values){assert(state.set(name,values));};
    set("grCoordinateSpace",{0});set("grRenderBuffer",{1});set("grColorCombine",{1,0,0,2,0});set("grAlphaCombine",{1,0,0,2,0});
    set("grTexCombine",{0,1,0,1,0,0,0});set("grTexFilterMode",{0,0,0});set("grTexClampMode",{0,1,0});set("grTexMipMapMode",{0,0,0});
    set("grDepthBufferMode",{1});set("grDepthBufferFunction",{3});set("grDepthMask",{0});set("grCullMode",{2});
    set("grAlphaTestFunction",{7});set("grFogMode",{0});set("grChromakeyMode",{0});set("grDitherMode",{0});
    set("grDepthBiasLevel",{0});set("grClipWindow",{0,0,640,480});set("grAlphaBlendFunction",{1,5,4,0});assert(state.ready());
    const auto snapshot=state;set("grColorCombine",{3,1,0,1,0});set("grDepthMask",{1});set("grTexClampMode",{0,0,1});
    assert(snapshot.colorCombine==0 && state.colorCombine==1 && snapshot.depthWrite==false && state.depthWrite==true);
    assert(snapshot.clampS==1 && state.clampS==0 && snapshot.revision<state.revision);
    const auto revision=state.revision;
    for(auto pair:std::vector<std::pair<const char*,std::vector<uint32_t>>>{{"grDitherMode",{3}},{"grFogMode",{3}},{"grDepthBufferMode",{3}},{"grTexMipMapMode",{0,2,0}},{"grCoordinateSpace",{1}},{"grColorCombine",{3,1,1,1,0}},{"grTexCombine",{0,3,0,1,0,0,0}},{"grAlphaBlendFunction",{2,5,4,0}},{"grClipWindow",{10,0,5,0}}})assert(!state.set(pair.first,pair.second));
    assert(state.revision==revision && state.ready());
    set("grTexMipMapMode",{0,1,0});assert(state.mipmap==1);set("grTexMipMapMode",{0,0,0});
    set("grChromakeyValue",{0xff804020});assert(state.chromaValue==0x804020 && state.chroma==0);
    DriverVertex input{20,40,16384,2,0x80402010,0xfeedface,512,1024};
    auto decoded=state.decode(reinterpret_cast<const uint8_t*>(&input));assert(decoded);
    assert(decoded->q==2 && decoded->z==16384 && decoded->s==512 && decoded->t==1024);
    assert(decoded->r==64.f/255 && decoded->g==32.f/255 && decoded->b==16.f/255 && decoded->a==128.f/255);
    input.unusedColor=0;assert(state.decode(reinterpret_cast<const uint8_t*>(&input))->r==decoded->r);
    for(float bad:{0.f,-1.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}) {input.q=bad;assert(!state.decode(reinterpret_cast<const uint8_t*>(&input)));}
    input.q=1;input.z=65536;assert(!state.decode(reinterpret_cast<const uint8_t*>(&input)));
    assert(decode565(0xf800)==(std::array<uint8_t,4>{255,0,0,255}));assert(decode565(0x07e0)==(std::array<uint8_t,4>{0,255,0,255}));
    assert(decode565(0x001f)==(std::array<uint8_t,4>{0,0,255,255}));assert(decode565(0xffff)==(std::array<uint8_t,4>{255,255,255,255}));
    // Independent screen barycentrics for the probe's Q=(1,2,4) pixel.
    const double b=40.5/160,c=48.5/160,a=1-b-c,q=a+2*b+4*c;
    assert(c<.5 && (4*c/q)>.5 && (2*b/q)<.5); // affine RED vs perspective BLUE
    assert(std::round(255*a)==113 && std::round(255*b)==65 && std::round(255*c)==77);
    std::puts("GLIDE3-DRAW-CONTRACT-PASS: explicit readiness, offsets/overlaps/disable, transactional unsupported states, snapshots, ARGB/Q/Z decode, RGB565, independent perspective/affine oracle");
}
