#pragma once

#include "../ipx17d_traffic_layout.h"
#include "headless_observer.h"
#include "frd_probe_mode.h"

namespace frdprobe {
void observeLoadingBitmaps(win32::WinApplication*, const x86::CPU&);
void finishLoadingSlideTile();
void forgetLoadingBitmap(unsigned);
void observeLoadingPresentWait(win32::WinApplication*, x86::CPU&);
void observeLoadingPresentReturn(win32::WinApplication*, const x86::CPU&);
void observeLoadingTimerEntry(win32::WinApplication*, const x86::CPU&, unsigned);
void observeLoadingTimerSignal(const x86::CPU&);
void observeLoadingTimerWrite(win32::WinApplication*, const x86::CPU&);
void observeLoadingInputQueue(win32::WinApplication*, x86::CPU&);
void observeLoadingBarrier3(win32::WinApplication*, x86::CPU&);

inline void observeLoadingSlideSite(unsigned site)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    std::printf("[loading-slide-site] site=0x%x\n", site);
    std::fflush(stdout);
}

inline thread_local uint32_t releasedSkyBase = 0;
inline constexpr uint32_t skyBytes = 377204;
inline thread_local uint32_t verifiedSkyBytes = skyBytes;

inline void observeSkyReleased(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!liveNativeRace && !EM_ASM_INT({ return Module['worldInitProbe']; })) return;
    // ESI still holds the archive's guest address after 47ada4 -> 4e1890.
    // Keep only its former address for comparison with the pinned input file.
    releasedSkyBase = cpu.esi;
    std::printf("[world-sky-released] site=0x47ada4 base=0x%x bytes=%u\n", releasedSkyBase, verifiedSkyBytes);
}

inline void observeSkyArchive(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!liveNativeRace && !EM_ASM_INT({ return Module['worldInitProbe']; })) return;
    const unsigned track = app->getMemory<uint32_t>(0x6fd4ac);
    verifiedSkyBytes = liveNativeRace
        ? MAIN_THREAD_EM_ASM_INT({ return Module['nativeRaceSkyLength']($0); }, track)
        : skyBytes;
    if (!verifiedSkyBytes || !cpu.eax || !win32::MemMap::containsRange(cpu.eax, verifiedSkyBytes))
        headless::unavailable(app, cpu, "native SKY.FSH archive mapping");
    const auto* source = &app->getMemory<uint8_t>(cpu.eax);
    const bool matches = liveNativeRace
        ? MAIN_THREAD_EM_ASM_INT({ return Module['nativeRaceSkyMatches']($0, $1, $2); }, source, verifiedSkyBytes, track)
        : EM_ASM_INT({ return Module['worldSkyCompare']($0, $1); }, source, skyBytes);
    if (!matches)
        headless::unavailable(app, cpu, "native SKY.FSH bytes differ from the original archive");
    if (liveNativeRace)
        std::printf("[world-sky-verified] track=%u bytes=%u\n", track, verifiedSkyBytes);
}

inline bool isReleasedSkyWord(uint32_t slot, uint32_t word)
{
    if (!releasedSkyBase || slot < releasedSkyBase || slot - releasedSkyBase > skyBytes - 4) return false;
    const auto offset = slot - releasedSkyBase;
    return liveNativeRace
        ? MAIN_THREAD_EM_ASM_INT({ return Module['nativeRaceSkyWord']($0) === ($1 >>> 0); }, offset, word)
        : EM_ASM_INT({ return Module['worldSkyWord']($0) === ($1 >>> 0); }, offset, word);
}

inline void observeWorldInit(win32::WinApplication* app, const char* stage)
{
    const auto read = [&](uint32_t p) { return uint32_t(app->getMemory<uint32_t>(p)); };
    int windows = 0;
    SDL_free(SDL_GetWindows(&windows));
    std::printf("[world-init] stage=%s machines=%u slots=%u configuredCars=%u registeredCars=%u localSlot=%u"
                " firstCar=0x%x secondCar=0x%x"
                " frd=0x%x col=0x%x ccm=0x%x simhts=0x%x trackTextures=0x%x"
                " sdlVideoAudio=%u windows=%d glContext=%p\n", stage,
                unsigned(app->getMemory<uint16_t>(0x7a2276)), read(0x6fd514), read(0x6fd510),
                read(0x5efd9c), read(0x6fd4f4), read(ipx17d::liveAllCars), read(ipx17d::liveAllCars + 4),
                read(0x552dfc), read(0x552e18), read(0x552e48), read(0x552e54), read(0x5dd858),
                SDL_WasInit(SDL_INIT_VIDEO | SDL_INIT_AUDIO), windows, SDL_GL_GetCurrentContext());
}

inline void observeWorldFogCall(win32::WinApplication* app, const x86::CPU& cpu)
{
    if (!EM_ASM_INT({ return Module['worldInitProbe']; }) ||
        !win32::MemMap::containsRange(cpu.esp, 8)) return;
    const auto read = [&](uint32_t p) { return uint32_t(app->getMemory<uint32_t>(p)); };
    std::printf("[world-fog-call] site=0x4319c5 target=0x%x key=%u value=%u eaCache=0x%x"
                " horizonValue=0x%x horizonFlag=0x%x\n", read(0x9ef96c), read(cpu.esp),
                read(cpu.esp + 4), read(0x554e68), read(0x678b40), read(0x678b44));
    observeWorldInit(app, "before-fog-dispatch");
}

inline void observeSessionStage(win32::WinApplication* app, const char* stage)
{
    if (liveNativeRace || EM_ASM_INT({ return Module['sessionInitProbe']; })) observeWorldInit(app, stage);
}
inline void observeLoadingModeGuard(win32::WinApplication* app, const x86::CPU& cpu)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    const auto read = [&](uint32_t p) { return uint32_t(app->getMemory<uint32_t>(p)); };
    std::printf("[loading-mode] site=0x4beee3 requested=%u modeCount=%u current=%u frontend=%u cancel=%u\n",
                uint32_t(cpu.ebx), uint32_t(cpu.ecx), read(0x55fec0), read(0x79f288), read(0x55e88c));
    std::fflush(stdout);
}
inline void observeLoadingFlag(win32::WinApplication* app, const x86::CPU& cpu)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    const auto read = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    std::printf("[logical-loading-flag] site=0x494cec frontend=%u source=%u hwnd=0x%x mode=%u\n",
                read(0x79f288), uint32_t(cpu.edx), read(0x9f3d24), read(0x55fec0));
}
void checkLoadingWindowStyle(win32::WinApplication* app, x86::CPU& cpu);
void observeLogicalHandle(win32::WinApplication* app, x86::CPU& cpu);
void observeLogicalGeometry(win32::WinApplication* app, x86::CPU& cpu);
} // namespace frdprobe
