#pragma once

#include "frd_probe_mode.h"
#include <lib/winapp.h>
#include <cstdio>

namespace frdprobe {

inline thread_local bool observingWorldView = false;
inline thread_local bool renderingOriginalFrontend = false;

struct OriginalFrontend {
    bool previous = renderingOriginalFrontend;
    OriginalFrontend(win32::WinApplication* app, x86::CPU& cpu)
    {
        renderingOriginalFrontend = app->executionContextHeld(cpu) && !cpu.terminate;
    }
    ~OriginalFrontend() { renderingOriginalFrontend = previous; }
};
inline thread_local unsigned worldViewPass = 0;
inline thread_local unsigned worldViewNodeType = ~0u;
inline bool separateWorldFan = false;
inline bool nativeWorldPixelsOmitted = false;

struct WorldViewObservation {
    bool previous = observingWorldView;
    bool report = false;
    explicit WorldViewObservation(win32::WinApplication* app, x86::CPU& cpu)
    {
        observingWorldView = liveNativeRace && app->executionContextHeld(cpu) && !cpu.terminate;
        if (observingWorldView) {
            worldViewPass = 0;
            worldViewNodeType = ~0u;
            static unsigned reports = 0;
            report = reports++ < 4;
        }
        if (report) {
            std::printf("[server-1b-view-begin] fs=%x tick=%u cursor=%u credit=%u capture=%u\n",
                        uint32_t(cpu.efs), uint32_t(app->getMemory<uint32_t>(0x7d3684)),
                        uint32_t(app->getMemory<uint32_t>(0x7d36b0)),
                        uint32_t(app->getMemory<uint32_t>(0x560104)),
                        uint32_t(app->getMemory<uint32_t>(0x7a2778)));
        }
    }

    ~WorldViewObservation()
    {
        if (report) std::puts("[server-1b-view-return]");
        observingWorldView = previous;
    }
};

inline void observeWorldViewPass(x86::CPU& cpu, unsigned site)
{
    if (!observingWorldView) return;
    worldViewPass = site;
    worldViewNodeType = ~0u;
    static unsigned reports = 0;
    if (reports++ < 16)
        std::printf("[server-1b-view-pass] site=%x fs=%x\n", site, uint32_t(cpu.efs));
}

inline void observeWorldViewNode(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!observingWorldView) return;
    const uint32_t offset = cpu.edx;
    worldViewNodeType = offset <= 20 && !(offset % 4) ? offset / 4 : ~0u;
    static unsigned reports = 0;
    if (reports++ >= 12) return;
    const uint32_t node = cpu.eax;
    if (worldViewNodeType > 5 || !win32::MemMap::containsRange(node, 8)) return;
    std::printf("[server-1b-view-node] pass=%x type=%u callee=%x node=%x next=%x\n",
                worldViewPass, offset / 4, uint32_t(app->getMemory<uint32_t>(0x5f0780 + offset)),
                node, uint32_t(app->getMemory<uint32_t>(node)));
}

inline bool omitWorldFan(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!separateWorldFan || !observingWorldView || worldViewPass != 0x4bc046 || worldViewNodeType != 0 ||
        cpu.terminate || !app->executionContextHeld(cpu) || uint32_t(app->getMemory<uint32_t>(0x7a2778)))
        return false;
    const uint32_t count = cpu.edi;
    if (count < 3 || count > 32 || !win32::MemMap::containsRange(0x7cdbb0, count * 32)) return false;

    // The server does not request this scene rasterization. The queue,
    // native clipping and all renderer state transitions preceding it stand.
    nativeWorldPixelsOmitted = true;
    static unsigned reports = 0;
    if (reports++ < 12)
        std::printf("[server-1b-view-fan-omitted] pass=%x pc=4c3aae vertices=%u\n", worldViewPass, count);
    return true;
}

}
