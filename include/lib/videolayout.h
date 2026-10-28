#ifndef LIB_VIDEOLAYOUT_H
#define LIB_VIDEOLAYOUT_H
#include <cstdint>
#include <cstring>

namespace win32 {
// Bounded CPU layouts, not host/GL maxima. Additional gameplay sizes are explicit.
struct VideoLayout {
    static constexpr uint32_t MaxWidth = 1280, MaxHeight = 720;
    static constexpr uint32_t LegacyCapacity = 800 * 600 * 2 * 2;
    static constexpr uint32_t Capacity = 1280 * 720 * 2 * 2;
    uint32_t width=0, height=0, bits=0, pitch=0, frameBytes=0, bankBytes=0;
    static bool checked(uint32_t w, uint32_t h, uint32_t bpp, VideoLayout& out) {
        if (!w || !h || w > MaxWidth || h > MaxHeight || (bpp != 8 && bpp != 16) || w % 4) return false;
        if (!(w<=800 && h<=600) && !(w==856 && h==480) && !(w==1280 && h==720)) return false;
        // Bounds above precede multiplication, including UINT32_MAX inputs.
        VideoLayout result{w,h,bpp,w*(bpp/8),w*h*(bpp/8),w*h*2};
        if (uint64_t(result.bankBytes)*2 > Capacity) return false;
        out = result;
        return true;
    }
    bool buffer(uint32_t index, uint32_t allocation, uint32_t& offset) const {
        if (index > 1 || !frameBytes || uint64_t(index)*bankBytes + frameBytes > allocation) return false;
        offset = index * bankBytes;
        return true;
    }
};

// Whole-surface copy used by the implemented DirectDraw Blt subset. No stretching,
// conversion or partial-rectangle success is advertised. Validate before writing.
inline bool copyVideoSurface(void* dst, uint32_t dstBytes, const VideoLayout& d,
                             const void* src, uint32_t srcBytes, const VideoLayout& s) {
    VideoLayout checkedDst,checkedSrc;
    if (!VideoLayout::checked(d.width,d.height,d.bits,checkedDst) || !VideoLayout::checked(s.width,s.height,s.bits,checkedSrc) ||
        d.pitch!=checkedDst.pitch || d.frameBytes!=checkedDst.frameBytes || s.pitch!=checkedSrc.pitch || s.frameBytes!=checkedSrc.frameBytes) return false;
    if (!dst || !src || !d.frameBytes || d.width != s.width || d.height != s.height ||
        d.bits != s.bits || d.pitch != s.pitch || dstBytes < d.frameBytes || srcBytes < s.frameBytes) return false;
    std::memmove(dst, src, d.frameBytes);
    return true;
}
}
#endif
