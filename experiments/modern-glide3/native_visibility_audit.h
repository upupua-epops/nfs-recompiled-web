#pragma once
#include <array>
#include <cstdint>
#include <sstream>
#include <cmath>
namespace driver_glide3 {
// Passive, preview-only observation at three already-verified native points.
// No allocation, clock query, locking, GPU query or log on the callback path.
class NativeVisibilityAudit {
    struct View {
        uint32_t pointer=0,reference=0,lastFRD=0,level=0,width=0,height=0,epoch=0;
        std::array<float,3> ranges{}; // block cutoff, near LOD, far LOD
        uint64_t passes=0,forced=0,reserved=0,bufferReject=0,changes=0;
        std::array<uint64_t,3> lod{};
    };
    struct Counts {uint64_t passes=0,forced=0,reserved=0,rejected=0,changes=0;std::array<uint64_t,3> lod{};};
    struct Event {uint32_t tick,kind,slot,reference,block,oldValue,newValue,forced;float distanceSquared;uint32_t reserved;uint32_t epoch=0,level=0;};
    std::array<View,2> views{};
    std::array<Counts,2> window{};
    std::array<std::array<uint8_t,512>,2> previous{};
    std::array<Event,32> events{};unsigned next=0,size=0;
    int slot=-1;uint32_t candidate=0,lod=0,tick=0;bool forced=false,pending=false;float distance=0;
    uint64_t unknownViews=0,invalid=0,nativeEpochChanges=0;
    void event(Event e){e.epoch=views[e.slot].epoch;e.level=views[e.slot].level;events[next]=e;next=(next+1)%events.size();if(size<events.size())++size;}
    static void number(std::ostream& o,float n){if(std::isfinite(n))o<<n;else o<<"null";}
public:
    template<class U,class F,class CPU> void observe(unsigned pc,const CPU& cpu,U&& u,F&& f){
        if(pc==0x41cdc0){
            pending=false;const auto p=u(0x5dd830);slot=p==0x5dd0e0?0:p==0x5dd134?1:-1;
            if(slot<0){++unknownViews;return;}
            View v;v.pointer=p;v.reference=u(p+0x10);v.lastFRD=u(0x5dd83c);v.level=u(0x6fbc28);
            v.width=u(0x6fd1e4);v.height=u(0x6fd1e8);v.ranges={f(p+0x34),f(p+0x40),f(p+0x44)};
            auto& old=views[slot];v.epoch=old.epoch;
            if(old.pointer && (v.level!=old.level || v.width!=old.width || v.height!=old.height || v.ranges!=old.ranges)){
                ++nativeEpochChanges;v.epoch=old.epoch+1;previous[slot]={};window[slot]={};
                event({u(0x7d3684),2,uint32_t(slot),v.reference,0,old.level,v.level,0,0,0});
                old=v; // old partial counts are explicitly dropped, never relabeled
            }else if(old.pointer && old.reference!=v.reference)
                event({u(0x7d3684),1,uint32_t(slot),v.reference,0,old.reference,v.reference,0,0,0});
            old.pointer=v.pointer;old.reference=v.reference;old.lastFRD=v.lastFRD;old.level=v.level;
            old.width=v.width;old.height=v.height;old.ranges=v.ranges;old.epoch=v.epoch;
            ++old.passes;++window[slot].passes;return;
        }
        if(slot<0)return;
        auto& v=views[slot];auto& w=window[slot];
        if(pc==0x41ceb5){
            candidate=cpu.edi;lod=cpu.eax;pending=candidate<512 && candidate<=v.lastFRD && lod<3;
            if(!pending){++invalid;return;}
            tick=u(0x7d3684);const auto entry=u(cpu.ebp-0x24);
            forced=(u(entry)>>16)!=0xffff;distance=f(cpu.ebp-0x20);
            ++v.lod[lod];++w.lod[lod];v.forced+=forced;w.forced+=forced;return;
        }
        if(pc==0x41cf47 && pending){
            pending=false;
            if(cpu.flags.zf){++v.bufferReject;++w.rejected;return;}
            ++v.reserved;++w.reserved;
            auto& old=previous[slot][candidate];
            if(old!=lod+1){
                if(old){++v.changes;++w.changes;}
                event({tick,0,uint32_t(slot),v.reference,candidate,old?uint32_t(old-1):255u,lod,uint32_t(forced),distance,1});
                old=uint8_t(lod+1);
            }
        }
    }
    std::string json(bool consumeWindow=true){
        std::ostringstream o;o.precision(8);
        o<<"{\"scope\":\"current graphics configuration; per native view epoch; accepted reservation is not GPU emission\",\"unknownViews\":"<<unknownViews
         <<",\"invalid\":"<<invalid<<",\"nativeEpochChangesDroppingPartialCounts\":"<<nativeEpochChanges<<",\"views\":[";
        for(unsigned s=0;s<views.size();++s){if(s)o<<',';const auto& v=views[s];const auto& w=window[s];
            o<<"{\"slot\":"<<s<<",\"observed\":"<<(v.pointer?"true":"false")<<",\"pointer\":"<<v.pointer<<",\"referenceBlock\":"<<v.reference
             <<",\"lastFRDIndex\":"<<v.lastFRD<<",\"ViewDistanceIndex\":"<<v.level<<",\"nativeEpoch\":"<<v.epoch
             <<",\"size\":["<<v.width<<','<<v.height<<"],\"cutoffNearFar\":[";
            for(unsigned i=0;i<3;++i){if(i)o<<',';number(o,v.ranges[i]);}
            o<<"],\"window\":{\"passes\":"<<w.passes<<",\"resolvedLOD\":["<<w.lod[0]<<','<<w.lod[1]<<','<<w.lod[2]
             <<"],\"forced\":"<<w.forced<<",\"reserved\":"<<w.reserved<<",\"bufferReject\":"<<w.rejected<<",\"lodChanges\":"<<w.changes
             <<"},\"nativeEpochTotal\":{\"passes\":"<<v.passes<<",\"resolvedLOD\":["<<v.lod[0]<<','<<v.lod[1]<<','<<v.lod[2]
             <<"],\"forced\":"<<v.forced<<",\"reserved\":"<<v.reserved<<",\"bufferReject\":"<<v.bufferReject<<",\"lodChanges\":"<<v.changes<<"}}";
        }
        o<<"],\"eventColumns\":[\"worldTick\",\"kind0LOD1Reference2NativeEpoch\",\"slot\",\"referenceBlock\",\"candidateBlock\",\"old\",\"new\",\"forced\",\"distanceSquared\",\"reservationAccepted\",\"nativeEpochBeforeEvent\",\"viewLevelBeforeEvent\"],\"recentEvents\":[";
        for(unsigned i=0;i<size;++i){if(i)o<<',';const auto& e=events[(next+events.size()-size+i)%events.size()];
            o<<'['<<e.tick<<','<<e.kind<<','<<e.slot<<','<<e.reference<<','<<e.block<<','<<e.oldValue<<','<<e.newValue<<','<<e.forced<<',';
            number(o,e.distanceSquared);o<<','<<e.reserved<<','<<e.epoch<<','<<e.level<<']';}
        o<<"]}";if(consumeWindow)window={};return o.str();
    }
};
}
