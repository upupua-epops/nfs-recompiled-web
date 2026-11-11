#ifndef NFS3HP_WEB_GRAPHICS_DEFAULTS_H
#define NFS3HP_WEB_GRAPHICS_DEFAULTS_H
#include <lib/winapp.h>

namespace nfs3hp {
// Glide3 profile only: called at 472adc AFTER the native loader has rejected
// missing/incompatible graphics settings and applied its hardware defaults.
// Never call this on the valid-record branch or from a generic reset action.
inline void applyGlide3GraphicsDefaults(win32::WinApplication& app)
{
    NFS2_ASSERT(win32::MemMap::containsRange(0x6fbb40, 0x20f0));
    app.getMemory<uint32_t>(0x6fbc18) = 1920u | (1080u << 16);
    app.getMemory<uint32_t>(0x6fbc24) = 1; // Car Chrome: On
    app.getMemory<uint32_t>(0x6fbc20) = 1; // Car Shading: On
    app.getMemory<uint32_t>(0x6fbc1c) = 0; // Car Detail: High
    app.getMemory<uint32_t>(0x6fbc30) = 0; // Special Effects: High
    app.getMemory<uint32_t>(0x6fbc2c) = 0; // Horizon: High
    app.getMemory<uint32_t>(0x6fd1d8) = 0; // Rear View Detail: High
    app.getMemory<uint32_t>(0x6fbc28) = 0; // View Distance: Full
}
}
#endif
