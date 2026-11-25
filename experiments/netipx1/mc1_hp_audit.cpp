#include "mc1_hp_audit.h"

#include <lib/memmap.h>
#include <lib/webperformance.h>
#include "nfs3hp.h"
#include <emscripten/emscripten.h>
#include <array>
#include <atomic>
#include <cstdio>
#include <string>

namespace win32::webperf { extern thread_local uint32_t mc1VmReleases; }

namespace mc1_hp {
namespace {

struct Row {
    double at;
    double elapsed;
    uint32_t routine;
    uint32_t tick;
    int32_t identity;
    int32_t before;
    int32_t after;
    uint8_t flags;
    bool held;
};

enum State { idle, armed, finishRequested, ready };
std::atomic<int> state{idle};
std::array<Row, 16384> rows;
size_t count = 0;
size_t dropped = 0;
thread_local bool inTick = false;
thread_local uint32_t currentTick = 0;

bool includesCallback(uint32_t routine) {
    return routine == 0x40c9f0 || routine == 0x4032e0 || routine == 0x4088f0 ||
           routine == 0x409c00 || routine == 0x40bf50 || routine == 0x4a2830;
}

uint32_t modeField(uint32_t routine) {
    if (routine == 0x4032e0) return 0x70c;
    if (routine == 0x40c9f0) return 0x6dc;
    return 0;
}

void record(Row row) {
    if (count == rows.size()) {
        ++dropped;
        return;
    }
    rows[count++] = row;
}

}

Tick::Tick(win32::WinApplication* app, x86::CPU& cpu) {
    const auto request = state.load(std::memory_order_acquire);
    if (request != armed && request != finishRequested) return;
    if (app->getMemory<x86::reg32>(0x6fd3b8) != 3) return;

    tick = app->getMemory<x86::reg32>(0x7d3684);
    currentTick = tick;
    inTick = recording = true;
    ownsVm = app->executionContextHeld(cpu);
    releases = win32::webperf::mc1VmReleases;
    begin = win32::webperf::now();
}

Tick::~Tick() {
    if (!recording) return;
    record({begin, win32::webperf::now() - begin, 0x4c48d0, tick, -1, -1, -1, 0,
            ownsVm && releases == win32::webperf::mc1VmReleases});
    inTick = false;
    if (state.load(std::memory_order_relaxed) == finishRequested)
        state.store(ready, std::memory_order_release);
}

Scope::Scope(win32::WinApplication* app, x86::CPU& cpu, uint32_t routine, bool callback)
    : app(app), routine(routine) {
    if (!inTick || (callback && !includesCallback(routine))) return;
    ownsVm = app->executionContextHeld(cpu);
    releases = win32::webperf::mc1VmReleases;
    const uint32_t candidate = cpu.eax;
    if (callback && ownsVm && win32::MemMap::containsRange(candidate, 0x710)) {
        car = candidate;
        flags = app->getMemory<x86::reg8>(car + 0x200);
        identity = static_cast<int32_t>(app->getMemory<x86::reg32>(car + 0x1f0));
        const auto field = modeField(routine);
        if (field) before = static_cast<int32_t>(app->getMemory<x86::reg32>(car + field));
    }
    outer = true;
    begin = win32::webperf::now();
}

Scope::~Scope() {
    if (!outer) return;
    const auto elapsed = win32::webperf::now() - begin;
    int32_t after = -1;
    const auto field = modeField(routine);
    const bool continuous = ownsVm && releases == win32::webperf::mc1VmReleases;
    if (continuous && car && field && win32::MemMap::containsRange(car + field, 4))
        after = static_cast<int32_t>(app->getMemory<x86::reg32>(car + field));
    record({begin, elapsed, routine, currentTick, identity, before, after, flags, continuous});
}

extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_mc1_hp_begin() {
    int prior = idle;
    return state.compare_exchange_strong(prior, armed, std::memory_order_release, std::memory_order_relaxed);
}

extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_mc1_hp_end() {
    int prior = armed;
    return state.compare_exchange_strong(prior, finishRequested, std::memory_order_release, std::memory_order_relaxed);
}

extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_mc1_hp_result() {
    if (state.load(std::memory_order_acquire) != ready) return "{\"ready\":false}";
    static std::string result;
    result = "{\"ready\":true,\"dropped\":" + std::to_string(dropped) + ",\"rows\":[";
    char line[192];
    for (size_t i = 0; i < count; ++i) {
        const auto& row = rows[i];
        const unsigned length = std::snprintf(line, sizeof(line),
            "%s[%.6f,%.6f,%u,%u,%d,%d,%d,%u,%u]", i ? "," : "",
            row.at, row.elapsed, row.routine, row.tick, row.identity,
            row.before, row.after, unsigned(row.flags), unsigned(row.held));
        result.append(line, length);
    }
    result += "]}";
    return result.c_str();
}

}
