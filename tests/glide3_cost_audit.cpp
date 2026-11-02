#include "../experiments/modern-glide3/cost_audit.h"
#include <cstdio>
#include <thread>
using namespace driver_glide3::cost;
static double clockMs;static unsigned clockCalls;static Waits waitValues;
static double clockNow(){++clockCalls;return clockMs;}
static void selectNext(){
    for(uint32_t seed=1;;++seed){randomState=seed;if(choose()){randomState=seed;return;}}
}
int main(){
    hooks={clockNow,[](){return waitValues;},nullptr};reset(0);
    {
        Producer p(1,0x5dd0e0);assert(current==TrackMain);
        queue(0x100);queue(0x200);
        {Producer v(2,0x5dd134);queue(0x300);assert(current==VehicleMirror);}
        assert(current==TrackMain);
    }
    assert(current==Unknown && producer==Unknown);
    {Producer p(2,0x5dd0e0);p.finish();assert(current==Unknown && producer==Unknown);queue(0x400);}
    assert(lookup(0x400)==Unknown); // later unrelated effects stay unknown
    {Emission e(0x300);assert(current==VehicleMirror);primitive(false,3);}
    {Emission e(0x100);assert(current==TrackMain);primitive(false,3);}
    assert(lookup(0x100)==Unknown); // consumed tag cannot survive reuse
    {Producer p(1,0x5dd0e0);queue(0x500);}
    {Producer p(2,0x5dd134);queue(0x500);}
    assert(lookup(0x500)==Unknown && bank.ambiguous==1);
    {Producer p(2,0x5dd134);queue(0x500);}
    assert(lookup(0x500)==VehicleMirror);
    {Producer p(2,0x5dd0e0);DirectScope direct;
     {Emission e(0x600);assert(current==VehicleMain);}
     // A direct-list proof must not silently override conflicting queue data.
     {Producer t(1,0x5dd0e0);queue(0x700);}
     {Emission e(0x700);assert(current==Unknown);}
    }
    assert(directCategory==Unknown && bank.direct==1 && bank.directConflicts==1);
    nextFrame();assert(lookup(0x200)==Unknown);
    {Producer p(2,0);queue(0x100);}
    assert(lookup(0x100)==VehicleOther);
    assert(category(1,0x5dd134)==TrackMirror && category(2,0x5dd0e0)==VehicleMain);
    assert(merge(TrackMain,VehicleMain)==Mixed && merge(TrackMain,TrackMain)==TrackMain);
    submitted(Mixed,true);assert(bank.work[Mixed].batches==1 && bank.mixedBatches==1);
    {Producer p(1,0x5dd0e0);std::thread t([](){assert(producer==Unknown && current==Unknown);});t.join();}
    // Eight-slot collision limit, explicit loss of attribution, never overflow.
    nextFrame();const uint32_t collisionStep=uint32_t(nodes.size()*4);
    {Producer p(1,0x5dd0e0);for(unsigned i=0;i<9;++i)queue(0x100+i*collisionStep);}
    assert(bank.overflow==1 && lookup(0x100+8*collisionStep)==Unknown);
    reset(0);clockMs=0;waitValues={};clockCalls=0;selectNext();
    {
        Sample a(NativeDraw);clockMs=1;
        {Sample b(Contract);clockMs=2;
         {Sample r(Ranges);waitValues[1]=2;clockMs=4;}
         clockMs=7;}
        clockMs=10;
    }
    const auto& t=bank.time[Unknown];
    assert(t[NativeDraw].samples==1 && t[NativeDraw].inclusive==10 && t[NativeDraw].exclusive==4);
    assert(t[Contract].inclusive==6 && t[Contract].exclusive==4);
    assert(t[Ranges].inclusive==2 && t[Ranges].exclusive==2);
    assert(t[Ranges].wait[1]==2 && t[Contract].selfWait[1]==0 && t[NativeDraw].selfWait[1]==0);
    assert(clockCalls==6 && gateDepth==0 && parent==nullptr);
    reset(20);clockCalls=0;enabled=false;
    {Producer p(1,0x5dd0e0);Sample s(Contract);primitive(false,3);queue(0x100);}
    assert(clockCalls==0 && bank.time[Unknown][Contract].calls==0);enabled=true;
    // An unsampled root suppresses nested timers too; no per-check clocks.
    for(uint32_t seed=1;;++seed){randomState=seed;if(!choose()){randomState=seed;break;}}
    {Sample s(NativeDraw);for(unsigned i=0;i<100;++i){Sample r(Ranges);}}
    assert(clockCalls==0 && bank.time[Unknown][Ranges].calls==100);
    reset(20);clockMs=21;selectNext();
    {Sample s(Contract);windowStart=22;clockMs=23;}
    assert(bank.time[Unknown][Contract].crossWindow==1);
    auto report=snapshot(24);assert(report.find("\"startMonotonicMs\":22")!=std::string::npos);
    assert(report.find("\"endMonotonicMs\":24")!=std::string::npos);
    assert(windowStart==24 && !bank.time[Unknown][Contract].calls);
    std::puts("COST-AUDIT-PASS: provenance, consume/reuse, epochs, bounded overflow, thread-local tags, mixed batches, sampled inclusive/exclusive/waits, no clocks on unsampled checks, snapshot endpoints");
}
