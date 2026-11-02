#ifndef LIB_GLIDETEXTURETRACE_H
#define LIB_GLIDETEXTURETRACE_H
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace win32 {
unsigned wallCaptureRequest();
struct WallMaterialKey {
    // Clamp 0/1 is applied per axis; requested mip/blend remain diagnostic only.
    std::array<uint32_t,8> values; // token, tileX, tileY, size, clampS/T, mip, blend
    bool operator==(const WallMaterialKey& other) const {return values==other.values;}
};
struct WallTraceVertex {float x,y,q,sow,tow;};
struct WallMaterialSample {
    WallMaterialKey key;
    unsigned triangles=0,outside=0;
    double coverage=0;
    float minS=0,maxS=0,minT=0,maxT=0;
};
// Two manually armed CPU snapshots of submitted world-like triangles. Bounds
// are conservative: neither pixel visibility nor a world-object identity.
class WallCapture {
public:
    bool active() const {return frames!=0;}
    void arm() {frames=2;clear();}
    void finishFrame() {if(frames)--frames;clear();}
    void triangle(const WallMaterialKey& key,const std::array<WallTraceVertex,3>& v,
                  unsigned width,unsigned height,bool textured,bool depthTest) {
        if(!active() || !textured || !depthTest || !width || !height) return;
        float minX=v[0].x,maxX=minX,minY=v[0].y,maxY=minY;
        for(const auto& p:v) {
            if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.q)||p.q<=0 ||
               !std::isfinite(p.sow)||!std::isfinite(p.tow)) {++invalid;return;}
            minX=std::min(minX,p.x);maxX=std::max(maxX,p.x);
            minY=std::min(minY,p.y);maxY=std::max(maxY,p.y);
        }
        const float left=std::max(minX,.60f*width),right=std::min(maxX,float(width));
        const float bottom=std::max(minY,.25f*height),top=std::min(maxY,.85f*height);
        if(left>=right || bottom>=top) return;
        auto it=std::find_if(samples.begin(),samples.end(),[&](const auto& s){return s.key==key;});
        if(it==samples.end()) {
            if(samples.size()==48) {++omitted;return;}
            samples.push_back({key});it=samples.end()-1;
        }
        const bool first=it->triangles==0;++it->triangles;
        it->coverage+=double(right-left)*(top-bottom);
        for(unsigned i=0;i<3;++i) {
            const float s=(v[i].sow/v[i].q)*key.values[3]/256.f;
            const float t=(v[i].tow/v[i].q)*key.values[3]/256.f;
            if(!std::isfinite(s)||!std::isfinite(t)) {++invalid;continue;}
            if(first && i==0) {it->minS=it->maxS=s;it->minT=it->maxT=t;}
            it->minS=std::min(it->minS,s);it->maxS=std::max(it->maxS,s);
            it->minT=std::min(it->minT,t);it->maxT=std::max(it->maxT,t);
            if(s<.5f || t<.5f || s>key.values[3]-.5f || t>key.values[3]-.5f) ++it->outside;
        }
    }
    std::vector<WallMaterialSample> samples;
    unsigned invalid=0,omitted=0;
private:
    void clear() {samples.clear();invalid=omitted=0;}
    unsigned frames=0;
};
}
#endif
