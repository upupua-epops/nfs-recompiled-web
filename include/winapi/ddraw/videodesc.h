#ifndef DDRAW_VIDEODESC_H
#define DDRAW_VIDEODESC_H
#include <winapi/ddraw/idirectdrawsurface.h>
#include <lib/videolayout.h>

namespace win32 { namespace ddraw {
inline bool describeVideoSurface(const VideoLayout& layout,DDSURFACEDESC& out) {
    VideoLayout checked;
    if (out.dwSize!=sizeof(out) || !VideoLayout::checked(layout.width,layout.height,layout.bits,checked)) return false;
    DDSURFACEDESC desc;
    std::memset(&desc,0,sizeof(desc));
    desc.dwSize=sizeof(desc); desc.dwFlags=0x4100e;
    desc.dwWidth=checked.width; desc.dwHeight=checked.height; desc.lPitch=checked.pitch;
    desc.dwRefreshRate=60;
    desc.ddpfPixelFormat.dwSize=sizeof(DDPIXELFORMAT);
    desc.ddpfPixelFormat.dwFlags=checked.bits==8 ? 0x60 : 0x40;
    desc.ddpfPixelFormat.dwRGBBitCount=checked.bits;
    if (checked.bits==16) {
        desc.ddpfPixelFormat.dwRBitMask=0xf800;
        desc.ddpfPixelFormat.dwGBitMask=0x07e0;
        desc.ddpfPixelFormat.dwBBitMask=0x001f;
    }
    out=desc;
    return true;
}
inline bool supportedVideoFormat(const DDPIXELFORMAT& format,unsigned bits) {
    if (format.dwSize!=sizeof(format) || format.dwRGBBitCount!=bits) return false;
    if (bits==8) return format.dwFlags==0x60;
    return bits==16 && format.dwFlags==0x40 && format.dwRBitMask==0xf800 &&
        format.dwGBitMask==0x07e0 && format.dwBBitMask==0x001f && !format.dwRGBAlphaBitMask;
}
}}
#endif
