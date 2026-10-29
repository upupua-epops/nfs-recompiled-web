#ifndef NFS3HP_WEB_VISIBILITY_H
#define NFS3HP_WEB_VISIBILITY_H
#include <lib/winapp.h>
#include <array>
#include <string>
namespace nfs3hp {
struct VisibilityCounts {
    unsigned passes=0,listEntries=0,listExcluded=0,candidates=0,distance=0,geometry=0,bufferReject=0,accepted=0,invalid=0;
    std::array<unsigned,3> lod{};
    unsigned lodAuto=0,lodForced=0;
};
// Read-only observer. No guest data, CPU flags/FPU or graphics state is changed.
class VisibilityTrace {
public:
    void observe(win32::WinApplication&,const x86::CPU&,unsigned pc,uint64_t nowMs);
    const VisibilityCounts& totals() const {return all;}
    unsigned reports() const {return reportCount;}
    unsigned recentWindows() const {return historyCount;}
    std::string recentJSON(uint64_t nowMs) const;
private:
    struct View {
        VisibilityCounts counts;
        unsigned pointer=0,kind=0,currentBlock=0,viewLevel=0,horizon=0,carDetail=0,effects=0,mirror=0,lastBlock=0,poolUsed=0;
        unsigned geometryUsed=0,geometryCapacity=0;
        float range30=0,cutoff34=0,lod40=0,lod44=0,plane2c=0;
        unsigned width=0,height=0,angleIndex=0;
        std::array<float,4> projection{};
        std::array<int,4> clip{};
    };
    struct Window {uint64_t end=0;std::array<View,3> views;};
    std::array<Window,6> history{};
    unsigned historyCount=0,historyNext=0;
    struct Event {uint64_t time=0;unsigned slot=0,block=0,oldState=0,newState=0;float distance=0;unsigned kind=0;};
    std::array<Event,32> events{};
    unsigned eventNext=0,eventSize=0;
    std::array<View,3> views{};
    std::array<std::array<unsigned char,512>,3> previous{};
    VisibilityCounts all;
    unsigned slot=0,block=UINT32_MAX,currentLod=UINT32_MAX,reportCount=0;
    uint64_t began=0,lastReport=0,lastWindow=0,lastConfigLog=0;
    std::array<std::array<unsigned,10>,3> lastConfig{};
    std::array<bool,3> haveConfig{};
    bool started=false;
    bool configPending=false;
    float distanceSquared=0;
    void transition(unsigned state,uint64_t nowMs);
    void report(uint64_t nowMs,bool print);
    void record(const Event& event);
};
void observeModernVisibility(win32::WinApplication&,const x86::CPU&,unsigned pc);
}
#endif
