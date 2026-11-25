#pragma once

#include "world_presentation_observer.h"
#include "scene_producer_fragments.h"
#include <emscripten/emscripten.h>
#ifdef SERVER_IPX17A_ROLE_PROBE
#include "ipx17a_command_clock.h"
#endif

namespace frdprobe {

inline thread_local const x86::CPU* sceneCpu = nullptr;
inline thread_local unsigned preparedTriangles = 0;
inline thread_local unsigned rejectedSite = 0;
inline thread_local const x86::CPU* hudCpu = nullptr;
inline thread_local bool frontendScene = false;

inline bool ownsOriginalWorldView(win32::WinApplication* app, x86::CPU& cpu)
{
    return observingWorldView && !cpu.terminate && app->executionContextHeld(cpu) &&
#ifdef SERVER_2A_AUTHORITY
        app->getMemory<uint32_t>(0x6fd3b0) == 1 && app->getMemory<uint32_t>(0x7a22e0) == 0 &&
        app->getMemory<uint32_t>(0x6fd514) == 2 &&
#else
        ((app->getMemory<uint16_t>(0x7a2276) == 2 && app->getMemory<uint16_t>(0x7a2278) == 0)
#ifdef SERVER_IPX17A_ROLE_PROBE
         || (ipx17a::testActiveRace && ipx17a::useHostCommandClock(app, cpu))
#endif
        ) &&
#endif
        !app->getMemory<uint32_t>(0x7a2778);
}

inline void sceneObservation(win32::WinApplication* app)
{
    const auto tick = uint32_t(app->getMemory<uint32_t>(0x7d3684));
    const auto go = uint32_t(app->getMemory<uint32_t>(0x7d3680));
    static uint32_t lastTick = 0;
    static unsigned reports = 0;
    if (tick <= lastTick || reports >= 20 ||
        (tick >= 16 && !go) || (go && tick >= 544 && tick - lastTick < 64))
        return;
    lastTick = tick;
    ++reports;
    std::printf("[server-1b-scene-sample] tick=%u go=%u atNs=%llu cursor=%u credit=%u input=%x,%x\n",
        tick, go, static_cast<unsigned long long>(SDL_GetTicksNS()),
        uint32_t(app->getMemory<uint32_t>(0x7d36b0)), uint32_t(app->getMemory<uint32_t>(0x560104)),
        uint32_t(app->getMemory<uint32_t>(0x7d36f0)), uint32_t(app->getMemory<uint32_t>(0x7d36f4)));
}

struct WorldSceneEmission {
    explicit WorldSceneEmission(win32::WinApplication* app, x86::CPU& cpu, bool nativePhase = true) : app(app)
    {
        if (!nativePhase || sceneCpu || !ownsOriginalWorldView(app, cpu)) return;
        sceneCpu = &cpu;
        preparedTriangles = 0;
        active = true;
    }

    ~WorldSceneEmission()
    {
        if (!active) return;
        static unsigned reports = 0;
        if (preparedTriangles && reports++ < 8)
            std::printf("[server-1b-scene-prepared] triangles=%u rasterized=0\n", preparedTriangles);
        if (preparedTriangles && !sceneCpu->terminate) sceneObservation(app);
        sceneCpu = nullptr;
    }

    bool active = false;
    win32::WinApplication* app;
};

struct FrontendSceneEmission {
    bool active = false;

    FrontendSceneEmission(win32::WinApplication* app, x86::CPU& cpu, bool enabled = true)
    {
        const auto page = app->getMemory<uint32_t>(0x559230);
        bool supportedPage = page == 0x6040d0;
#ifdef SERVER_2A_AUTHORITY
        // 0x4495d1 stores the menu resource name at page+0x14.
        if (!supportedPage && app->getMemory<uint32_t>(0x6fd3b0) == 1 &&
            !app->getMemory<uint32_t>(0x7a22e0) && page > 0x6040d0 &&
            page < 0x604ee0 && (page - 0x6040d0) % 36 == 0 &&
            win32::MemMap::containsRange(page, 36)) {
            const uint32_t name = app->getMemory<uint32_t>(page+0x14);
            const char expected[] = "mainsplt";
            if (win32::MemMap::containsRange(name, sizeof(expected))) {
                supportedPage = true;
                for (unsigned i = 0; i < sizeof(expected); ++i)
                    supportedPage &= app->getMemory<char>(name+i) == expected[i];
            }
        }
#endif
        if (!enabled || !renderingOriginalFrontend || sceneCpu || cpu.terminate || !app->executionContextHeld(cpu) ||
            app->getMemory<uint32_t>(0x7a2778) || !supportedPage || cpu.eax != page ||
            app->getMemory<uint32_t>(0x9f38e4) != 640 || app->getMemory<uint32_t>(0x9f38e8) != 480)
            return;
        preparedTriangles = 0;
        sceneCpu = &cpu;
        frontendScene = active = true;
    }

    ~FrontendSceneEmission()
    {
        if (!active) return;
        static thread_local unsigned reports = 0;
        if (preparedTriangles && reports++ < 6)
            std::printf("[server-1b-frontend-prepared] triangles=%u terminated=%u\n",
                        preparedTriangles, unsigned(sceneCpu->terminate));
        frontendScene = false;
        sceneCpu = nullptr;
    }
};

inline void observeFrontendProgress(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!renderingOriginalFrontend || !app->executionContextHeld(cpu)) return;
    const auto page = app->getMemory<uint32_t>(0x559230);
    if (!win32::MemMap::containsRange(page, 0x1c)) return;
    const auto selection = app->getMemory<int16_t>(page + 0x1a);
    static thread_local unsigned frames = 0, changes = 0;
    static thread_local int lastSelection = -1;
    ++frames;
    if ((frames <= 3 || selection != lastSelection) && changes++ < 12)
        std::printf("[native-frontend-progress] site=0x44b3d9 at=%.3f iteration=%u page=%x selected=%d "
                    "session=%u machines=%u timer=%u tick=%u ended=%u\n",
                    emscripten_get_now(), frames, uint32_t(page), int(selection),
                    uint32_t(app->getMemory<uint32_t>(0x7a22e0)),
                    unsigned(app->getMemory<uint16_t>(0x7a2276)),
                    uint32_t(app->getMemory<uint32_t>(0x79c1a4)),
                    uint32_t(app->getMemory<uint32_t>(0x7d3684)),
                    uint32_t(app->getMemory<uint32_t>(0x7d369c)));
    lastSelection = selection;
}

inline bool prepareSceneGeometry(win32::WinApplication* app, x86::CPU& cpu, unsigned slot, unsigned site)
{
    const auto reject = [site](const char* reason) {
        if (observingWorldView && rejectedSite != site) {
            rejectedSite = site;
            std::printf("[server-1b-scene-declined] site=%x reason=%s\n", site, reason);
        }
        return false;
    };
    if (sceneCpu != &cpu || cpu.terminate || app->getMemory<uint32_t>(0x7a2778))
        return reject("outside supported scene");
    if (frontendScene && (!app->executionContextHeld(cpu) ||
        (site != 0x4c1433 && site != 0x4c3aae))) return false;
    const bool fan = slot == 0x9ef960;
    const unsigned arguments = fan ? 2 : slot == 0x9ef94c ? 4 : 3;
    const uint32_t sp = cpu.esp;
    if (sp < 256 || !win32::MemMap::containsRange(sp - 256, 256 + 4 * arguments))
        return reject("guest stack range");

    if (fan) {
        const uint32_t count = app->getMemory<uint32_t>(sp);
        const uint32_t vertices = app->getMemory<uint32_t>(sp + 4);
        if (!count || count > 30 || !win32::MemMap::containsRange(vertices, 32 * (count + 2)))
            return reject("fan range");
    } else {
        uint32_t vertices[4]{};
        for (unsigned i = 0; i < arguments; ++i)
            vertices[i] = app->getMemory<uint32_t>(sp + 4 * i);
        if (win32::MemMap::containsRanges(vertices, arguments, 32) != (1u << arguments) - 1)
            return reject("vertex range");
    }

    // These addresses are the Modern producer's own stack-local vertices.
    // The original Glide submission consumes them without returning a guest value.
    const auto omitEmission = [sp](win32::WinApplication* app, uint32_t args) {
        NFS2_ASSERT(args >= sp - 256 && args <= sp - 12);
        for (unsigned i = 0; i < 3; ++i) {
            const uint32_t vertex = app->getMemory<uint32_t>(args + 4 * i);
            NFS2_ASSERT(vertex >= sp - 256 && vertex <= sp - 32);
        }
        nativeWorldPixelsOmitted = true;
        ++preparedTriangles;
        return true;
    };

    cpu.esp -= 4; // Enter the original Modern preparation frame.
    if (fan) prepare_drawtrifan(app, cpu, omitEmission);
    else if (slot == 0x9ef94c) prepare_drawquad(app, cpu, omitEmission);
    else prepare_drawtri(app, cpu, omitEmission);
    NFS2_ASSERT(cpu.esp == sp + 4 * arguments);
    return true;
}

struct WorldHudEmission {
    bool active = false;

    WorldHudEmission(win32::WinApplication* app, x86::CPU& cpu, bool nativePhase = true)
    {
        if (!nativePhase || hudCpu || !ownsOriginalWorldView(app, cpu)) return;
        hudCpu = &cpu;
        active = true;
    }

    ~WorldHudEmission()
    {
        if (active) hudCpu = nullptr;
    }
};

inline bool prepareHudMesh(win32::WinApplication* app, x86::CPU& cpu, unsigned slot)
{
    const auto reject = [slot](const char* reason) {
        static thread_local unsigned reports = 0;
        if (observingWorldView && reports++ < 8)
            std::printf("[server-1b-hud-declined] slot=%x reason=%s\n", slot, reason);
        return false;
    };
    if (hudCpu != &cpu || !ownsOriginalWorldView(app, cpu)) return reject("outside supported HUD");
    const bool lines = slot == 0x9ef90c;
    constexpr uint32_t vertexBytes = 32, stackReserve = 256;
    const uint32_t sp = cpu.esp;
    if (sp < stackReserve || !win32::MemMap::containsRange(sp - stackReserve, stackReserve + 12))
        return reject("guest stack range");
    const uint32_t count = app->getMemory<uint32_t>(sp);
    const uint32_t vertices = app->getMemory<uint32_t>(sp + 4);
    const uint32_t indices = app->getMemory<uint32_t>(sp + 8);
    const unsigned stride = lines ? 2 : 4;
    if (!count || count > 512 || !vertices || !indices ||
        !win32::MemMap::containsRange(indices, count * stride * 4))
        return reject("mesh arguments");
    uint32_t lineVertices = 0;
    if (lines) {
        constexpr uint32_t queue = 0x793108;
        if (uint32_t(cpu.ebx) != queue || vertices != queue + 4 || indices != queue + 0x8004 ||
            !win32::MemMap::containsRange(queue, 4)) return reject("line queue provenance");
        lineVertices = app->getMemory<uint32_t>(queue);
        if (lineVertices > 1024 || lineVertices / 2 != count ||
            !win32::MemMap::containsRange(vertices, lineVertices * vertexBytes))
            return reject("line queue range");
    }
    for (uint32_t i = 0; i < count * stride; ++i) {
        const uint32_t index = app->getMemory<uint32_t>(indices + 4 * i);
        if (lines) {
            if (index >= lineVertices) return reject("line vertex index");
        } else {
            const uint64_t address = uint64_t(vertices) + uint64_t(index) * vertexBytes;
            if (address > UINT32_MAX || !win32::MemMap::containsRange(uint32_t(address), vertexBytes))
                return reject("quad vertex range");
        }
    }

    // The producer and the caller still execute. Stop only at the
    // void Glide submission of the producer's stack-local vertices.
    unsigned prepared = 0;
    cpu.esp -= 4;
    const auto omit = [sp, &prepared, lines](win32::WinApplication* app, uint32_t args) {
        const unsigned vertices = lines ? 2 : 3;
        NFS2_ASSERT(args >= sp - stackReserve && args <= sp - 4 * vertices);
        for (unsigned i = 0; i < vertices; ++i) {
            const uint32_t vertex = app->getMemory<uint32_t>(args + 4 * i);
            NFS2_ASSERT(vertex >= sp - stackReserve && vertex <= sp - vertexBytes);
        }
        ++prepared;
        return true;
    };
    if (lines) prepare_drawlinemesh(app, cpu, omit);
    else prepare_drawquadmesh(app, cpu, omit);
    NFS2_ASSERT(prepared == count * (lines ? 1 : 2) && cpu.esp == sp + 12);
    nativeWorldPixelsOmitted = true;
    static unsigned reports = 0;
    if (reports++ < 20)
        std::printf("[server-1b-hud-prepared] slot=%x count=%u submissions=%u tick=%u queued=%u rasterized=0\n",
                    slot, count, prepared, uint32_t(app->getMemory<uint32_t>(0x7d3684)), lineVertices);
    return true;
}

}
