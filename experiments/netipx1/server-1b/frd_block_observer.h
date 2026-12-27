#pragma once

#include "headless_observer.h"
#include "frd_probe_mode.h"
#include <lib/custom_event_files.h>
#ifdef SERVER_1B_FRD_SFX
#include "world_init_observer.h"
#endif

namespace frdprobe {
inline void inspectTrackBlocks(win32::WinApplication* app, x86::CPU& cpu)
{
    constexpr uint32_t base = 0x571370, stride = 1472;
    const uint32_t last = app->getMemory<uint32_t>(0x5dd83c);
    const uint32_t arenaUsed = app->getMemory<uint32_t>(0x552e00);
    if (last != 119 || !arenaUsed || arenaUsed > 0x310000 ||
        !win32::MemMap::containsRange(base, (last + 1) * stride))
        headless::unavailable(app, cpu, "native FRD block table or arena");
    std::printf("[frd-blocks] last=%u count=%u base=0x%x stride=%u arenaUsed=%u\n",
                last, last + 1, base, stride, arenaUsed);
    if (!liveNativeRace)
        EM_ASM({ Module['frdInspect']($0, $1, $2, $3); }, &app->getMemory<uint8_t>(base), last + 1, stride, base);
}

inline void stopMaterial(win32::WinApplication* app, x86::CPU& cpu, uint32_t site, uint32_t descriptor)
{
    std::printf("[frd-material-boundary] site=0x%x material=%u textureIndex=%u eaDescriptor=0x%x\n",
                site, cpu.ecx, cpu.ebx, descriptor);
    inspectTrackBlocks(app, cpu);
    auto diagnostic = cpu;
    diagnostic.ip = site;
    headless::unavailable(app, diagnostic, "FRD material requires an EA texture outside the loaded track SHPI");
}

#ifdef SERVER_1B_FRD_SFX
inline void initializeUnusedHometownDescriptors(win32::WinApplication* app, x86::CPU& cpu)
{
    constexpr uint32_t stride = 44, count = 176, end = 180;
    if (liveNativeRace && (custom_event::roomTrackProjection.load(std::memory_order_acquire) >= 0 ||
                           app->getMemory<uint32_t>(0x6fd4ac) >= 2)) {
        const uint32_t table = app->getMemory<uint32_t>(0x5dd858);
        const uint32_t loaded = app->getMemory<uint32_t>(0x5dd854);
        const uint32_t mirror = app->getMemory<uint32_t>(0x6fd4c4);
        for (unsigned row = 0; row < 16; ++row) {
            const int slot = MAIN_THREAD_EM_ASM_INT({
                return Module.nativeUnusedTrackSlot?.($0, $1, $2, 0, 0) ?? -1;
            }, mirror, loaded, row);
            if (slot < 0) break;
            if (unsigned(slot) < loaded || slot >= 2048 || !table ||
                !win32::MemMap::containsRange(table, (unsigned(slot) + 1) * stride))
                headless::unavailable(app, cpu, "custom circuit texture descriptor table");
            // Only material slots proved unused by all FRD geometry are initialized here.
            app->getMemory<uint32_t>(table + unsigned(slot) * stride + 4) = 0;
        }
        return;
    }
    if (!liveNativeRace || app->getMemory<uint32_t>(0x6fd4ac) != 0 ||
        app->getMemory<uint32_t>(0x5dd854) != count)
        return;
    const uint32_t table = app->getMemory<uint32_t>(0x5dd858);
    if (!table || !win32::MemMap::containsRange(table, end * stride))
        headless::unavailable(app, cpu, "native Hometown texture descriptor table");
    // 41db10 produced only the SHPI records. The pinned FRD also reads
    // four unreferenced slots at the end, which the EA allocator leaves uninitialized.
    for (uint32_t index = count; index < end; ++index)
        app->getMemory<uint32_t>(table + index * stride + 4) = 0;
    std::printf("[frd-unused-descriptors-initialized] site=41dc90 table=%x first=%u last=%u\n",
                table, count, end - 1);
}

inline void checkPrimaryMaterial(win32::WinApplication* app, x86::CPU& cpu)
{
    const uint32_t loaded = app->getMemory<uint32_t>(0x5dd854);
    const uint32_t index = cpu.ebx, material = cpu.ecx;
    if (index < loaded) return;

    if (custom_event::roomTrackProjection.load(std::memory_order_acquire) >= 0 ||
        (liveNativeRace && app->getMemory<uint32_t>(0x6fd4ac) >= 2)) {
        const uint32_t table = app->getMemory<uint32_t>(0x5dd858);
        const uint32_t mirror = app->getMemory<uint32_t>(0x6fd4c4);
        const int proven = MAIN_THREAD_EM_ASM_INT({
            return Module.nativeUnusedTrackSlot?.($0, $1, -1, $2, $3) ?? -1;
        }, mirror, loaded, material, index);
        if (proven >= 0 && unsigned(proven) == index && index < 2048 && table &&
            win32::MemMap::containsRange(table, (index + 1) * 44) &&
            win32::MemMap::containsRange(cpu.edx, 47) &&
            app->getMemory<uint8_t>(cpu.edx + 43) == 0xff && !app->getMemory<uint8_t>(cpu.edx + 44) &&
            !app->getMemory<uint32_t>(table + index * 44 + 4))
            return;
        stopMaterial(app, cpu, 0x419b2f, 0);
        return;
    }

    // The SHA-pinned Hometown FRD has four unused records with flag FF and
    // indices 176..179. They address empty entries in EA's larger allocation.
    // Let the original MOV read the actual slot and store it in the material.
    if (app->getMemory<uint32_t>(0x6fd4ac) == 0 && loaded == 176 &&
        material >= 219 && material <= 222 && index == material - 43 &&
        win32::MemMap::containsRange(cpu.edx, 47) &&
        app->getMemory<uint8_t>(cpu.edx + 43) == 0xff &&
        app->getMemory<uint8_t>(cpu.edx + 44) == 0) {
        const uint32_t table = app->getMemory<uint32_t>(0x5dd858);
        const uint32_t slot = table + index * 44 + 4;
        if (table && win32::MemMap::containsRange(table, (index + 1) * 44)) {
            const uint32_t handle = app->getMemory<uint32_t>(slot);
            if (!handle || isReleasedSkyWord(slot, handle)) {
                std::printf("[frd-unused-material] site=0x419b49 material=%u index=%u loaded=%u"
                            " mappedSlot=0x%x word=0x%x source=%s\n", material, index, loaded, slot, handle,
                            handle ? "released-sky" : "zero");
                return;
            }
            stopMaterial(app, cpu, 0x419b2f, handle);
        }
    }
    stopMaterial(app, cpu, 0x419b2f, 0);
}
#endif
} // namespace frdprobe
