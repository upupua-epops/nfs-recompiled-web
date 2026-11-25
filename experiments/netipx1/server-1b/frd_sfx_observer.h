#pragma once

#include "frd_cpu_texture.h"
#include "frd_probe_mode.h"

namespace frdprobe {
inline thread_local uint32_t sfxArchive = 0;
inline constexpr uint32_t sfxBytes = 277928, sfxCount = 59;

inline void observeSfxOpen(win32::WinApplication* app, x86::CPU& cpu)
{
    const uint32_t base = cpu.eax;
    if (!base || !win32::MemMap::containsRange(base, sfxBytes) ||
        uint32_t(app->getMemory<uint32_t>(base)) != 0x49504853 ||
        uint32_t(app->getMemory<uint32_t>(base + 8)) != sfxCount)
        headless::unavailable(app, cpu, "native SFX.FSH archive layout");
    const auto* source = &app->getMemory<uint8_t>(base);
    const bool matches = liveNativeRace
        ? MAIN_THREAD_EM_ASM_INT({ return Module['nativeRaceSfxMatches']($0, $1); }, source, sfxBytes)
        : EM_ASM_INT({ return Module['frdSfxCompare']($0, $1); }, source, sfxBytes);
    if (!matches)
        headless::unavailable(app, cpu, "native SFX.FSH archive load or identity");
    sfxArchive = base;
    std::printf("[frd-sfx-open] site=0x4d53a1 guest=0x%x bytes=%u entries=%u\n", base, sfxBytes, sfxCount);
}

inline void checkSfxAlphaFormat(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!sfxArchive || cpu.esi < sfxArchive || cpu.esi - sfxArchive >= sfxBytes) return;
    const auto offset = cpu.esi - sfxArchive;
    uint32_t name = 0;
    for (unsigned i = 0; i < sfxCount; ++i) {
        const auto directory = sfxArchive + 16 + i * 8;
        if (uint32_t(app->getMemory<uint32_t>(directory + 4)) == offset) {
            name = directory;
            break;
        }
    }
    if (!name || !win32::MemMap::containsRange(cpu.ecx, 0x68))
        headless::unavailable(app, cpu, "SFX source membership or THRASH_about descriptor");
    const auto formats = uint32_t(app->getMemory<uint32_t>(cpu.ecx + 0x30));
    if (!formats || !win32::MemMap::containsRange(formats, 8 * 4))
        headless::unavailable(app, cpu, "SFX texture capability table");
    const auto capability = uint32_t(app->getMemory<uint32_t>(formats + 7 * 4));
    std::printf("[frd-sfx-format] site=0x4d3a8d member=%.4s offset=%u alphaClass=%u requested=%u"
                " width=%u height=%u cpuFormat7=%u alternate5=0x%x\n",
                &app->getMemory<char>(name), offset, cpu.eax, uint32_t(app->getMemory<uint32_t>(cpu.edi)),
                uint32_t(app->getMemory<uint32_t>(cpu.ebp + 0x7a)),
                uint32_t(app->getMemory<uint32_t>(cpu.ebp + 0x72)), capability,
                uint32_t(app->getMemory<uint32_t>(0x8b41b4)));
    if (capability != 1) {
        auto diagnostic = cpu;
        diagnostic.ip = 0x4d3a8d;
        headless::unavailable(app, diagnostic, "SFX reference conversion requires THRASH format 7 ARGB4444");
    }
}

inline void observeSfxSlot(win32::WinApplication* app, x86::CPU& cpu, uint32_t index, uint32_t site)
{
    if (!sfxArchive) return;
    const auto slot = 0x8b41a0 + 4 * index;
    const auto descriptor = uint32_t(app->getMemory<uint32_t>(slot));
    const auto handle = static_cast<CpuTextureApp*>(app)->checkAlternate(cpu, descriptor, index);
    std::printf("[frd-sfx-slot] site=0x%x index=%u slot=0x%x descriptor=0x%x liveHandle=0x%x\n",
                site, index, slot, descriptor, handle);
}

inline void observeLin5Assignment(win32::WinApplication* app, x86::CPU& cpu)
{
    if (cpu.ecx != 93 || !app->getMemory<uint8_t>(cpu.edx + 0x2c)) return;
    const auto descriptor = uint32_t(app->getMemory<uint32_t>(0x8b41b4));
    const auto handle = static_cast<CpuTextureApp*>(app)->checkAlternate(cpu, descriptor, 5);
    if (cpu.ebx != 5 || cpu.eax != handle || app->getMemory<uint32_t>(cpu.edx + 4) != handle)
        headless::unavailable(app, cpu, "FRD material 93 did not retain the native lin5 descriptor handle");
    std::printf("[frd-sfx-consume] read=0x419b2a store=0x419b4d material=93 index=5"
                " descriptor=0x%x liveHandle=0x%x\n", descriptor, handle);
}

inline void checkSfxStateCall(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!sfxArchive) return;
    auto diagnostic = cpu;
    diagnostic.ip = 0x431a7b;
    if (!win32::MemMap::containsRange(cpu.esp, 8))
        headless::unavailable(app, diagnostic, "SFX THRASH_setstate caller stack");
    const auto target = uint32_t(app->getMemory<uint32_t>(0x9ef96c));
    int windows = 0;
    SDL_free(SDL_GetWindows(&windows));
    std::printf("[frd-sfx-state] site=0x431a7b slot=0x9ef96c target=0x%x key=%u value=%u"
                " sdlVideoAudio=%u windows=%d glContext=%p\n",
                target, uint32_t(app->getMemory<uint32_t>(cpu.esp)),
                uint32_t(app->getMemory<uint32_t>(cpu.esp + 4)),
                SDL_WasInit(SDL_INIT_VIDEO | SDL_INIT_AUDIO), windows, SDL_GL_GetCurrentContext());
    if (!target) headless::unavailable(app, diagnostic, "SFX THRASH_setstate@8 is unbound");
}

inline void observeSfxStateReturn(const x86::CPU& cpu)
{
    if (sfxArchive) std::printf("[frd-sfx-state-return] site=0x431a81 eax=%u\n", cpu.eax);
}
} // namespace frdprobe
