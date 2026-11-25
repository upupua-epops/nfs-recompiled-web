#pragma once

#include "visible_emission_abi.h"

namespace frdprobe {

struct VisibleHudFrame {
    win32::WinApplication* app;
    bool previous = auditFrame;
    bool active = false;

    VisibleHudFrame(win32::WinApplication* app, x86::CPU& cpu, unsigned firstTick) : app(app)
    {
        static thread_local bool recorded[2]{};
        const unsigned activeRace = viewValue(app, 0x7d3680) != 0;
        if (recorded[activeRace] || viewValue(app, 0x7d3684) < firstTick ||
            app->getMemory<uint16_t>(0x7a2276) != 2 || app->getMemory<uint16_t>(0x7a2278) != 0 ||
            viewValue(app, 0x6fd514) != 2 || !app->executionContextHeld(cpu)) return;
        recorded[activeRace] = true;
        active = auditFrame = true;
        passOrdinal = activeRace + 1;
        visibleFrameImports.fill(0);
        recordVisibleState(app, "hud-frame-begin");
    }

    ~VisibleHudFrame()
    {
        if (!active) return;
        recordVisibleState(app, "hud-frame-end");
        reportVisibleImports("hud-frame", visibleFrameImports);
        auditFrame = previous;
    }
};

struct VisibleHudPass {
    win32::WinApplication* app;
    x86::CPU& cpu;
    bool active = auditFrame;
    uint32_t sp = 0;
    win32::webperf::WaitCapture waits{};
    win32::webperf::WaitCapture* previous = nullptr;

    VisibleHudPass(win32::WinApplication* app, x86::CPU& cpu) : app(app), cpu(cpu)
    {
        if (!active) return;
        auditPass = true;
        visibleImports.fill(0);
        sp = cpu.esp;
        previous = win32::webperf::exchangeWaitCapture(&waits);
        recordVisibleState(app, "hud-pass-begin");
    }

    ~VisibleHudPass()
    {
        if (!active) return;
        win32::webperf::exchangeWaitCapture(previous);
        std::printf("[server-1b-hud-return] pass=%u term=%u stack=%x>%x queue=%u vmMs=%.3f otherMs=%.3f proxyMs=%.3f\n",
                    passOrdinal, unsigned(cpu.terminate), sp, uint32_t(cpu.esp),
                    viewValue(app,0x793108), waits.vm, waits.other, waits.proxy);
        recordVisibleState(app, "hud-pass-end");
        reportVisibleImports("hud-pass", visibleImports);
        auditPass = false;
    }
};

inline void observeVisibleHudMesh(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!auditPass || !win32::MemMap::containsRange(cpu.esp, 12)) return;
    const uint32_t sp = cpu.esp;
    std::printf("[server-1b-hud-mesh] pass=%u count=%u base=%x indices=%x queue=%u\n",
                passOrdinal, viewValue(app,sp), viewValue(app,sp+4), viewValue(app,sp+8),
                viewValue(app,0x793108));
}

}
