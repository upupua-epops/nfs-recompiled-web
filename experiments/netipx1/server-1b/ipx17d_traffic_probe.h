#pragma once

#include <nfs3hp.h>
#include <emscripten.h>
#include <cstdio>
#include <cstdlib>
#include "../ipx17a_race_roster.h"

namespace ipx17d {
inline constexpr unsigned hometownOriginalLimit = 8;

#ifdef SERVER_IPX17A_ROLE_PROBE
inline bool storageConstructorProbe = false;
inline bool storageLive = false;
#endif

inline unsigned trafficPathReports = 0;

inline void describeTrafficPath(win32::WinApplication* app, const x86::CPU& cpu,
                                uint32_t site, uint32_t address) {
    char prefix[65]{};
    unsigned count = 0;
    for (; count < sizeof(prefix) - 1; ++count) {
        if (address > UINT32_MAX - count || !win32::MemMap::containsRange(address + count, 1)) break;
        const auto raw = app->getMemory<uint8_t>(address + count);
        if (!raw) break;
        prefix[count] = raw >= 32 && raw <= 126 ? char(raw) : '.';
    }
    std::printf("[traffic-file] pc=%x at=%.3f fs=%x esp=%x address=%x prefix=%s size=%u\n",
                site, emscripten_get_now(), uint32_t(cpu.efs), uint32_t(cpu.esp), address, prefix, count);
}

inline void beforeTrafficFile(win32::WinApplication* app, const x86::CPU& cpu, uint32_t site) {
    if (trafficPathReports++ < 8) describeTrafficPath(app, cpu, site, cpu.eax);
}

inline void afterTrafficPath(win32::WinApplication* app, const x86::CPU& cpu, uint32_t site) {
    if (trafficPathReports <= 8) describeTrafficPath(app, cpu, site, cpu.eax);
}

inline void beforeTrackPathFormat(win32::WinApplication* app, const x86::CPU& cpu, uint32_t site) {
    const uint32_t stack = cpu.esp;
    if (!win32::MemMap::containsRange(stack, 20)) return;
    const auto word = [&](uint32_t off) { return uint32_t(app->getMemory<uint32_t>(stack + off)); };
    if (trafficPathReports > 8 || (word(16) != 0x53679c && word(16) != 0x5367a8)) return;
    std::printf("[traffic-format] at=%.3f dst=%x fmt=%x root=%x track=%x leaf=%x\n",
                emscripten_get_now(), word(0), word(4), word(8), word(12), word(16));
    describeTrafficPath(app, cpu, site, word(8));
}

// The native type-5 transfer still traverses its original 0x890-byte
// window. Relocate its physical access to the 16 stock configuration rows;
// the logical cursor, scalar header, grid tail and frame size stay original.
inline constexpr uint32_t configurationTransferAddress(uint32_t address) {
    constexpr uint32_t stockConfig = 0x6fd52c;
    if (address >= stockConfig && address < stockConfig + 16 * configStride)
        return configRows + (address - stockConfig);
    return address;
}

// 4781b0 also handles replay images. Its live input points at the legacy
// aggregate header, whose inline car records have been moved separately.
inline constexpr uint32_t liveRaceRecordAddress(uint32_t image, uint32_t address) {
    constexpr uint32_t liveImage = 0x6fbb40;
    constexpr uint32_t stockConfig = liveImage + 0x19ec;
    if (image == liveImage && address >= stockConfig && address < stockConfig + capacity * configStride)
        return configRows + (address - stockConfig);
    return address;
}

inline void applyTrafficConstructorLimit(win32::WinApplication* app, x86::CPU& cpu) {
    const auto get = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const auto humans = get(0x6fd518);
#ifdef SERVER_IPX17A_ROLE_PROBE
    const bool component = storageConstructorProbe;
    if (!component && !storageLive) return;
#else
    constexpr bool component = false;
#endif
    if (!component && (!ipx16b::dedicatedLobbyCapacity(app) || humans != ipx16b::playerCapacity)) return;
    const auto next = get(uint32_t(cpu.ebp) - 4);
    const bool stage = component ? humans == 2 : ipx17a::raceRoster(app, cpu).players == humans;
    if (!stage || next != humans || cpu.ebx || cpu.edi || get(0x6fd520) ||
        get(0x6fd524) || get(0x6fd4ac) || get(0x6fd3b8) || get(0x6fd4e8) ||
        next + hometownOriginalLimit > capacity) {
        std::fputs("[traffic-layout-overflow] Hometown Single Race constructor mismatch\n", stderr);
        std::abort();
    }
    std::printf("[traffic-constructor] stock=%d independent=%u humans=%u machine=%u\n",
                int32_t(cpu.edx), hometownOriginalLimit, humans,
                unsigned(app->getMemory<uint16_t>(0x7a2278)));
    cpu.edx = hometownOriginalLimit;
}

inline void observeTrafficWorld(win32::WinApplication* app, const x86::CPU& cpu) {
    const auto get = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    if (!get(0x7d3680) || !ipx16b::dedicatedLobbyCapacity(app) ||
        !app->executionContextHeld(cpu) || get(0x6fd4ac) || get(0x6fd3b8) ||
        get(0x6fd514) != ipx16b::playerCapacity)
        return;
    const auto tick = get(0x7d3684);
    if (tick % 128) return;
    const auto registered = get(0x5efd8c);
    const auto parked = get(0x56ebc0);
    const auto active = registered <= capacity && parked <= registered ? int(registered - parked) : -1;
    std::printf("[traffic-native-tick] tick=%u machine=%u option=%u limit=%u cars=%u registered=%u parked=%u active=%d at=%.3f\n",
                tick, unsigned(app->getMemory<uint16_t>(0x7a2278)), get(0x6fd4e8), get(0x56ef80),
                get(0x6fd510), registered, parked, active, emscripten_get_now());
}

inline void inspectTrafficStorage(win32::WinApplication* app, x86::CPU&) {
    const auto get = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const auto total = get(0x6fd510);
    const auto registered = get(0x5efd9c);
    const auto trafficCount = get(0x5efd8c);
    const auto bad = [] {
        std::fputs("[traffic-layout-overflow] inconsistent native car registration\n", stderr);
        std::abort();
    };
    if (!total || total != registered || total > capacity || trafficCount > total) bad();

    unsigned trafficIndex = 0;
    for (unsigned row = 0; row < total; ++row) {
        const auto car = get(allCars + row * 4);
        const auto config = configRows + configStride * row;
        if (car != carObjects + carStride * row || get(car + 0x220) != config ||
            get(classified + row * 4) != car || get(previousClassification + row * 4) != car ||
            get(car + 0x1f0) != row) bad();

        const bool configuredTraffic = (get(config + 0x18) & 4) != 0;
        const bool registeredTraffic = (get(car + 0x200) & 0x10) != 0;
        if (configuredTraffic != registeredTraffic) bad();
        if (registeredTraffic && (trafficIndex >= trafficCount || get(traffic + 4 * trafficIndex++) != car)) bad();
    }
    if (trafficIndex != trafficCount) bad();
    std::printf("[traffic-storage-native] cars=%u traffic=%u capacity=%u config=%x primary=%x\n",
                registered, trafficCount, capacity, configRows, allCars);
}
}
