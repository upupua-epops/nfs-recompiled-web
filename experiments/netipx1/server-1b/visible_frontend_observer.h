#pragma once

#include <array>
#include <cstdio>
#include <emscripten/emscripten.h>
#include <lib/winapp.h>

namespace frdprobe {

inline thread_local bool frontendRoot = false;
inline thread_local unsigned frontendPass = 0;
inline thread_local unsigned frontendCalls = 0;
inline thread_local unsigned frontendCallbacks = 0;
inline thread_local std::array<unsigned, 34> frontendSlots{};

struct VisibleFrontendRoot {
    bool previous = frontendRoot;
    VisibleFrontendRoot(win32::WinApplication* app, x86::CPU& cpu)
    {
        frontendRoot = app->executionContextHeld(cpu) && !cpu.terminate;
    }
    ~VisibleFrontendRoot() { frontendRoot = previous; }
};

inline uint32_t frontendWord(win32::WinApplication* app, uint32_t address)
{
    return app->getMemory<uint32_t>(address);
}

inline void inspectFrontendStage(win32::WinApplication* app, x86::CPU& cpu, unsigned site)
{
    constexpr unsigned passes = 3;
    if (!frontendRoot) return;
    if (site == 0x44b36f) {
        if (frontendPass && frontendPass <= passes) {
            std::printf("[server-1b-frontend-counts] pass=%u calls=%u callbacks=%u", frontendPass,
                        frontendCalls, frontendCallbacks);
            for (unsigned i = 0; i < frontendSlots.size(); ++i)
                if (frontendSlots[i]) std::printf(" %x=%u", 0x9ef900 + i * 4, frontendSlots[i]);
            std::puts("");
        }
        if (frontendPass > passes) return;
        ++frontendPass;
        frontendSlots.fill(0);
        frontendCalls = frontendCallbacks = 0;
    }
    if (!frontendPass || frontendPass > passes) return;
    const uint32_t page = frontendWord(app, 0x559230);
    const int selection = win32::MemMap::containsRange(page, 0x1c)
        ? app->getMemory<int16_t>(page + 0x1a) : -1;
    std::printf("[server-1b-frontend-stage] pass=%u site=%x at=%.3f page=%x selected=%d"
                " eax=%x tick=%u session=%u size=%ux%u calls=%u\n",
                frontendPass, site, emscripten_get_now(), page, selection, uint32_t(cpu.eax),
                frontendWord(app, 0x7d3684), frontendWord(app, 0x7a22e0),
                frontendWord(app, 0x9f38e4), frontendWord(app, 0x9f38e8), frontendCalls);
}

inline void inspectFrontendCallback(win32::WinApplication* app, x86::CPU& cpu, unsigned site)
{
    if (!frontendRoot || !frontendPass || frontendPass > 3 || frontendCallbacks++ >= 16) return;
    const uint32_t address = site == 0x44a5dc ? uint32_t(cpu.ebx) + 0x2c : uint32_t(cpu.edx) + 0x10;
    if (!win32::MemMap::containsRange(address, 4)) return;
    std::printf("[server-1b-frontend-callback] pass=%u site=%x destination=%x ordinal=%u at=%.3f\n",
                frontendPass, site, frontendWord(app, address), frontendCalls, emscripten_get_now());
}

inline void inspectFrontendImport(win32::WinApplication* app, x86::CPU& cpu, unsigned site, unsigned slot)
{
    if (!frontendRoot || !frontendPass || frontendPass > 3 || (slot & 3) ||
        slot < 0x9ef900 || slot >= 0x9ef988) return;
    const auto slotCalls = ++frontendSlots[(slot - 0x9ef900) / 4];
    const auto ordinal = ++frontendCalls;
    const bool earlyFan = slot == 0x9ef960 && slotCalls <= 2;
    const bool surface = slot == 0x9ef920 || slot == 0x9ef940 || slot == 0x9ef954 ||
                         slot == 0x9ef95c || slot == 0x9ef914;
    if (ordinal > 18 && !earlyFan && (!surface || slotCalls > 8)) return;
    std::printf("[server-1b-frontend-import] pass=%u ordinal=%u site=%x slot=%x at=%.3f\n",
                frontendPass, ordinal, site, slot, emscripten_get_now());
    const uint32_t sp = cpu.esp;
    if (!earlyFan || !win32::MemMap::containsRange(sp, 8)) return;
    const uint32_t count = frontendWord(app, sp), base = frontendWord(app, sp + 4);
    if (count != 2 || !win32::MemMap::containsRange(base, 4*32)) return;
    for (unsigned i = 0; i < 4; ++i) {
        const auto vertex = base + i * 32;
        std::printf("[server-1b-frontend-fan] pass=%u ordinal=%u vertex=%u"
                    " xy=%a,%a z=%a q=%a color=%08x st=%a,%a\n",
                    frontendPass, ordinal, i, double(app->getMemory<float>(vertex)),
                    double(app->getMemory<float>(vertex + 4)), double(app->getMemory<float>(vertex + 8)),
                    double(app->getMemory<float>(vertex + 12)), frontendWord(app, vertex + 16),
                    double(app->getMemory<float>(vertex + 24)), double(app->getMemory<float>(vertex + 28)));
    }
}

}
