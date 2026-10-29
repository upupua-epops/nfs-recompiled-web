// Fog math and the real queued-draw snapshot helper; no window, GL or game.
#include <lib/gliderenderer.h>
#include <lib/webfog.h>
#include <cstdio>
#include <cmath>
#include <limits>
extern "C" int nfs_web_set_fog_level(unsigned);

int main(int argc,char** argv)
{
    using namespace win32;
    NFS2_ASSERT(webFogLevel()==FogLevel::Original);
    for (unsigned level:{0u,1u,2u,3u,4u}) {NFS2_ASSERT(nfs_web_set_fog_level(level)==1 && unsigned(webFogLevel())==level);}
    NFS2_ASSERT(nfs_web_set_fog_level(5)==0 && webFogLevel()==FogLevel::Extreme);
    NFS2_ASSERT(nfs_web_set_fog_level(UINT32_MAX)==0 && webFogLevel()==FogLevel::Extreme);
    NFS2_ASSERT(nfs_web_set_fog_level(1)==1);
    GlideFog fog;
    NFS2_ASSERT(!fog.mode && !fog.tableLoaded && fog.factor(.5f)==0);
    std::array<uint8_t,64> upload{};upload.fill(87);fog.upload(upload.data());
    upload.fill(255);NFS2_ASSERT(fog.tableLoaded && fog.table.front()==87 && fog.table.back()==87);
    for (unsigned mode : {0u,2u}) NFS2_ASSERT(GlideFog::supportedMode(mode));
    for (unsigned mode : {1u,3u,0x102u,0x202u,UINT32_MAX}) NFS2_ASSERT(!GlideFog::supportedMode(mode));
    fog.mode=2;fog.tableLoaded=true;
    for (unsigned i=0;i<64;++i) fog.table[i]=i*4;
    // Independent documented node formula; test every endpoint and reciprocal-W
    // midpoint. World-W midpoint must not be confused with reciprocal midpoint.
    for (unsigned i=0;i<64;++i) {
        const float q=float((8-(i&3))/std::ldexp(1.,3+(i>>2)));
        NFS2_ASSERT(std::abs(glideFogTablePosition(q)-i)<1e-5);
        NFS2_ASSERT(std::abs(fog.factor(q)-fog.table[i]/255.f)<1e-6);
        if (i<63) {
            const float next=float((8-((i+1)&3))/std::ldexp(1.,3+((i+1)>>2)));
            NFS2_ASSERT(std::abs(glideFogTablePosition((q+next)*.5f)-(i+.5f))<1e-5);
            NFS2_ASSERT(std::abs(fog.factor((q+next)*.5f)-(fog.table[i]+fog.table[i+1])/510.f)<1e-6);
        }
    }
    NFS2_ASSERT(glideFogTablePosition(2)==0 && glideFogTablePosition(0)==63);
    NFS2_ASSERT(glideFogTablePosition(-1)==63 && glideFogTablePosition(1e-20f)==63);
    // Sweep using an independent frexp-based reference, including power-of-two
    // boundaries and nonuniform tables. The same tested bit expression is GLSL.
    for (unsigned i=0;i<64;++i) fog.table[i]=(i*37)%256;
    for (unsigned n=0;n<=20000;++n) {
        float q=std::exp2(-16.f*n/20000.f);int exponent;
        const float mantissa=std::frexp(q,&exponent);
        const float expected=std::clamp(-4.f*exponent+8.f*(1.f-mantissa),0.f,63.f);
        NFS2_ASSERT(std::abs(glideFogTablePosition(q)-expected)<1e-5);
    }
    const auto original=fog;
    std::vector<DrawCall> calls;
    DrawCall draw{};draw.fog=fog;
    appendGlideDrawCall(calls,draw);NFS2_ASSERT(calls.empty());
    draw.lastTriangle=3;appendGlideDrawCall(calls,draw);
    fog.mode=0;draw.fog=fog;appendGlideDrawCall(calls,draw);
    NFS2_ASSERT(calls.size()==1 && calls[0].fog==original);
    draw.lastTriangle=6;appendGlideDrawCall(calls,draw);
    fog.mode=2;fog.color=0x123456;fog.table.fill(128);draw.fog=fog;
    draw.lastTriangle=9;appendGlideDrawCall(calls,draw);
    fog.table.fill(255);fog.color=0xffffff;
    NFS2_ASSERT(calls.size()==3 && calls[0].fog==original);
    NFS2_ASSERT(calls[1].fog.mode==0 && calls[1].fog.factor(.01f)==0);
    NFS2_ASSERT(calls[2].fog.color==0x123456 && calls[2].fog.table[0]==128);
    // New renderer defaults Off; clearing frame batches must not reset the
    // caller's persistent state, while snapshots remain independent of reuse.
    calls.clear();NFS2_ASSERT(fog.mode==2 && GlideFog{}.mode==0);
    fog.table.fill(0);NFS2_ASSERT(fog.factor(.01f)==0);
    fog.table.fill(255);NFS2_ASSERT(fog.factor(.01f)==1);
    // Actual reported samples require entries 41..43. This synthetic table is
    // explicitly a fixture, not a reconstruction of the user's Hometown table.
    for (unsigned i=0;i<64;++i) fog.table[i]=i*4;
    for (float q : {.000771214f,.000771212f,.000691209f}) {
        const unsigned lo=q>6.f/8192 ? 41 : 42;
        const float upper=float(8-(lo&3))/8192;
        const float lower=float(8-((lo+1)&3))/8192;
        const float weight=(upper-q)/(upper-lower);
        const float expected=(fog.table[lo]*(1-weight)+fog.table[lo+1]*weight)/255;
        NFS2_ASSERT(std::abs(fog.factor(q)-expected)<1e-6);
        NFS2_ASSERT(std::abs(glideFogTablePosition(q)-(lo+weight))<1e-5);
        fog.mode=0;NFS2_ASSERT(fog.factor(q)==0);fog.mode=2;
        NFS2_ASSERT(std::abs(fog.factor(q)-expected)<1e-6);
    }
    fog.color=0xff86868c;const auto rgb=fog.rgb();
    NFS2_ASSERT(rgb[0]==134/255.f && rgb[1]==134/255.f && rgb[2]==140/255.f);
    fog.color=0x0086868c;NFS2_ASSERT(rgb==fog.rgb()); // Color alpha never attenuates fog opacity.
    // Perspective-correct interpolation becomes screen-linear ONLY with the
    // actual constant clip W=1. Interpolating W or applying perspective twice
    // would produce different results on this deliberately nonuniform triangle.
    const float q[]={.5f,.25f,.125f},lambda[]={.2f,.3f,.5f};
    float affineQ=0,weightedW=0,doubleNumerator=0,doubleDenominator=0;
    for (unsigned i=0;i<3;++i) {
        affineQ+=lambda[i]*q[i];weightedW+=lambda[i]/q[i];
        doubleNumerator+=lambda[i]*q[i]*q[i];doubleDenominator+=lambda[i]*q[i];
    }
    NFS2_ASSERT(std::abs(affineQ-.2375f)<1e-7);
    NFS2_ASSERT(std::abs(affineQ-1/weightedW)>.05f);
    NFS2_ASSERT(std::abs(affineQ-doubleNumerator/doubleDenominator)>.05f);
    // Density transform: exact identity, stable order including tiny f and
    // saturation; independent optical-depth reference uses double precision.
    for (float f:{0.f,std::numeric_limits<float>::denorm_min(),1e-12f,1e-7f,.44f,.46f,.71f,.77f,.99999994f,1.f}) {
        NFS2_ASSERT(fogLevelOpacity(f,0)==0 && fogLevelOpacity(f,1)==f);
        const float medium=fogLevelOpacity(f,2),high=fogLevelOpacity(f,3);
        NFS2_ASSERT(f<=medium && medium<=high && high<=1);
        if(f>=.1f && f<=.9f) NFS2_ASSERT(f<medium && medium<high);
        NFS2_ASSERT(std::abs(medium-(1-std::pow(1-double(f),2)))<2e-7);
        NFS2_ASSERT(std::abs(high-(1-std::pow(1-double(f),3)))<2e-7);
        const float extreme=fogLevelOpacity(f,4);
        NFS2_ASSERT(high<=extreme && extreme<=1 && std::abs(extreme-(1-std::pow(1-double(f),5)))<3e-7);
    }
    float lastMedium=0,lastHigh=0,lastExtreme=0;
    for (unsigned i=0;i<=100000;++i) {
        const float f=float(i)/100000,m=fogLevelOpacity(f,2),h=fogLevelOpacity(f,3);
        const float e=fogLevelOpacity(f,4);
        NFS2_ASSERT(f<=m && m<=h && h<=e && e<=1 && m>=lastMedium && h>=lastHigh && e>=lastExtreme);
        lastMedium=m;lastHigh=h;lastExtreme=e;
    }
    for (int invalid:{-1,5,999}) NFS2_ASSERT(fogLevelOpacity(.5f,invalid)==-1);
    for (float invalid:{-1.f,1.01f,std::numeric_limits<float>::quiet_NaN()}) NFS2_ASSERT(fogLevelOpacity(invalid,2)==-1);
    fog.mode=2;fog.tableLoaded=true;fog.level=FogLevel::Original;
    for (unsigned variant=0;variant<3;++variant) {
        for (unsigned i=0;i<64;++i) fog.table[i]=variant==0 ? i*4 : variant==1 ? 255-i*4 : (i*37)%256;
        const auto raw=fog.table;const auto hash=fog.tableHash();
        for (float q:{1.f,.01f,.000771214f,.000691209f,0.f}) {
            const float original=fog.originalFactor(q);
            for (auto level:{FogLevel::Extreme,FogLevel::High,FogLevel::Off,FogLevel::Medium,FogLevel::Original,FogLevel::High,FogLevel::Original}) {
                fog.level=level;const auto f=fog.factor(q);
                NFS2_ASSERT(fog.table==raw && fog.tableHash()==hash);
                NFS2_ASSERT(level!=FogLevel::Original || f==original);
                NFS2_ASSERT(level!=FogLevel::Off || f==0);
                NFS2_ASSERT(level<FogLevel::Medium || f>=original);
                fog.mode=0;NFS2_ASSERT(fog.factor(q)==0);fog.mode=2;
                fog.tableLoaded=false;NFS2_ASSERT(fog.factor(q)==0);fog.tableLoaded=true;
            }
        }
    }
    calls.clear();draw.lastTriangle=3;draw.fog=fog;draw.fog.level=FogLevel::Original;appendGlideDrawCall(calls,draw);
    draw.lastTriangle=6;draw.fog.level=FogLevel::High;appendGlideDrawCall(calls,draw);
    NFS2_ASSERT(calls[0].fog.level==FogLevel::Original && calls[1].fog.level==FogLevel::High);
    fog.level=FogLevel::Original;
    if (argc>1 && std::strcmp(argv[1],"--capture-fixture")==0) {
        // Real hash/float formatter -> independent Python capture verifier.
        // This is NOT the unavailable game table and must never be reported as it.
        std::puts("FOG-CAPTURE-FIXTURE: synthetic i*4 table; no game/resource capture");
        for (unsigned i=0;i<64;++i) fog.table[i]=i*4;
        char hex[129];for (unsigned i=0;i<64;++i) std::snprintf(hex+i*2,3,"%02x",unsigned(fog.table[i]));
        std::printf("[fog table] renderer=0 hash=%08x count=64 hex=%s\n",fog.tableHash(),hex);
        for (unsigned level:{0u,1u,2u,3u,4u}) for (unsigned mode:{2u,0u,2u}) for (float q:{.000771214f,.000771212f,.000691209f}) {
            fog.level=FogLevel(level);
            fog.mode=mode;
            const float position=glideFogTablePosition(q),weight=position-unsigned(position);
            const unsigned lo=unsigned(position),hi=std::min(lo+1,63u);
            const float raw=(fog.table[lo]/255.f)*(1-weight)+(fog.table[hi]/255.f)*weight;
            const float uniformFactor=mode==2 ? fogLevelOpacity(raw,int(level)) : 0;
            std::printf("[fog sample] formulaVersion=2 hash=%08x mode=%u level=%u loaded=1 q=%.9g factorCPU=%.9g factorUniformCPU=%.9g\n",
                fog.tableHash(),mode,level,double(q),double(fog.factor(q)),double(uniformFactor));
        }
    }
    std::puts("FOG-CONTRACT-PASS: 64 nodes/midpoints, reciprocal-W interpolation sweep, endpoint clamps, Off, unsupported modes, owned snapshots and empty/state batch transitions");
    std::puts("FOG-VERIFICATION-PASS: reported q intervals with synthetic table, On/Off/On, ARGB normalization, constant clip-W versus wrong W/double-perspective interpolation");
    std::puts("FOG-LEVELS-PASS: exact Original, Off, ordered stable optical-depth scaling, invalid rejection, native gates, raw table preservation, non-accumulation, batch snapshots and atomic preference bridge");
    std::puts("No shader compilation, browser, game, scene or audible validation was run.");
    return 0;
}
