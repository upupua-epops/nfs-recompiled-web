#pragma once

#include <lib/winapp.h>
#include <lib/webperformance.h>
#include <array>
#include <cstdio>
#include <cstdint>

namespace frdprobe {

inline thread_local bool auditFrame = false;
inline thread_local bool auditPass = false;
inline thread_local unsigned passOrdinal = 0;
inline thread_local unsigned dispatchReports = 0;
inline thread_local std::array<unsigned,6> visibleDispatches{};

inline uint32_t viewValue(win32::WinApplication* app, uint32_t address)
{
    return app->getMemory<uint32_t>(address);
}

inline uint32_t observedCarDigest(win32::WinApplication* app)
{
    const auto count = viewValue(app, 0x6fd510);
    if (count < 2 || count > 16) return 0;
    uint32_t digest = 2166136261u;
    for (unsigned i = 0; i < count; ++i) {
        const auto car = viewValue(app, 0x5efac8 + 4 * i);
        if (!car || !win32::MemMap::containsRange(car, 0x2cc)) return 0;
        for (auto field : {0x98,0x9c,0xa0,0xa4,0xa8,0xac,0x1f0,0x234,0x238,0x2bc,0x2c4,0x2c8})
            digest = (digest ^ viewValue(app, car + field)) * 16777619u;
    }
    return digest;
}

inline uint32_t scratchDigest(win32::WinApplication* app)
{
    uint32_t digest = 2166136261u;
    if (!win32::MemMap::containsRange(0x7cdbb0, 32 * 32)) return 0;
    for (unsigned offset = 0; offset < 32 * 32; offset += 4)
        digest = (digest ^ viewValue(app, 0x7cdbb0 + offset)) * 16777619u;
    return digest;
}

inline void recordVisibleState(win32::WinApplication* app, const char* phase)
{
    std::printf("[server-1b-visible-state] phase=%s pass=%u at=%.3f tick=%u cursor=%u credit=%u commands=%x,%x"
                " track=%u slots=%u cars=%u carDigest=%x capture=%u renderEpoch=%u"
                " graphics=%x,%x,%x,%x scratch=%x\n",
                phase, passOrdinal, win32::webperf::now(), viewValue(app,0x7d3684), viewValue(app,0x7d36b0), viewValue(app,0x560104),
                viewValue(app,0x7d36f0), viewValue(app,0x7d36f4), viewValue(app,0x6fd4ac),
                viewValue(app,0x6fd514), viewValue(app,0x6fd510), observedCarDigest(app),
                viewValue(app,0x7a2778), viewValue(app,0x5f1fa8),
                viewValue(app,0x554e4c), viewValue(app,0x554e54), viewValue(app,0x554e58), viewValue(app,0x554e5c),
                scratchDigest(app));
}

inline constexpr unsigned firstThrashSlot = 0x9ef900;
inline constexpr unsigned endThrashSlot = 0x9ef988;
using ImportCounts = std::array<unsigned, (endThrashSlot - firstThrashSlot) / 4>;
inline thread_local ImportCounts visibleFrameImports{};
inline thread_local ImportCounts visibleImports{};

inline void reportVisibleImports(const char* scope, const ImportCounts& counts)
{
    for (unsigned i = 0; i < counts.size(); ++i)
        if (counts[i])
            std::printf("[server-1b-visible-import] scope=%s pass=%u slot=%x count=%u\n",
                        scope, passOrdinal, firstThrashSlot + 4 * i, counts[i]);
}

struct VisibleFrameAudit {
    bool previous = auditFrame;
    win32::WinApplication* app;
    explicit VisibleFrameAudit(win32::WinApplication* app, x86::CPU& cpu) : app(app)
    {
        static bool captured = false;
        auditFrame = !captured && app->executionContextHeld(cpu) && viewValue(app,0x6fd514) == 2 &&
            app->getMemory<uint16_t>(0x7a2276) == 2 && app->getMemory<uint16_t>(0x7a2278) == 0;
        if (!auditFrame) return;
        captured = true;
        passOrdinal = 0;
        recordVisibleState(app, "frame-begin");
    }
    ~VisibleFrameAudit()
    {
        if (auditFrame) {
            recordVisibleState(app, "frame-end");
            reportVisibleImports("frame", visibleFrameImports);
        }
        auditFrame = previous;
    }
};

struct VisiblePassAudit {
    bool previous = auditPass;
    win32::WinApplication* app;
    uint32_t list = 0;
    win32::webperf::WaitCapture waits{};
    win32::webperf::WaitCapture* previousWaits = nullptr;
    explicit VisiblePassAudit(win32::WinApplication* app, x86::CPU& cpu) : app(app)
    {
        if (auditFrame) ++passOrdinal;
        auditPass = auditFrame && passOrdinal <= 32;
        if (!auditPass) return;
        visibleDispatches.fill(0);
        visibleImports.fill(0);
        dispatchReports = 0;
        list = cpu.ees + cpu.edi;
        reportQueue("begin");
        previousWaits = win32::webperf::exchangeWaitCapture(&waits);
        recordVisibleState(app, "pass-begin");
    }
    ~VisiblePassAudit()
    {
        if (auditPass) {
            win32::webperf::exchangeWaitCapture(previousWaits);
            recordVisibleState(app, "pass-end");
            reportQueue("after");
            std::printf("[server-1b-visible-wait] pass=%u vmMs=%.3f otherMs=%.3f proxyMs=%.3f\n",
                        passOrdinal, waits.vm, waits.other, waits.proxy);
            reportVisibleImports("pass", visibleImports);
        }
        auditPass = previous;
    }
    void reportQueue(const char* phase) const
    {
        if (win32::MemMap::containsRange(list, 8))
            std::printf("[server-1b-visible-queue] pass=%u phase=%s list=%x head=%x tail=%x\n",
                        passOrdinal, phase, list, viewValue(app,list),viewValue(app,list+4));
    }
};

inline void inspectVisibleList(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!auditPass) return;
    std::array<unsigned,6> types{};
    unsigned other = 0, count = 0, stateReports = 0;
    uint32_t node = cpu.ecx;
    while (node && count < 32768 && win32::MemMap::containsRange(node, 8)) {
        const uint16_t kind = app->getMemory<uint16_t>(node + 4);
        if (kind < types.size()) ++types[kind]; else ++other;
        if (kind == 5 && stateReports++ < 24 && win32::MemMap::containsRange(node, 16))
            std::printf("[server-1b-visible-list-state] pass=%u index=%u key=%u value=%x\n",
                        passOrdinal, count, viewValue(app,node+8),viewValue(app,node+12));
        node = viewValue(app, node);
        ++count;
    }
    std::printf("[server-1b-visible-list] pass=%u entries=%u type0to5=%u,%u,%u,%u,%u,%u unknown=%u tail=%x\n",
                passOrdinal,count,types[0],types[1],types[2],types[3],types[4],types[5],other,node);
}

inline void inspectVisibleDispatch(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!auditPass) return;
    const uint32_t offset = cpu.edx;
    if (offset <= 20 && !(offset % 4)) {
        ++visibleDispatches[offset / 4];
        if (dispatchReports++ < 6)
            std::printf("[server-1b-visible-node] pass=%u type=%u callee=%x node=%x\n",
                        passOrdinal, offset / 4, viewValue(app, 0x5f0780 + offset), uint32_t(cpu.eax));
    }
}

inline void inspectVisibleImport(unsigned slot)
{
    if (auditFrame) ++visibleFrameImports[(slot - firstThrashSlot) / 4];
    if (auditPass) ++visibleImports[(slot - firstThrashSlot) / 4];
}

inline void recordVisibleDispatch()
{
    if (!auditPass) return;
    std::printf("[server-1b-visible-dispatch] pass=%u type0to5=%u,%u,%u,%u,%u,%u\n",
                passOrdinal,visibleDispatches[0],visibleDispatches[1],visibleDispatches[2],visibleDispatches[3],
                visibleDispatches[4],visibleDispatches[5]);
}

}
