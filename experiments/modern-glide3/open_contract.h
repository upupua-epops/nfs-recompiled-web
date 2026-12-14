#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <iterator>

namespace driver_glide3 {
struct Resolution { int32_t resolution,refresh,colors,aux; };
static_assert(sizeof(Resolution)==16);
static_assert(alignof(Resolution)==4 && offsetof(Resolution,refresh)==4 && offsetof(Resolution,colors)==8 && offsetof(Resolution,aux)==12);
struct Mode {int32_t code,width,height;};
// Modern1.3.0 RVA1adc..1b1e decodes values above0x17 as two uint16s,
// width first. This is its packed-resolution contract, NOT Glide2's0x10000.
inline constexpr int32_t Packed720=(720<<16)|1280;
inline constexpr int32_t Packed1080=(1080<<16)|1920;
inline constexpr int32_t Packed1440=(1440<<16)|2560;
inline constexpr int32_t Packed2160=(2160<<16)|3840;
inline constexpr Mode Modes[]={
    {7,640,480},{8,800,600},{10,856,480},{Packed720,1280,720},
    {Packed1080,1920,1080},{Packed1440,2560,1440},{Packed2160,3840,2160},
};
using ModeMask = uint32_t;
inline constexpr ModeMask AllModes=(ModeMask{1}<<std::size(Modes))-1;
inline constexpr ModeMask modeBit(size_t index) {return ModeMask{1}<<index;}
inline ModeMask modeBitFor(int32_t code) {
    for(size_t i=0;i<std::size(Modes);++i) if(Modes[i].code==code)return modeBit(i);
    return 0;
}
// Explicit budget for two RGBA8 targets and nominal four-byte depth storage.
// Preserve the previous 16-MiB floor; do not conflate this with TMU memory or
// measured host VRAM. Actual host limits/FBO allocation are checked separately.
inline constexpr uint32_t framebufferBudget(ModeMask available) {
    uint64_t bytes=16*1024*1024;
    for(size_t i=0;i<std::size(Modes);++i) {
        if(!(available&modeBit(i)))continue;
        const auto& mode=Modes[i];
        const uint64_t required=uint64_t(mode.width)*mode.height*4*3;
        if(required>bytes)bytes=required;
    }
    return uint32_t(bytes);
}
inline constexpr uint32_t FramebufferBudgetBytes=framebufferBudget(AllModes);
struct SurfaceLayout {
    uint32_t width,height,pitch,packedBytes,rgbaBytes;
    static bool checked(int64_t w,int64_t h,SurfaceLayout& result){
        // Only advertised modes, no arbitrary allocation or integer wrapping.
        bool supported=false;for(const auto& mode:Modes)supported|=w==mode.width && h==mode.height;
        if(!supported || w<=0 || h<=0 || uint64_t(w)*h>UINT32_MAX/4)return false;
        result={uint32_t(w),uint32_t(h),uint32_t(w*2),uint32_t(w*h*2),uint32_t(w*h*4)};return true;
    }
};
inline const Mode* modeFor(int32_t code) {for(const auto& mode:Modes) if(mode.code==code)return &mode;return nullptr;}
inline bool validOpen(int32_t mode,int32_t refresh,int32_t color,int32_t origin,int32_t colors,int32_t aux) {
    return modeFor(mode) && refresh==0 && color==0 && origin==0 && colors==2 && (aux==0 || aux==1);
}
inline std::vector<Resolution> resolutions(const Resolution& pattern,ModeMask available=AllModes) {
    constexpr int32_t Any=-1;
    std::vector<Resolution> result;
    for(size_t i=0;i<std::size(Modes);++i) {
        if(!(available&modeBit(i)))continue;
        for(int32_t aux=0;aux<=1;++aux) {
            const Resolution item{Modes[i].code,0,2,aux};
            if((pattern.resolution==Any || pattern.resolution==item.resolution) &&
               (pattern.refresh==Any || pattern.refresh==item.refresh) &&
               (pattern.colors==Any || pattern.colors==item.colors) && (pattern.aux==Any || pattern.aux==item.aux)) result.push_back(item);
        }
    }
    return result;
}
// Token issued only AFTER the owner successfully allocates the requested FBOs.
class OpenState {
    uint32_t m_token=0,m_serial=0;
    bool m_lost=false;
public:
    uint32_t token() const {return m_token;}
    bool lost() const {return m_lost;}
    uint32_t commit() {if(m_lost || m_token || m_serial==0x00ffffff)return 0;return m_token=0x30000000|++m_serial;}
    bool close(uint32_t token) {if(!token || token!=m_token)return false;m_token=0;return true;}
    void lose() {m_lost=true;m_token=0;}
};
}
