#include "../experiments/modern-glide3/graphics_audit.h"
#include <cassert>
#include <chrono>
#include <cstdio>
using namespace driver_glide3::graphics_audit;
static Key key(unsigned value){Key k{};k.fill(value);return k;}
static void workload(Bank& b,unsigned load,bool on){
    for(unsigned i=0;i<load;++i)if(on && b.select(i%8,3)){auto k=key(i%32);b.state(i%8,3,k);}
}
int main(){
    static_assert(StateLimit==24 && TextureLimit==12 && SamplePeriod==128);
    assert(!enabled);requested=true;assert(applyRequest() && enabled);assert(!applyRequest());
    Bank b;
    for(unsigned i=0;i<1025;++i){const bool selected=b.select(1,6);if(selected)b.state(1,6,key(i));assert(selected==(i%128==0));}
    assert(b.draws[1]==1025 && b.vertices[1]==6150 && b.samples[1]==9 && b.usedStates==3);
    assert(b.draws[2]==0 && b.select(2,3));b.state(2,3,key(777));
    b.tag({0,1,2});assert(b.mixed);const auto serial=b.drawSerial;
    for(unsigned i=0;i<100;++i)b.upload(3,i,90+i,256,12,8,0,255);
    assert(b.uploads==100 && b.usedTextures==12 && b.omittedTextures==88 && b.resourceEpoch==100);
    const auto before=b.json();assert(before.size()<12000);
    std::printf("GRAPHICS-AUDIT-SNAPSHOT:%s\n",before.c_str());
    b.resetWindow();assert(!b.mixed && b.last.configuration==1 && b.first.session==2 && b.drawSerial==serial && b.resourceEpoch==100);
    assert(b.uploads==0 && b.usedStates==0 && b.draws[1]==0 && b.select(1,3));
    for(unsigned i=0;i<100;++i)b.state(1,3,key(i));assert(b.usedStates==3 && b.omittedStates==97);
    assert(b.json().size()<12000);
    const auto saved=b.draws;workload(b,3000,false);assert(b.draws==saved);
    requested=false;assert(applyRequest() && !enabled);assert(!applyRequest());
    std::printf("GRAPHICS-AUDIT-BOUNDED:%s\n",b.json().c_str());
    for(unsigned c=0;c<8;++c)for(unsigned i=0;i<3;++i)b.state(c,~0u,key(~0u-i));
    assert(b.usedStates==24 && b.json().size()<22000);
    using Clock=std::chrono::steady_clock;volatile uint64_t sink=0;
    for(unsigned load:{500,3000})for(unsigned round=0;round<8;++round){
        for(bool on: {bool(round&1),!bool(round&1)}){
            Bank measured;const auto start=Clock::now();
            for(unsigned j=0;j<200;++j){workload(measured,load,on);sink+=measured.drawSerial;measured.resetWindow();}
            const double ns=std::chrono::duration<double,std::nano>(Clock::now()-start).count()/(load*200);
            std::printf("GRAPHICS-AUDIT-CPU load=%u round=%u enabled=%u nsPerSyntheticSubmission=%.3f noGL=1\n",load,round,unsigned(on),ns);
        }
    }
    (void)sink;std::puts("GRAPHICS-AUDIT-PASS: bounded metadata, exact submission counters, documented selection, disable, tags, reset and no guest/GL calls");
}
