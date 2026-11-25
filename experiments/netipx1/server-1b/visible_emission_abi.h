#pragma once

#include "visible_subpass_observer.h"

namespace frdprobe {

struct VisibleEmissionAbi {
    struct State {
        uint32_t sp, ax, cx, dx;
        uint16_t flags, fpStatus, fpControl;
        uint32_t fpDepth;
    };

    unsigned site, slot;
    x86::CPU& cpu;
    State before{};
    bool measuring = false;

    static State state(const x86::CPU& cpu)
    {
        return {cpu.esp, cpu.eax, cpu.ecx, cpu.edx, cpu.flags.word,
                cpu.fpu.status.word, cpu.fpu.control.word, cpu.fpu.count};
    }

    VisibleEmissionAbi(x86::CPU& cpu, unsigned site, unsigned slot, bool include = true)
        : site(site), slot(slot), cpu(cpu)
    {
        if (!include || !auditFrame) return;
        static thread_local std::array<std::array<unsigned, 3>,128> reported{};
        const std::array<unsigned, 3> key{site,passOrdinal,unsigned(auditPass)};
        for (auto& row : reported) {
            if (row == key) return;
            if (row[0]) continue;
            row = key;
            measuring = true;
            before = state(cpu);
            break;
        }
    }

    ~VisibleEmissionAbi()
    {
        if (!measuring) return;
        const auto after = state(cpu);
        std::printf("[server-1b-emission-abi] site=%x slot=%x pass=%u dispatch=%u at=%.3f pop=%u term=%u "
                    "ax=%x>%x cx=%x>%x dx=%x>%x flags=%x>%x x87=%x,%x,%u>%x,%x,%u\n",
                    site, slot, passOrdinal, unsigned(auditPass), win32::webperf::now(),
                    after.sp-before.sp, unsigned(cpu.terminate),
                    before.ax,after.ax,before.cx,after.cx,before.dx,after.dx,
                    unsigned(before.flags),unsigned(after.flags),
                    unsigned(before.fpStatus),unsigned(before.fpControl),before.fpDepth,
                    unsigned(after.fpStatus),unsigned(after.fpControl),after.fpDepth);
    }
};

}
