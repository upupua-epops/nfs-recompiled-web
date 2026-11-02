#include "../experiments/modern-glide3/draw_contract.h"
#include <cassert>
#include <cstdio>
// Independent ordered node search, not the shader's exponent/mantissa formula.
static double oracle(const std::array<uint8_t,64>& t,double q) {
    auto node=[](unsigned i){return double(8-(i&3))/std::ldexp(1.,3+(i>>2));};
    if(q>=node(0))return t[0]/255.;
    if(q<=node(63))return t[63]/255.;
    for(unsigned i=0;i<63;++i)if(q>=node(i+1)) {
        const double a=(node(i)-q)/(node(i)-node(i+1));return (t[i]*(1-a)+t[i+1]*a)/255.;
    }
    std::abort();
}
int main() {
    using namespace driver_glide3;
    auto s=DrawState::opened(640,480);assert(s.set("grFogMode",{2}));
    assert(!s.fogData.tableLoaded && s.fogData.originalFactor(.001f)==0);
    std::array<uint8_t,64> bytes;
    for(unsigned pattern=0;pattern<3;++pattern) {
        for(unsigned i=0;i<64;++i)bytes[i]=pattern==0?4*i:pattern==1?255-4*i:(i%5)*30;
        s.fogData.upload(bytes.data());
        for(unsigned i=0;i<64;++i) {
            const double q=double(8-(i&3))/std::ldexp(1.,3+(i>>2));
            assert(std::abs(s.fogData.originalFactor(float(q))-bytes[i]/255.)<2e-6);
            if(i<63)for(double a:{.125,.5,.875}) {
                const double next=double(8-((i+1)&3))/std::ldexp(1.,3+((i+1)>>2));
                const float sample=float(q*(1-a)+next*a);
                assert(std::abs(s.fogData.originalFactor(sample)-oracle(bytes,sample))<2e-6);
            }
        }
        for(float q:{1e-20f,1e-6f,.000771214f,.000691209f,.4f,1.f,65536.f})
            assert(std::abs(s.fogData.originalFactor(q)-oracle(bytes,q))<2e-6);
    }
    assert(s.set("grFogColorValue",{0x00804020}));const auto rgb=s.fogData.rgb();
    assert(rgb[0]==128.f/255 && rgb[1]==64.f/255 && rgb[2]==32.f/255);
    const auto snapshot=s;bytes.fill(0);s.fogData.upload(bytes.data());
    assert(snapshot.fogData.table!=s.fogData.table && snapshot.fogData.mode==2);
    assert(s.set("grFogMode",{0}) && s.fogData.originalFactor(.001f)==0);
    assert(s.set("grFogMode",{2}) && s.fogData.originalFactor(.001f)==0);
    for(unsigned mode:{1,3,4,0x102,0x202}){const auto revision=s.revision;assert(!s.set("grFogMode",{mode}) && s.revision==revision && s.fogData.mode==2);}
    std::puts("GLIDE3-FOG-CPU-PASS: independent nodes/interpolation/saturation, nonmonotone tables, color, owned snapshots, modes and missing table");
}
