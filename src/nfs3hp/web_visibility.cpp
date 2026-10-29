#include "web_visibility.h"
#include <cmath>
#include <lib/diagnosticsnapshot.h>
#include <sstream>
#include <cstring>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

namespace nfs3hp {
namespace {
const char* viewName(unsigned n) {static const char* labels[]={"Full","Far","Medium","Close"};return n<4 ? labels[n] : "Unknown";}
win32::DiagnosticSnapshot<65536> published;
std::string number(float value) {if(!std::isfinite(value))return "null";std::ostringstream out;out.precision(8);out<<value;return out.str();}
}
void VisibilityTrace::record(const Event& event)
{
    events[eventNext]=event;eventNext=(eventNext+1)%events.size();eventSize=std::min(eventSize+1,unsigned(events.size()));
}
void VisibilityTrace::transition(unsigned state,uint64_t nowMs)
{
    if(block>=512) return; // Diagnostic capacity only, never an engine limit.
    auto& old=previous[slot][block];
    if(old && old!=state) record({nowMs,slot,block,unsigned(old),state,std::sqrt(std::max(0.f,distanceSquared)),0});
    old=state;
}
void VisibilityTrace::report(uint64_t nowMs,bool print)
{
    ++reportCount;lastWindow=nowMs;if(print)lastReport=nowMs;
    history[historyNext]={nowMs,views};historyNext=(historyNext+1)%history.size();historyCount=std::min(historyCount+1,unsigned(history.size()));
    const auto json=recentJSON(nowMs);
    if(!published.publish(json.data(),json.size())) {
        const char error[]="{\"error\":\"visibility snapshot exceeds 65536 bytes\"}";
        published.publish(error,sizeof(error)-1);
    }
    for(unsigned n=0;n<views.size();++n) {
        auto& v=views[n];auto& c=v.counts;if(!c.passes) continue;
        if(print) SDL_Log("[visibility] report=%u elapsedMs=%llu viewSlot=%u view=0x%x kind=%u currentBlock=%u lastFRDIndex=%u ViewDistance=%s(%u) HorizonIndex=%u CarDetailIndex=%u EffectsIndex=%u MirrorIndex=%u plane2c=%.6g range30=%.6g blockCutoff34=%.6g lod40=%.6g lod44=%.6g poolUsed=%u poolLimit=3211264 geometryUsed=%u geometryCapacity=%u passes=%u listEntries=%u listExcluded=%u candidates=%u distanceReject=%u geometryReject=%u bufferReject=%u acceptedRoutes=%u LODfar0=%u LODmid1=%u LODnear2=%u lodAuto=%u lodForced=%u invalid=%u (30s cadence; recent windows available at download)",
            reportCount,(unsigned long long)(nowMs-began),n,v.pointer,v.kind,v.currentBlock,v.lastBlock,viewName(v.viewLevel),v.viewLevel,v.horizon,v.carDetail,v.effects,v.mirror,
            double(v.plane2c),double(v.range30),double(v.cutoff34),double(v.lod40),double(v.lod44),v.poolUsed,v.geometryUsed,v.geometryCapacity,
            c.passes,c.listEntries,c.listExcluded,c.candidates,c.distance,c.geometry,c.bufferReject,c.accepted,c.lod[0],c.lod[1],c.lod[2],c.lodAuto,c.lodForced,c.invalid);
        c={};
    }
    configPending=false;
}
std::string VisibilityTrace::recentJSON(uint64_t nowMs) const
{
    std::ostringstream out;out<<"{\"publishedAtMs\":"<<nowMs<<",\"startedAtMs\":"<<began<<",\"windowLimit\":6,\"eventLimit\":32,\"windows\":[";
    for(unsigned i=0;i<historyCount;++i) {
        const auto& w=history[(historyNext+history.size()-historyCount+i)%history.size()];
        if(i)out<<',';out<<"{\"endMs\":"<<w.end<<",\"views\":[";bool first=true;
        for(unsigned n=0;n<w.views.size();++n) {
            const auto& v=w.views[n];const auto& c=v.counts;if(!c.passes)continue;
            if(!first)out<<',';first=false;
            out<<"{\"slot\":"<<n<<",\"block\":"<<v.currentBlock<<",\"lastFRDIndex\":"<<v.lastBlock
               <<",\"viewLevel\":"<<v.viewLevel<<",\"ViewDistance\":\""<<viewName(v.viewLevel)<<"\",\"horizon\":"<<v.horizon
               <<",\"size\":["<<v.width<<','<<v.height<<"],\"angleIndex\":"<<v.angleIndex
               <<",\"cutoff\":"<<number(v.cutoff34)<<",\"lod\":["<<number(v.lod40)<<','<<number(v.lod44)
               <<"],\"projection\":["<<number(v.projection[0])<<','<<number(v.projection[1])<<','<<number(v.projection[2])<<','<<number(v.projection[3])
               <<"],\"clipRaw\":["<<v.clip[0]<<','<<v.clip[1]<<','<<v.clip[2]<<','<<v.clip[3]
               <<"],\"passes\":"<<c.passes<<",\"excluded\":"<<c.listExcluded<<",\"distanceReject\":"<<c.distance
               <<",\"geometryReject\":"<<c.geometry<<",\"bufferReject\":"<<c.bufferReject<<",\"accepted\":"<<c.accepted
               <<",\"lodCounts\":["<<c.lod[0]<<','<<c.lod[1]<<','<<c.lod[2]<<"],\"lodForced\":"<<c.lodForced
               <<",\"geometryUsed\":"<<v.geometryUsed<<",\"geometryCapacity\":"<<v.geometryCapacity<<'}';
        }
        out<<"]}";
    }
    out<<"],\"events\":[";
    for(unsigned i=0;i<eventSize;++i) {
        const auto& e=events[(eventNext+events.size()-eventSize+i)%events.size()];if(i)out<<',';
        out<<"{\"atMs\":"<<e.time<<",\"kind\":"<<e.kind<<",\"slot\":"<<e.slot<<",\"block\":"<<e.block
           <<",\"old\":"<<e.oldState<<",\"next\":"<<e.newState<<",\"distance\":"<<number(e.distance)<<'}';
    }
    out<<"]}";return out.str();
}
void VisibilityTrace::observe(win32::WinApplication& app,const x86::CPU& cpu,unsigned pc,uint64_t nowMs)
{
    auto u=[&](unsigned p){return x86::reg32(app.getMemory<x86::reg32>(p));};
    auto f=[&](unsigned p){return float(app.getMemory<float>(p));};
    if(!started) {started=true;began=lastReport=nowMs;}
    if(pc==0x41cdc0) {
        if(!win32::MemMap::containsRange(0x5dd830,16) || !win32::MemMap::containsRange(0x6fbc1c,0x18)) {++all.invalid;return;}
        const unsigned p=u(0x5dd830);slot=p==0x5dd0e0 ? 0 : p==0x5dd134 ? 1 : 2;
        auto& v=views[slot];block=UINT32_MAX;currentLod=UINT32_MAX;
        if(!win32::MemMap::containsRange(p,0x48)) {++all.invalid;return;}
        const std::array<unsigned,10> key{u(0x6fd1e4),u(0x6fd1e8),u(0x6fbc28),u(0x6fbc2c),u(0x6fbc1c),u(0x6fbc30),u(0x6fd1d8),u(0x6fbc40),u(p+0x34),u(p+0x40)};
        const bool changed=!haveConfig[slot] || key!=lastConfig[slot];
        // Finish the old epoch before attaching new settings to its counters.
        if(changed && haveConfig[slot] && v.counts.passes)report(nowMs,false);
        if(v.pointer && v.currentBlock!=u(p+0x10)) record({nowMs,slot,0,v.currentBlock,u(p+0x10),0,1});
        v.pointer=p;v.kind=u(p);v.currentBlock=u(p+0x10);v.lastBlock=u(0x5dd83c);
        v.viewLevel=u(0x6fbc28);v.horizon=u(0x6fbc2c);v.carDetail=u(0x6fbc1c);v.effects=u(0x6fbc30);v.mirror=u(0x6fd1d8);
        v.plane2c=f(p+0x2c);v.range30=f(p+0x30);v.cutoff34=f(p+0x34);v.lod40=f(p+0x40);v.lod44=f(p+0x44);
        v.poolUsed=u(0x552e00);
        v.width=u(0x6fd1e4);v.height=u(0x6fd1e8);v.angleIndex=u(0x6fbc40);
        for(unsigned i=0;i<4;++i)v.projection[i]=f(0x56009c+i*4);
        v.clip={int(u(0x7d34fc)),int(u(0x7d350c)),int(u(0x7d3504)),int(u(0x7d3500))};
        if(changed) {
            configPending=true;
            if(!haveConfig[slot] || nowMs-lastConfigLog>=1000) {
                SDL_Log("[visibility config] viewSlot=%u ViewDistance=%s(%u) size=%ux%u cutoff=%.6g lod=%.6g,%.6g (observed engine state; no settings written)",
                    slot,viewName(v.viewLevel),v.viewLevel,v.width,v.height,double(v.cutoff34),double(v.lod40),double(v.lod44));
                lastConfigLog=nowMs;
            }
            lastConfig[slot]=key;haveConfig[slot]=true;
        }
        const auto base=u(0x55fe34),head=u(0x55fe38);
        v.geometryUsed=head>=base ? head-base : UINT32_MAX;v.geometryCapacity=u(0x7a3d04);
        ++v.counts.passes;++all.passes;return;
    }
    auto& c=views[slot].counts;
    if(pc==0x41ce1d) {
        ++c.listEntries;++all.listEntries;
        if(x86::sreg32(cpu.edi)==-1) {++c.listExcluded;++all.listExcluded;}return;
    }
    if(pc==0x41ce26) {block=cpu.edi;currentLod=UINT32_MAX;++c.candidates;++all.candidates;return;}
    if(pc==0x41ce6a) {
        if(win32::MemMap::containsRange(cpu.ebp-0x20,4)) distanceSquared=f(cpu.ebp-0x20);
        else {++c.invalid;++all.invalid;}
        if(cpu.flags.cf) {++c.distance;++all.distance;transition(1,nowMs);}return;
    }
    if(pc==0x41ce85 && !cpu.flags.zf) {++c.geometry;++all.geometry;transition(2,nowMs);return;}
    if(pc==0x41ceb5) {
        currentLod=cpu.eax;
        if(win32::MemMap::containsRange(cpu.ebp-0x24,4)) {
            const unsigned entry=u(cpu.ebp-0x24);
            if(win32::MemMap::containsRange(entry,4)) {
                if((u(entry)>>16)==0xffff) {++c.lodAuto;++all.lodAuto;}
                else {++c.lodForced;++all.lodForced;}
            } else {++c.invalid;++all.invalid;}
        } else {++c.invalid;++all.invalid;}
        if(currentLod<3) {++c.lod[currentLod];++all.lod[currentLod];}
        else {++c.invalid;++all.invalid;}return;
    }
    if(pc==0x41cf47) {
        if(cpu.flags.zf) {++c.bufferReject;++all.bufferReject;transition(3,nowMs);}
        else {++c.accepted;++all.accepted;if(currentLod<3)transition(4+currentLod,nowMs);}
        return;
    }
    if(pc==0x41d17d && (reportCount==0 || configPending || nowMs-lastWindow>=5000))
        report(nowMs,reportCount==0 || nowMs-lastReport>=30000);
}
void observeModernVisibility(win32::WinApplication& app,const x86::CPU& cpu,unsigned pc)
{
    static VisibilityTrace trace;
    // Only the completed native view pass needs a clock read. Events share that
    // bounded diagnostic clock; game/simulation timers are never modified.
    static uint64_t now=0;
    if(pc==0x41cdc0 || pc==0x41d17d) now=SDL_GetTicks();
    trace.observe(app,cpu,pc,now);
}
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_web_visibility_snapshot()
{
    static thread_local char buffer[65536];
    static thread_local std::string result;
    const auto status=nfs3hp::published.read(buffer,sizeof(buffer));
    using Result=win32::DiagnosticSnapshot<65536>::Result;
    if(status==Result::Empty)return "{\"status\":\"waiting-for-native-view\"}";
    if(status==Result::Busy)return "{\"status\":\"busy\"}";
    if(status!=Result::Ready)return "{\"status\":\"snapshot-error\"}";
    result="{\"status\":\"ready\",\"readAtMs\":"+std::to_string(SDL_GetTicks())+",\"snapshot\":"+buffer+"}";
    return result.c_str();
}
