// Included once by the integrated preview; no host/guest timing changes.
#include "race_clock.h"
#include "race_clock_bridge.h"
#include "race_graphics_config.h"
#include "race_scheduler_audit.h"
#include "native_visibility_audit.h"
#include "race_snapshot.h"
#include "conversion_lifecycle_witness.h"
#include "graphics_audit.h"
#include <lib/pauseaudit.h>
#include <atomic>
#include <sstream>
#include <iomanip>
#include <string_view>
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
#include "touch_preview_bridge.h"
#include <lib/custom_music.h>
#endif
namespace glide3_race {
static driver_glide3::RaceClock clock,hudClock,configurationClock;
static driver_glide3::RaceGraphicsConfig graphicsConfig;
static uint64_t configuration=0;
static bool haveConfig=false;
#ifdef NFS_GLIDE3_HOST_RANGE_TIMING
static bool hostRangeTiming=false;
#endif
static driver_glide3::SchedulerAudit schedulerAudit;
static driver_glide3::NativeVisibilityAudit visibilityAudit;
static unsigned depth=0;
static uint64_t session=0,updates=0,presents=0;
static uint32_t hudCar=0,hudDisplayed=0,hudLap=0,hudLapStart=0;
static unsigned touchCarFlags=0;
static bool touchRacePresented=false;
static bool hudSample=false;
static uint32_t nativeEntry=0;
static uint32_t lastGameTicks=0;
static bool activeDrawing=false;
static bool witnessComplete=false;
static double lastPublish=0;
static std::atomic<uint32_t> visibility{0},request{0},completed{0};
static std::atomic<unsigned> touchState{0};
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
static std::atomic<bool> touchPursuit{false};
static std::atomic<bool> touchOnline{false};
#endif
static std::atomic<bool> touchAudit{false};
static std::atomic<bool> visible{true};
static driver_glide3::RaceSnapshot<16384> output;
static driver_glide3::RaceSnapshot<32768> costOutput;
static driver_glide3::RaceSnapshot<32768> graphicsOutput;
static std::atomic<bool> detailedWitness{false};
static std::atomic<bool> cadenceAudit{false};
static std::atomic<uint32_t> swapSerial{0};
static thread_local double swapStart=0;
struct Cadence {
    double previous=0,maxMs=0,endMs=0;
    uint32_t intervals=0,over33Ms=0,over66Ms=0;
    std::array<uint32_t,65> hist{}; // 1 ms lower bounds, final bin >=64 ms
    void add(double elapsed,double now) {
        ++intervals;
        ++hist[unsigned(std::min(elapsed,64.0))];
        over33Ms+=elapsed>33;
        over66Ms+=elapsed>66;
        if(elapsed>maxMs){maxMs=elapsed;endMs=now;}
    }
    void sample(double now) {
        if(previous && now>=previous)add(now-previous,now);
        previous=now;
    }
    void writeWindow(std::ostream& out) {
        out<<"{\"intervals\":"<<intervals<<",\"over33Ms\":"<<over33Ms<<",\"over66Ms\":"<<over66Ms
           <<",\"maxMs\":"<<maxMs<<",\"maxEndMonotonicMs\":"<<endMs<<",\"hist\":[";
        for(size_t i=0;i<hist.size();++i){if(i)out<<',';out<<hist[i];}
        out<<"]}";
        hist.fill(0);
        intervals=over33Ms=over66Ms=0;
        maxMs=endMs=0;
    }
};
static Cadence worldCadence,swapRequestCadence,swapCost;
struct SwapWindow {
    uint32_t previousTick=0,peakTicks=0;
    double peakGap=0,previousEnd=0,peakStart=0,peakEnd=0,peakPriorEnd=0;
    std::array<uint32_t,10> groups{};
    std::array<char,64> sequence{};
    size_t size=0;
    void sample(uint32_t tick,double start,double end) {
        if(previousEnd && end>=previousEnd && tick>=previousTick){
            const auto count=tick-previousTick;
            const auto bin=std::min(count,9u);
            ++groups[bin];
            if(size<sequence.size())sequence[size++]=char('0'+bin);
            if(end-previousEnd>peakGap){
                peakGap=end-previousEnd;peakTicks=count;peakPriorEnd=previousEnd;
                peakStart=start;peakEnd=end;
            }
        }
        previousTick=tick;
        previousEnd=end;
    }
    void writeWindow(std::ostream& out) {
        out<<"{\"groups0To8AndOverflow\":[";
        for(size_t i=0;i<groups.size();++i){if(i)out<<',';out<<groups[i];}
        out<<"],\"firstSequence\":\""<<std::string_view(sequence.data(),size)
           <<"\",\"peak\":{\"priorEndMs\":"<<peakPriorEnd<<",\"callBeginMs\":"<<peakStart
           <<",\"callEndMs\":"<<peakEnd<<",\"ticks\":"<<peakTicks<<"}}";
        groups.fill(0);
        size=0;
        peakGap=peakPriorEnd=peakStart=peakEnd=0;
        peakTicks=0;
    }
};
static SwapWindow swapWindow;
static uint32_t cadenceVisibility=0;
static void resetCadence() {
    if(!cadenceAudit.load(std::memory_order_relaxed))return;
    worldCadence={};swapRequestCadence={};swapCost={};swapWindow={};
}
void beginSwap() {
    if(cadenceAudit.load(std::memory_order_relaxed))swapStart=activeDrawing?emscripten_get_now():0;
}
UpdateScope::UpdateScope():work(win32::webperf::OwnerWork::WorldUpdate),start(emscripten_get_now()){}
UpdateScope::~UpdateScope(){
    const auto us=uint64_t(std::max(0.,emscripten_get_now()-start)*1000);
    using namespace driver_glide3::diagnostics;
    counts[WorldUpdate].fetch_add(1,std::memory_order_relaxed);micros[WorldUpdate].fetch_add(us,std::memory_order_relaxed);
    auto old=maximum[WorldUpdate].load(std::memory_order_relaxed);
    while(old<us && !maximum[WorldUpdate].compare_exchange_weak(old,us,std::memory_order_relaxed)){}
}
static std::string totals(const driver_glide3::RaceClockTotals& t) {
    std::ostringstream s;s<<std::setprecision(10)<<"{\"validRealSeconds\":"<<t.realMs/1000
      <<",\"simulationSeconds\":"<<t.simulationTicks/64<<",\"currentLapSeconds\":"<<t.lapTicks/64
      <<",\"simulationPerReal\":";
    if(t.realMs>=5000)s<<t.simulationTicks/64/(t.realMs/1000);else s<<"null";
    s<<",\"lapPerReal\":";if(t.lapRealMs>=5000)s<<t.lapTicks/64/(t.lapRealMs/1000);else s<<"null";
    // Two endpoint ticks plus two observed sampling gaps. Never infer a
    // visible-frame/HUD rate from the number of presentation API requests.
    // Report a bound, not a hard-coded assertion of 60Hz/1% accuracy.
    s<<",\"endpointToleranceRatio\":";
    if(t.realMs>=5000)s<<(2./64+2*t.maxIntervalMs/1000)/(t.realMs/1000);else s<<"null";
    s<<",\"largestValidSampleGapMs\":"<<t.maxIntervalMs;
    s<<",\"worldUpdates\":"<<t.updates<<",\"presentationRequests\":"<<t.presents
     <<",\"intervals\":"<<t.intervals<<",\"excludedSeconds\":"<<t.excludedMs/1000
     <<",\"excludedIntervals\":"<<t.breaks<<",\"discontinuities\":"<<t.resets<<",\"lapOrCarChanges\":"<<t.laps<<",\"suspensionOrVisibilityBreaks\":"<<t.gaps<<",\"configurationChanges\":"<<t.configurations
     <<",\"excludedIntervalsByReason\":[";
    for(unsigned i=0;i<8;++i){if(i)s<<',';s<<t.excluded[i];}s<<"]}";return s.str();
}
static void publish(const driver_glide3::RaceClockSample& current,uint32_t ticket) {
    win32::webperf::OwnerScope work(win32::webperf::OwnerWork::Diagnostics);
    if(driver_glide3::graphics_audit::enabled){
        using namespace driver_glide3;
        const auto begun=emscripten_get_now();
        std::ostringstream g;g.precision(15);
        g<<"{\"atMonotonicMs\":"<<current.now<<",\"build\":\""<<NFS_WEB_BUILD_ID<<"\",\"backend\":\""<<BackendIdentity::profile
         <<"\",\"graphics\":"<<(haveConfig?graphicsConfig.json():"null")<<",\"configurationScope\":\"last native race-scope snapshot, not menu drafts\",\"hudConsumerObserved\":"<<(hudCar?"true":"false")
         <<",\"modelIdentity\":\"not observed\",\"wheelAnimationState\":\"not observed\",\"activeCameraName\":\"not resolved; options are not active camera identity\",\"categories\":[";
        for(unsigned i=0;i<cost::CategoryCount;++i){if(i)g<<',';g<<'"'<<cost::categoryNames[i]<<'"';}
        g<<"],\"viewportSource\":\"full target viewport set by bindTarget; mirror uses clip, not a separately queried viewport\",\"audit\":"<<graphics_audit::bank.json();
        g<<",\"serializationMs\":"<<(emscripten_get_now()-begun)<<'}';
        const auto text=g.str();
        if(!graphicsOutput.publish(text.data(),text.size()) && graphicsOutput.publicationFailures()==1)
            std::fprintf(stderr,"[graphics-audit-publication-error] bytes=%zu capacity=32768; prior snapshot retained; renderer unaffected\n",text.size());
        graphics_audit::bank.resetWindow();
    }
    const auto window=clock.takeWindow(),hudWindow=hudClock.takeWindow();
    const auto schedulerWindow=schedulerAudit.takeWindow();
    std::ostringstream s;s<<"{\"clock\":\"worker emscripten_get_now monotonic ms; independent of guest SDL_GetTicks\","
     "\"units\":\"64 ticks/second: native 0x489750 formatter; world INC 0x4c4a9c\","
     "\"raceClock\":\"current lap elapsed = [0x7d3684]-[HUD car+0x238], native 0x483113; lap changes excluded\","
     "\"confidence\":\"native-consumer-derived units; phase from native loop/flags/HUD; no physical-speed or visual certification\","
     "\"reasonNames\":[\"active\",\"outside race\",\"countdown\",\"pause\",\"hidden\",\"finishing\",\"nonstandard mode\",\"unidentified HUD car\"],"
     <<std::setprecision(15)<<"\"sampleMonotonicMs\":"<<current.now<<",\"previousPublicationMonotonicMs\":"<<lastPublish<<",\"session\":"<<session<<",\"reason\":"<<current.reason<<",\"ticks\":"<<current.ticks
     <<",\"lap\":"<<current.lap<<",\"hudCar\":"<<hudCar<<",\"lastDisplayedHudTicks\":"<<hudDisplayed
     <<",\"build\":\""<<NFS_WEB_BUILD_ID<<"\",\"driver\":\"THRASH Glide3x Modern 1.3.0\",\"backend\":\""<<driver_glide3::BackendIdentity::profile
     <<"\",\"configurationSequence\":"<<configuration<<",\"graphicsObservedInRaceLoop\":"<<(haveConfig?"true":"false")<<",\"graphics\":"<<(haveConfig?graphicsConfig.json():"null")
     <<",\"windowResetsOnConfigurationChange\":true,\"totalScope\":\"lifetime valid intervals; may mix configurations, use configurationTotal for the current configuration\",\"configurationTotal\":"<<totals(configurationClock.total)
     <<",\"hudDisplayMayHoldCompletedLap\":true,\"window\":"<<totals(window)<<",\"total\":"<<totals(clock.total)
     <<",\"scheduler\":{\"stageOrder\":[\"native48ed8eDeadlineResets\",\"inputSequence79c4ac\",\"signals5efdf4\",\"halfSignals5efdf8\",\"inputFrameTokens560104\",\"worldTicks7d3684\"],\"timerStep16_16Ms\":"<<schedulerAudit.last.step16
     <<",\"window\":"<<schedulerWindow.json()<<",\"configurationTotal\":"<<schedulerAudit.total.json()<<",\"note\":\"sampled native counters; only world ticks/64 are game seconds; target is inclusive and update sample precedes cursor commit; no pacing change\"}"
     <<",\"nativeVisibility\":"<<visibilityAudit.json()
     <<",\"displayedHUDWindow\":"<<totals(hudWindow)<<",\"displayedHUDTotal\":"<<totals(hudClock.total);
#ifdef NFS_GLIDE3_HOST_RANGE_TIMING
    s<<",\"hostRangeTiming\":"<<(hostRangeTiming?"true":"false");
#endif
    if(cadenceAudit.load(std::memory_order_relaxed)){
        s<<",\"cadence\":{\"world\":";
        worldCadence.writeWindow(s);
        s<<",\"swapRequest\":";
        swapRequestCadence.writeWindow(s);
        s<<",\"swapCost\":";
        swapCost.writeWindow(s);
        s<<",\"updatesPerSwap\":";
        swapWindow.writeWindow(s);
        s<<'}';
    }
    s<<'}';
    const auto text=s.str();
    const auto costs=driver_glide3::cost::snapshot(current.now);
    if(!costOutput.publish(costs.data(),costs.size()) && costOutput.publicationFailures()==1)
        std::fprintf(stderr,"[draw-cost-publication-error] bytes=%zu capacity=32768; previous coherent summary retained\n",costs.size());
    if(!output.publish(text.data(),text.size()) && output.publicationFailures()==1)
        std::fprintf(stderr,"[race-clock-publication-error] summary bytes=%zu capacity=16384; prior coherent publication retained; diagnostic failure does not abort game\n",text.size());
    completed.store(ticket,std::memory_order_release);
    lastPublish=current.now;
}
NativeBlockScope::NativeBlockScope():work(win32::webperf::OwnerWork::NativeScene,activeDrawing),
    start(activeDrawing?emscripten_get_now():-1){}
NativeBlockScope::~NativeBlockScope(){
    if(start<0)return;
    using namespace driver_glide3::diagnostics;
    const auto us=uint64_t(std::max(0.,emscripten_get_now()-start)*1000);
    counts[NativeBlockPipeline].fetch_add(1,std::memory_order_relaxed);
    micros[NativeBlockPipeline].fetch_add(us,std::memory_order_relaxed);
    auto old=maximum[NativeBlockPipeline].load(std::memory_order_relaxed);
    while(old<us&&!maximum[NativeBlockPipeline].compare_exchange_weak(old,us,std::memory_order_relaxed)){}
}
void enter(){if(!depth++){
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
    custom_music::transition(custom_music::Loading);
#endif
    ++session;hudCar=0;touchCarFlags=0;touchRacePresented=false;haveConfig=false;}}
void leave(){NFS2_ASSERT(depth);--depth;
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
    if (!depth) custom_music::transition(custom_music::Stopped);
#endif
    hudCar=0;activeDrawing=false;touchState.store(0,std::memory_order_relaxed);resetCadence();win32::pauseaudit::phase(1);driver_glide3::diagnostics::tagRace(1,configuration,session);}
void native(uint32_t entry){nativeEntry=entry;}
void inputResync(win32::WinApplication* app){if(activeDrawing)schedulerAudit.resync(uint32_t(app->getMemory<uint32_t>(0x79c4ac))-uint32_t(app->getMemory<uint32_t>(0x7d3688)));}
void observeVisibility(win32::WinApplication* app,const x86::CPU& cpu,unsigned pc){
    if(!activeDrawing)return;
    // Native consumer already validated/dereferenced these records in this VM
    // invocation. No repeated global MemMap mutex lookup on the block path.
    visibilityAudit.observe(pc,cpu,[&](uint32_t p){return uint32_t(app->getMemory<uint32_t>(p));},
        [&](uint32_t p){return float(app->getMemory<float>(p));});
}
bool needsWitness(){return detailedWitness.load(std::memory_order_relaxed) && activeDrawing && !witnessComplete;}
bool activeRace(){return activeDrawing;}
#ifdef NFS_GLIDE3_HOST_RANGE_TIMING
bool sampleHostRangeTiming(win32::WinApplication& app){
    // The draw runs under the existing VM owner. Inspect live native fields
    // without adding another mapping lock or carrying a decision across draws.
    if(!activeRace() || app.getMemory<uint16_t>(0x7a22da)==0 ||
       app.getMemory<uint16_t>(0x7a2278)!=0 || app.getMemory<uint32_t>(0x55e71c)!=1 ||
       app.getMemory<uint32_t>(0x7a22e4)!=1 || app.getMemory<uint32_t>(0x7a22e0)!=3 ||
       app.getMemory<uint16_t>(0x7a22dc)!=0 || app.getMemory<uint16_t>(0x7a2296)!=0 ||
       app.getMemory<uint32_t>(0x560100)==0 || int32_t(app.getMemory<uint32_t>(0x6fd3b0))<=1)
        return false;
    const auto machines=app.getMemory<uint16_t>(0x7a2276);
    return machines>=2 && machines<=8;
}
#endif
void witness(const driver_glide3::DrawState& s,const driver_glide3::GPUVertex* v,unsigned count,
             uint32_t source,int format,unsigned alphaMin,unsigned alphaMax,float wScale,bool culled){
    // One bounded set of witnesses, not a stream of triangles or GPU queries.
    // Resolve two questions: far/sentinel depth rejection and transparency
    // inputs/state in the actual main and mirror passes. No rendered inference.
    static std::array<uint64_t,24> seen{};static unsigned used=0,wideReports=0,alphaReports=0;
    static uint32_t startTick=0;
    if(!activeDrawing || count!=3)return;
    if(used==seen.size()){witnessComplete=true;return;}
    if(!startTick)startTick=lastGameTicks;
    if(lastGameTicks<startTick || lastGameTicks-startTick>128){witnessComplete=true;return;} // first two native simulation seconds only
    float minX=v[0].x,maxX=minX,minY=v[0].y,maxY=minY;
    for(unsigned i=1;i<count;++i){minX=std::min(minX,v[i].x);maxX=std::max(maxX,v[i].x);minY=std::min(minY,v[i].y);maxY=std::max(maxY,v[i].y);}
    const bool upperWide=maxX-minX>=((*s.clip)[2]-(*s.clip)[0])*.65f && minY<(*s.clip)[3]*.5f;
    const bool alpha=alphaMin<255 || v[0].a<1 || v[1].a<1 || v[2].a<1;
    if(!upperWide && !alpha)return;
    if((upperWide && wideReports==8) || (!upperWide && alphaReports==16))return;
    // Hash only bounded diagnostic selection, never renderer state/caching.
    uint64_t key=uint64_t(source)*1099511628211ull+uint64_t(nativeEntry);
    for(auto value:{uint32_t(*s.depthMode),uint32_t(*s.depthFunc),uint32_t(*s.depthWrite),uint32_t(*s.alphaFunc),uint32_t(s.alphaRef.value_or(0)),uint32_t(*s.alphaCombine),uint32_t(upperWide),uint32_t(culled),(*s.clip)[1],(*s.clip)[3]})key=(key^value)*1099511628211ull;
    for(unsigned i=0;i<used;++i)if(seen[i]==key)return;seen[used++]=key;
    if(upperWide)++wideReports;else ++alphaReports;
    std::fprintf(stderr,"[race-raster-witness] n=%u native=0x%x role=%s ticks=%u presentation=%llu source=0x%x format=%d textureAlpha=%u..%u bounds=%g,%g,%g,%g clip=%u,%u,%u,%u target=%d depth=%d/%d write=%u scale=%g cull=%d rejected=%u combine=%d/%d alphaTest=%d ref=%d blend=%u,%u,%u,%u fog=%d vertices=",
       used,nativeEntry,upperWide?"upper-wide":"alpha-pass",lastGameTicks,static_cast<unsigned long long>(presents),source,format,alphaMin,alphaMax,minX,minY,maxX,maxY,(*s.clip)[0],(*s.clip)[1],(*s.clip)[2],(*s.clip)[3],*s.renderBuffer,*s.depthMode,*s.depthFunc,unsigned(*s.depthWrite),wScale,*s.cull,unsigned(culled),*s.colorCombine,*s.alphaCombine,*s.alphaFunc,s.alphaRef.value_or(0),(*s.blend)[0],(*s.blend)[1],(*s.blend)[2],(*s.blend)[3],*s.fog);
    std::fprintf(stderr,"filter=%d clamp=%d,%d ",*s.filter,*s.clampS,*s.clampT);
    for(unsigned i=0;i<count;++i){const auto z=driver_glide3::referenceDepth(*s.depthMode,v[i].z,v[i].q,v[i].y,wScale);
        std::fprintf(stderr,"[%g,%g,z=%g,q=%g,rgba=%g,%g,%g,%g,st=%g,%g,mappedZ=%g]",v[i].x,v[i].y,v[i].z,v[i].q,v[i].r,v[i].g,v[i].b,v[i].a,v[i].s,v[i].t,z.value_or(-1));}
    std::fputs(" CPU command witness; no GPU readback\n",stderr);
}
void hud(win32::WinApplication* app,uint32_t car,uint32_t displayedTicks){
    // This pinned native consumer has already dereferenced these exact car
    // fields in the same VM invocation. Snapshot them here, not through a
    // locking MemMap::containsRange query on every observer update.
    if(car){hudLap=app->getMemory<uint32_t>(car+0x234);hudLapStart=app->getMemory<uint32_t>(car+0x238);}
    touchCarFlags=0;
    if(car){
        // 4287c2/4287f4 set human/pursuit role bits. 43149a reads
        // transmission from the live settings row, +0x1c from 6fd52c.
        const auto flags=app->getMemory<uint8_t>(car+0x200);
        const auto config=app->getMemory<uint32_t>(car+0x220);
        if(config){
            const bool pursuit=app->getMemory<uint32_t>(0x6fd3b8)==3;
            const bool interceptor=pursuit && (flags&0x24)==0x24;
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
            touchPursuit.store(pursuit,std::memory_order_relaxed);
#endif
            touchCarFlags=1u | (interceptor?2u:0u) | (app->getMemory<uint32_t>(config+0x1c)==0?4u:0u);
        }
    }
    if constexpr (NFS_DIAGNOSTICS) conversion_lifecycle_witness::observe(app, car, session);
    hudCar=car;hudDisplayed=displayedTicks;hudSample=true;sample(app,false);hudSample=false;
}
void sample(win32::WinApplication* app,bool update,bool presentation) {
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
    if(presentation)glide3_touch::presented(*app);
#endif
    if constexpr(NFS_DIAGNOSTICS){
        driver_glide3::graphics_audit::applyRequest();
        if(presentation)driver_glide3::cost::nextFrame();
        if(update)++updates;
        if(presentation)++presents;
    }
    const auto u=[&](uint32_t a){return uint32_t(app->getMemory<uint32_t>(a));};
    driver_glide3::RaceClockSample s;
    if constexpr(NFS_DIAGNOSTICS)s.now=emscripten_get_now();
    s.session=session;s.visibility=visibility.load(std::memory_order_relaxed);
    if(NFS_DIAGNOSTICS && depth){
        const auto* device=static_cast<driver_probe::DriverApp*>(app)->graphics;
        const auto next=driver_glide3::RaceGraphicsConfig::read(u,device?device->width():0,device?device->height():0);
        if(!haveConfig || next!=graphicsConfig){
            graphicsConfig=next;haveConfig=true;++configuration;configurationClock={};schedulerAudit={};visibilityAudit={};
            resetCadence();
            driver_glide3::cost::reset(s.now);
            std::fprintf(stderr,"[race-graphics-config] atMs=%.3f session=%llu sequence=%llu build=%s driver=THRASH-Glide3x-Modern-1.3.0 backend=%s graphics=%s observedOnly=1\n",s.now,(unsigned long long)session,(unsigned long long)configuration,NFS_WEB_BUILD_ID,driver_glide3::BackendIdentity::profile,graphicsConfig.json().c_str());
        }
    }
    s.configuration=configuration;
    s.updates=updates;s.presents=presents;s.ticks=u(0x7d3684);s.car=hudCar;
    lastGameTicks=s.ticks;
    const bool car=hudCar!=0;
    if(car){s.lap=hudLap;s.lapTicks=s.ticks-hudLapStart;}
    s.reason=driver_glide3::raceClockReason(depth!=0,visible.load(std::memory_order_relaxed),u(0x7d3680)!=0,
        u(0x7d36a0)||u(0x7d36a8),u(0x7d369c)!=0,u(0x6fd3a0),car);
    win32::pauseaudit::phase(s.reason);
    if(NFS_DIAGNOSTICS && s.reason==3){
        static uint32_t read=~0u,write=~0u;
        const uint32_t nextRead=u(0x7f7474),nextWrite=u(0x7f747c);
        // Ring progress, not a claim about the selected menu row. Reads occur
        // under the existing VM owner; no lock or extra timer per draw.
        if(nextRead!=read || nextWrite!=write){read=nextRead;write=nextWrite;win32::pauseaudit::event(20,read,write,u(0x7f7480));}
    }
    activeDrawing=s.reason==0;
    if(presentation && depth && car)touchRacePresented=true;
    const bool countdown=touchRacePresented && s.reason==2 && !u(0x7d36a0) && !u(0x7d36a8) &&
                         !u(0x7d369c) && u(0x6fd3a0)<=1;
    const bool touchDriving=activeDrawing || countdown;
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
    if (depth && presentation) {
        using namespace custom_music;
        sample(app, (u(0x7d36a0) || u(0x7d36a8)) ? Suspended :
                    u(0x7d369c) ? Loading : (touchRacePresented ? Race : Loading));
    }
    const auto topology=u(0x6fd3b0);
    touchOnline.store(touchDriving && topology>=2 && topology<=4 &&
                      u(0x55e71c)==1 && u(0x7a22e0)==3,std::memory_order_relaxed);
#endif
    unsigned touch=touchDriving?touchCarFlags:0;
    if(touchDriving){
        // 48f685 publishes the original input sample. Bit 1 is the Escape
        // edge checked by 4c4e1b. A touch press can release once sampled.
        const auto inputSequence=u(0x79c4ac);
        const auto sampledInput=u(0x79c2b8+4*(inputSequence&31));
        if(sampledInput&2)touch|=8;
        // Native command flag 0x02 maps to Reset Car with the default R
        // assignment. Keep the existing slot and mode checks in EA.
        if(activeDrawing && u(0x6fd3b0)!=1 && u(0x79c354)==0x52001304)touch|=16;
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
        // EA initializes 0x160 bytes of configurable bindings at 0x48f4fe.
        // Keep browser shortcuts out of the way of both native players.
        if (update) {
            unsigned free = 0xe0;
            for (unsigned offset = 0; offset < 0x160 && free; offset += 4) {
                const auto binding = u(0x79c340 + offset);
                if ((binding & 0xff) != 4) continue;
                const auto scan = (binding >> 8) & 0xff, key = binding >> 24;
                if (scan == 0x31 || key == 'N') free &= ~0x20u;
                if (scan == 0x18 || key == 'O') free &= ~0x40u;
                if (scan == 0x2f || key == 'V') free &= ~0x80u;
            }
            touch |= free;
        } else {
            touch |= touchState.load(std::memory_order_relaxed) & 0xe0;
        }
#endif
        touch|=inputSequence<<8;
    }
    touchState.store(touch,std::memory_order_relaxed);
    // Input eligibility and pause admission above remain available in production.
    if constexpr(!NFS_DIAGNOSTICS)return;
    const auto ticket=request.load(std::memory_order_relaxed);
    if(update && touchDriving && touchState.load(std::memory_order_relaxed) && touchAudit.load(std::memory_order_relaxed)){
        // 431462..43151b copies EA's command into the car. Watch the
        // values after the native update, including the release to zero.
        const auto bytes=unsigned(app->getMemory<uint16_t>(hudCar+0x504));
        const auto steering=static_cast<int32_t>(u(hudCar+0x518));
        const auto flags=unsigned(app->getMemory<uint8_t>(hudCar+0x50d)) |
                        unsigned(app->getMemory<uint8_t>(hudCar+0x50e))<<1 |
                        unsigned(app->getMemory<uint8_t>(hudCar+0x512))<<2;
        static uint64_t priorSession=0;
        static unsigned lastBytes=0,lastFlags=0;
        static int32_t lastSteering=0;
        if(priorSession!=session || bytes!=lastBytes || steering!=lastSteering || flags!=lastFlags){
            std::fprintf(stderr,"[touch-native] tick=%u steer=%d pedals=%u,%u flags=%u state=%u countdown=%u\n",
                         s.ticks,steering,bytes&255,(bytes>>8)&255,flags,touchCarFlags,unsigned(countdown));
            priorSession=session;lastBytes=bytes;lastSteering=steering;lastFlags=flags;
        }
    }
#ifdef NFS_GLIDE3_HOST_RANGE_TIMING
    hostRangeTiming=sampleHostRangeTiming(*app);
#endif
#ifdef NFS_WEB_PERFORMANCE
    if(activeDrawing && (update || presentation))win32::webperf::ownerProgress(s.now,s.ticks,update,presentation);
#endif
    if(cadenceAudit.load(std::memory_order_relaxed)){
        if(!activeDrawing || s.visibility!=cadenceVisibility){
            if(worldCadence.previous || swapRequestCadence.previous)resetCadence();
            cadenceVisibility=s.visibility;
        }
        if(activeDrawing){
            if(update)worldCadence.sample(s.now);
            if(presentation){
                swapSerial.fetch_add(1,std::memory_order_relaxed);
                swapRequestCadence.sample(s.now);
                if(swapStart>0 && s.now>=swapStart)swapCost.add(s.now-swapStart,s.now);
                swapWindow.sample(s.ticks,swapStart,s.now);
                swapStart=0;
            }
        }
    }
    if(activeDrawing){
        if(update && win32::pauseaudit::drivingInput()){
            // 48f550 produces the original player-one control word. The
            // world uses the local racing slot filled by 4c67a0, including IPX.
            const uint32_t slot=u(0x6fd4f4);
            if(slot<8 && slot<u(0x6fd514)){
                uint32_t keys=0;
                constexpr uint32_t scanCodes[]={0x4b,0x48,0x4d,0x50};
                for(unsigned i=0;i<4;++i)
                    if(app->getMemory<uint8_t>(0x564818+scanCodes[i]))keys|=1u<<i;
                const uint32_t produced=u(0x79c338),applied=u(0x7d36f0+4*slot);
                static uint64_t previousSession=0;
                static uint32_t previousKeys=0,previousProduced=0,previousApplied=0;
                if(session!=previousSession || keys!=previousKeys || produced!=previousProduced || applied!=previousApplied){
                    win32::pauseaudit::event(30,(uint64_t(s.ticks)<<32)|keys,produced,applied);
                    previousSession=session;
                    previousKeys=keys;
                    previousProduced=produced;
                    previousApplied=applied;
                }
            }
        }
        driver_glide3::SchedulerSample a;
        constexpr uint32_t addresses[]={0x55e2d0,0x79c4ac,0x5efdf4,0x5efdf8,0x560104,0x7d3684};
        for(unsigned i=0;i<6;++i)a.counts[i]=u(addresses[i]);
        a.updates=updates;a.presents=presents;a.inputConsumed=u(0x7d3688);a.target=u(0x7d36ac);a.cursor=u(0x7d36b0);
        a.deadline=u(0x79c178);a.hostTicks=uint32_t(SDL_GetTicks());a.step16=u(0x79c170);schedulerAudit.sample(a);
    }else schedulerAudit.pause();
    driver_glide3::diagnostics::tagRace(s.reason,configuration,session);
    if(driver_glide3::graphics_audit::enabled)driver_glide3::graphics_audit::bank.tag({s.reason,configuration,session});
    driver_glide3::cost::tag(s.reason,configuration,session);
    clock.sample(s);
    configurationClock.sample(s);
    if(hudSample || s.reason){
        auto h=s;h.ticks=hudDisplayed;h.lapTicks=hudDisplayed;
        // The native HUD intentionally holds a completed lap. That display
        // is not a running clock; exclude it until the current elapsed value
        // is selected again. Never infer this from a missing log/frame.
        if(!h.reason && hudDisplayed!=s.lapTicks)h.reason=7;
        hudClock.sample(h);
    }
    if(s.now-lastPublish>=5000 || ticket!=completed.load(std::memory_order_relaxed))publish(s,ticket);
}
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_glide3_race_visibility(int state){
    glide3_race::visible.store(state!=0,std::memory_order_relaxed);glide3_race::visibility.fetch_add(1,std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_glide3_race_request(){return glide3_race::request.fetch_add(1,std::memory_order_relaxed)+1;}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_glide3_race_completed(){return glide3_race::completed.load(std::memory_order_acquire);}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_glide3_race_witness(int value){glide3_race::detailedWitness.store(value!=0,std::memory_order_relaxed);}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_glide3_cadence_audit(int value){glide3_race::cadenceAudit.store(value!=0,std::memory_order_relaxed);}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_glide3_swap_serial(){return glide3_race::swapSerial.load(std::memory_order_relaxed);}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_touch_state(){return glide3_race::touchState.load(std::memory_order_relaxed);}
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_touch_pursuit(){return glide3_race::touchPursuit.load(std::memory_order_relaxed);}
extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_touch_online(){return glide3_race::touchOnline.load(std::memory_order_relaxed);}
#endif
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_touch_audit(int enabled){glide3_race::touchAudit.store(enabled!=0,std::memory_order_relaxed);}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_glide3_graphics_audit(int value){driver_glide3::graphics_audit::requested.store(value!=0,std::memory_order_relaxed);}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_glide3_graphics_snapshot(){return glide3_race::graphicsOutput.read();}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_glide3_graphics_status(){return glide3_race::graphicsOutput.readStatus();}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_glide3_race_snapshot(){return glide3_race::output.read();}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_glide3_race_snapshot_status(){return glide3_race::output.readStatus();}
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_glide3_cost_snapshot(){return glide3_race::costOutput.read();}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_glide3_cost_snapshot_status(){return glide3_race::costOutput.readStatus();}
