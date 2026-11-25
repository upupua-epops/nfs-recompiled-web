#pragma once

#include "headless_observer.h"
#include <cstdio>

namespace frdprobe {
using win32::WinApplication;

inline uint32_t textureWord(WinApplication* app, uint32_t address)
{
    return app->getMemory<uint32_t>(address);
}

inline bool textureMapped(uint32_t address, uint32_t bytes)
{
    return address && win32::MemMap::containsRange(address, bytes);
}

inline bool firstTrackTexture(WinApplication* app, uint32_t source)
{
    const auto archive = textureWord(app, 0x5dd850);
    if (!textureMapped(archive, 24) || textureWord(app, archive) != 0x49504853) return false;
    return uint64_t(archive) + textureWord(app, archive + 20) == source;
}

inline void textureInput(WinApplication* app, const x86::CPU& cpu)
{
    if (!firstTrackTexture(app, cpu.edi) || !textureMapped(cpu.edi, 16)) return;
    std::printf("[frd-texture-input] site=0x4d4099 shpiEntry=0 source=0x%x type=0x%x width=%u height=%u"
                " eaDescriptor=0x%x preferredEdge=%u about=0x%x aboutExport=0x%x\n",
                cpu.edi, unsigned(app->getMemory<uint8_t>(cpu.edi)),
                unsigned(app->getMemory<uint16_t>(cpu.edi + 4)),
                unsigned(app->getMemory<uint16_t>(cpu.edi + 6)), cpu.esi, cpu.ebx,
                textureWord(app, 0x7a3a5c), textureWord(app, 0x9ef980));
}

inline void textureConvert(WinApplication* app, const x86::CPU& cpu, bool before)
{
    if (!textureMapped(cpu.ebp - 0x14, 40)) return;
    const auto source = textureWord(app, cpu.ebp - 0x14);
    const auto scratch = before ? cpu.eax : cpu.edi;
    if (!firstTrackTexture(app, source) || !textureMapped(scratch, 16)) return;
    std::printf("[frd-texture-convert] stage=%s site=0x%x scratch=0x%x sizeArg=%u format=%u"
                " scratchWidth=%u scratchHeight=%u\n",
                before ? "in" : "out", before ? 0x4d3f97 : 0x4d3f9c, scratch,
                textureWord(app, cpu.ebp - 4), textureWord(app, cpu.ebp + 0x10),
                unsigned(app->getMemory<uint16_t>(scratch + 4)),
                unsigned(app->getMemory<uint16_t>(scratch + 6)));
}

inline void requireTextureAbout(WinApplication* app, const x86::CPU& cpu, uint32_t site)
{
    if (textureMapped(cpu.ecx, 0x68)) return;
    auto diagnostic = cpu;
    diagnostic.ip = site;
    headless::unavailable(app, diagnostic, "THRASH_about capability descriptor is absent before texture conversion");
}

inline void textureBounds(WinApplication* app, const x86::CPU& cpu)
{
    if (!firstTrackTexture(app, cpu.esi)) return;
    std::printf("[frd-texture-bounds-read] site=0x4d37f3 about=0x%x requestedEdge=%u live=%u\n",
                cpu.ecx, cpu.ebx, unsigned(textureMapped(cpu.ecx, 0x68)));
    requireTextureAbout(app, cpu, 0x4d37f3);
    std::printf("[frd-texture-bounds] min=%u/%u max=%u/%u\n",
                textureWord(app, cpu.ecx + 0x10), textureWord(app, cpu.ecx + 0x1c),
                textureWord(app, cpu.ecx + 0x14), textureWord(app, cpu.ecx + 0x20));
}

inline void textureCapabilities(WinApplication* app, const x86::CPU& cpu)
{
    if (!firstTrackTexture(app, cpu.esi)) return;
    const bool live = textureMapped(cpu.ecx, 0x68);
    std::printf("[frd-texture-capability-read] site=0x4d386c about=0x%x live=%u requestedFormat=%u",
                cpu.ecx, unsigned(live), cpu.edx);
    if (live) {
        const auto formats = textureWord(app, cpu.ecx + 0x30);
        std::printf(" formats=0x%x", formats);
        if (cpu.edx < 13 && textureMapped(formats, (cpu.edx + 1) * 4))
            std::printf(" capability=0x%x", textureWord(app, formats + cpu.edx * 4));
    }
    std::putchar('\n');
    requireTextureAbout(app, cpu, 0x4d386c);
}

inline void textureFormatCleared(WinApplication* app, const x86::CPU& cpu)
{
    if (firstTrackTexture(app, cpu.esi))
        std::printf("[frd-texture-format-cleared] site=0x4d3876 format=%u\n", cpu.ebx);
}
} // namespace frdprobe
