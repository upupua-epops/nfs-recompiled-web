#pragma once

#include <lib/winapp.h>
#include <cinttypes>
#include <cstdio>

namespace frdprobe {
using win32::WinApplication;

struct CopyRange {
    uint32_t source;
    uint32_t destination;
    uint32_t bytes;
};

inline thread_local CopyRange watched{};

inline uint64_t readQword(WinApplication* app, uint32_t address)
{
    return app->getMemory<uint64_t>(address);
}

struct CopyScope {
    CopyRange previous;

    CopyScope(WinApplication* app, const x86::CPU& cpu) : previous(watched)
    {
        watched = {cpu.eax, cpu.edx, cpu.ebx};
        const auto [source, dest, bytes] = watched;
        const uint64_t sourceEnd = uint64_t(source) + bytes;
        const uint64_t destEnd = uint64_t(dest) + bytes;
        const bool sourceMapped = win32::MemMap::containsRange(source, bytes);
        const bool destMapped = win32::MemMap::containsRange(dest, bytes);
        const bool overlap = source < destEnd && dest < sourceEnd;
        std::printf("[qfs-copy-arguments] source=[0x%x,0x%" PRIx64 ") dest=[0x%x,0x%" PRIx64
                    ") bytes=%u mapped=%d/%d overlap=%d fs=0x%x esp=0x%x flags=0x%x"
                    " fpuCount=%u fpuControl=0x%x fpuStatus=0x%x\n",
                    source, sourceEnd, dest, destEnd, bytes, sourceMapped, destMapped, overlap,
                    cpu.efs, cpu.esp, cpu.flags.eflags, cpu.fpu.count, cpu.fpu.control.word,
                    cpu.fpu.status.word);
        if (bytes >= 8 && sourceMapped && destMapped)
            std::printf("[qfs-copy-in] sourceWord=%016" PRIx64 " destWord=%016" PRIx64 "\n",
                        readQword(app, source), readQword(app, dest));
    }

    ~CopyScope() { watched = previous; }
};

inline void route(WinApplication* app, const x86::CPU& cpu, uint32_t site)
{
    if (!watched.bytes) return;
    std::printf("[qfs-copy-route] site=0x%x eax=0x%x edx=0x%x ebx=%u mmx=%u pentium=%u\n",
                site, cpu.eax, cpu.edx, cpu.ebx, uint32_t(app->getMemory<uint32_t>(0x5643b4)),
                uint32_t(app->getMemory<uint32_t>(0x5643ac)));
}

inline void traceLoad(WinApplication* app, x86::CPU& cpu, uint32_t site)
{
    if (watched.bytes < 8 || cpu.edx != watched.source) return;
    std::printf("[qfs-copy-load] site=0x%x word=%016" PRIx64 " st0=%.0f depth=%u\n",
                site, readQword(app, cpu.edx), double(cpu.fpu.st(0)), cpu.fpu.count);
}

inline void traceStore(WinApplication* app, x86::CPU& cpu, uint32_t site, const char* stage)
{
    if (watched.bytes < 8 || cpu.eax != watched.destination) return;
    std::printf("[qfs-copy-store] site=0x%x stage=%s dest=0x%x word=%016" PRIx64
                " st0=%.0f depth=%u\n",
                site, stage, cpu.eax, readQword(app, cpu.eax), double(cpu.fpu.st(0)), cpu.fpu.count);
}
} // namespace frdprobe
