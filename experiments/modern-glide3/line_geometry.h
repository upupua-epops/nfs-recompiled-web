#pragma once
#include "draw_contract.h"
namespace driver_glide3 {
// Glide3 gdraw.c WINDOW_COORDS, non-AA path. End attributes are copied, not
// extrapolated across the thickness. Native triangle rasterization clips it.
inline std::array<GPUVertex,4> lineStrip(GPUVertex a,GPUVertex b) {
    if(a.y>b.y)std::swap(a,b);
    std::array<GPUVertex,4> strip{b,a,b,a};
    if(std::abs(b.x-a.x)>=b.y-a.y){strip[0].y-=.5f;strip[1].y-=.5f;strip[2].y+=.5f;strip[3].y+=.5f;}
    else {strip[0].x-=.5f;strip[1].x-=.5f;strip[2].x+=.5f;strip[3].x+=.5f;}
    return strip;
}
}
