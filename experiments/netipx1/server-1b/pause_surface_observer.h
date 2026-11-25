#pragma once

#include <lib/winapp.h>
#include <array>
#include <cstdio>
#include <emscripten/emscripten.h>

namespace frdprobe {

// All entries come from EA callsites, under the owning guest context.
inline thread_local unsigned surfacePhase = 0;
inline thread_local unsigned pauseEpochs = 0;
inline thread_local bool menuObserved = false;
inline thread_local std::array<unsigned, 3> published{};
inline thread_local uint32_t previousMenu = 0;
inline thread_local int previousSelection = -1;
inline thread_local unsigned raceStarts = 0;

inline uint32_t pauseWord(win32::WinApplication* app, uint32_t address)
{
    return app->getMemory<uint32_t>(address);
}

inline void pauseSurfaceLog(win32::WinApplication* app, const char* event, unsigned site, unsigned argument)
{
    std::printf("[server-1b-pause-surface] event=%s site=%x at=%.3f local=%u stage=%u "
                "tick=%u go=%u paused=%u capture=%u epoch=%u arg=%x\n",
                event, site, emscripten_get_now(), unsigned(app->getMemory<uint16_t>(0x7a2278)),
                surfacePhase, pauseWord(app,0x7d3684), pauseWord(app,0x7d3680),
                pauseWord(app,0x7d36a0), pauseWord(app,0x7a2778),
                pauseWord(app,0x5f1fa8), argument);
}

inline void observePauseSelection(win32::WinApplication* app, uint32_t object)
{
    if (!win32::MemMap::containsRange(object, 0x1e)) return;
    const int first = app->getMemory<int16_t>(object + 0x18);
    const int selection = app->getMemory<int16_t>(object + 0x1a);
    if (object == previousMenu && selection == previousSelection) return;
    static thread_local unsigned reports = 0;
    if (reports++ >= 64) return;
    std::printf("[server-1b-pause-surface] event=selection page=%x first=%d selected=%d key=%x at=%.3f\n",
                object, first, selection, pauseWord(app, 0x664654), emscripten_get_now());
    const bool newPage = object != previousMenu;
    previousMenu = object;
    previousSelection = selection;
    if (!newPage || first < 0 || first >= 2048) return;
    for (int i = 0; i < 32; ++i) {
        const uint32_t widget = 0x604ee0 + (first + i) * 0xbc;
        if (!win32::MemMap::containsRange(widget, 0x68)) break;
        const uint32_t type = pauseWord(app, widget);
        if (!type) break;
        const auto s = [app, widget](unsigned offset) { return int(app->getMemory<int16_t>(widget + offset)); };
        std::printf("[server-1b-pause-surface] event=widget page=%x index=%d type=%u callback=%x activate=%x"
                    " x=%d y=%d width=%d height=%d\n",
                    object, i, type, pauseWord(app, widget + 0x30), pauseWord(app, widget + 0x64),
                    s(0x1c), s(0x1a), s(0x1e), s(0x20));
    }
}

inline void observePauseKeyPath(win32::WinApplication* app, x86::CPU& cpu, uint32_t site)
{
    if (surfacePhase != 1 || !app->executionContextHeld(cpu)) return;
    const bool polling = site == 0x451a08;
    const uint32_t key = polling ? uint32_t(cpu.ebx) : uint16_t(cpu.dx);
    if (site != 0x4613cd && !key) return;
    static thread_local unsigned reports = 0;
    if (reports++ >= 96) return;
    const uint32_t page = site == 0x44a2d0 ? uint32_t(cpu.eax) : pauseWord(app, 0x559230);
    const uint32_t widget = uint32_t(cpu.esi);
    const uint32_t action = site == 0x4613cd && win32::MemMap::containsRange(widget, 0x68)
        ? pauseWord(app, widget + 0x64) : 0;
    std::printf("[server-1b-pause-surface] event=key-path site=%x page=%x key=%x "
                "arg=%x action=%x at=%.3f\n",
                site, page, key, uint32_t(cpu.eax), action, emscripten_get_now());
    observePauseSelection(app, page);
}

inline void observePauseNative(win32::WinApplication* app, x86::CPU& cpu, unsigned site)
{
    if (site == 0x4c62a0 || site == 0x4c63f0) {
        surfacePhase = 0;
        pauseEpochs = 0;
        menuObserved = false;
        published.fill(0);
        previousMenu = 0;
        previousSelection = -1;
        if (site == 0x4c63f0 && app->getMemory<uint16_t>(0x7a2276) == 2
                && app->executionContextHeld(cpu) && raceStarts < 4)
            pauseSurfaceLog(app, "race-init", site, ++raceStarts);
        return;
    }
    if (app->getMemory<uint16_t>(0x7a2276) != 2 || !app->executionContextHeld(cpu))
        return;
    switch (site) {
        case 0x4c58d1: pauseSurfaceLog(app, "restart-return", site, cpu.eax); break;
        case 0x4c5911: pauseSurfaceLog(app, "quit32-return", site, cpu.eax); break;
        case 0x4c5573: pauseSurfaceLog(app, "finish7-return", site, cpu.eax); break;
        case 0x4c56c7:
            if (pauseEpochs == 0) pauseSurfaceLog(app, "runtime8", site, cpu.edx);
            break;
        case 0x4c4dc4:
            if (pauseEpochs++ != 0) break;
            surfacePhase = 1;
            menuObserved = false;
            previousMenu = 0;
            pauseSurfaceLog(app, "paused", site, 0);
            break;
        case 0x4c4c07:
            if (surfacePhase != 1 || menuObserved) break;
            menuObserved = true;
            pauseSurfaceLog(app, "menu", site, 0);
            break;
        case 0x4c4c0c:
            if (surfacePhase == 1) {
                observePauseSelection(app, pauseWord(app, 0x559230));
                if (cpu.eax) pauseSurfaceLog(app, "menu-action", site, cpu.eax);
            }
            break;
        case 0x4c4c37:
            if (surfacePhase != 1) break;
            surfacePhase = 2;
            pauseEpochs = 0;
            pauseSurfaceLog(app, "continue-return", site, 0);
            break;
    }
}

inline void observePauseSurface(win32::WinApplication* app, x86::CPU& cpu, unsigned site, unsigned slot)
{
    // Count one publication boundary per stage and preserve every first read/lock site.
    if (!pauseWord(app, 0x7d3680) || app->getMemory<uint16_t>(0x7a2276) != 2) return;
    if (slot == 0x9ef940) {
        if (published[surfacePhase]++ == 0) pauseSurfaceLog(app, "pageflip", site, 0);
        return;
    }
    static thread_local std::array<unsigned, 3> access{};
    if (access[surfacePhase]++ >= 12) return;
    const char* name = slot == 0x9ef954 ? "lock" : slot == 0x9ef95c ? "unlock" : "readrect";
    pauseSurfaceLog(app, name, site, win32::MemMap::containsRange(cpu.esp, 4) && slot != 0x9ef954
                                  ? pauseWord(app, cpu.esp) : 0);
}

inline void observePauseWindowKey(win32::WinApplication* app, x86::CPU& cpu)
{
    const uint32_t sp = cpu.esp;
    if (!win32::MemMap::containsRange(sp, 20)) return;
    const auto message = pauseWord(app, sp + 8), key = pauseWord(app, sp + 12);
    if ((message != 0x100 && message != 0x101) ||
        (key != 9 && key != 13 && key != 27 && (key < 37 || key > 40))) return;
    static thread_local unsigned reports = 0;
    if (reports++ < 96)
        std::printf("[server-1b-pause-surface] event=wndproc hwnd=%x key=%u msg=%x at=%.3f\n",
                    pauseWord(app, sp + 4), key, message, emscripten_get_now());
}

}
