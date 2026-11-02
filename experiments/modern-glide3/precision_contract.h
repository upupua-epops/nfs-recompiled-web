#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <optional>

namespace driver_glide3 {
// Windows-reference policy for the selected linear RGBA8 rendering path.
// Preserve Glide enum1/2 separately, but both map to a native dither-enable
// state. NEVER apply an invented 565 reduction or a chosen Bayer pattern.
inline std::optional<bool> ditherEnabled(int32_t requested,unsigned colorBits=8) {
    if(colorBits!=8 || requested<0 || requested>2)return {};
    return requested!=0;
}
inline std::optional<float> referenceDepth(int32_t mode,float z,float q,float y,float wScale=1) {
    if(mode==0)return 0.f;
    if(mode==1) {if(!std::isfinite(z) || z<0 || z>65535)return {};return z/65536.f;}
    // Verified WINDOW-coordinate, Q (not Q/W), zero-bias path. The original
    // wrapper's out-of-band coordinate handling is deliberately not invented.
    if(mode!=2 || !std::isfinite(q) || q<=0 || !std::isfinite(y) || y< -2048 || y>2047)return {};
    if(q==65536.f)return 1.f-1.f/65536.f; // observed UI/sentinel case
    constexpr float divisor=1.7999999523162841796875f; // pinned triangle constant
    return float(std::fmax(0.0,std::fmin(double(1.f-1.f/65536.f),(double(wScale)-q)/(double(wScale)*divisor))));
}
// Historical wrapper grDrawLine uses (1-Q)*constant, unlike its triangle
// normalization. Zero bias/window Q only; never mutate triangle scale here.
inline std::optional<float> referenceLineDepth(int32_t mode,float z,float q,float y) {
    if(mode!=2)return referenceDepth(mode,z,q,y);
    if(!std::isfinite(q)||q<=0||!std::isfinite(y)||y< -2048||y>2047)return {};
    if(q==65536.f)return 1.f-1.f/65536.f;
    if(q>1)return {}; // wrapper has extra pair-dependent handling; not extrapolated
    return std::clamp((1.f-q)*0.5555555820465088f,0.f,1.f-1.f/65536.f);
}
struct ReferenceWState {
    float scale=1;
    void triangle(float a,float b,float c) {
        // nGlide1.05's actual triangle path, not its point-path approximation.
        // Persistent scale starts1 at open; sentinel first vertex skips update.
        if(a!=65536.f) {scale=std::fmax(scale,std::fmax(a,std::fmax(b,c)));if(scale>10)scale=1;}
    }
};
}
