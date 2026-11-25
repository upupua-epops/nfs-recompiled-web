#include "mc1_wire_audit.h"
#include <lib/nativewaitaudit.h>
#include <lib/mc2_trace.h>
#include <lib/pauseaudit.h>
#include <SDL3/SDL.h>
#include <algorithm>
#include <lib/webperformance.h>
#include <emscripten/emscripten.h>
#include <array>
#include <atomic>
#include <cstdio>
#include <string>

namespace mc1_wire {
namespace {

// Single native input worker writes the trace. The browser can only read
// after that worker publishes the final complete input operation.
enum State { idle, armed, finishRequested, ready };
struct Row {
    double time;
    uint32_t credit;
    uint32_t kind;
    uint32_t value;
    uint32_t site;
    uint64_t ticket;
};
std::atomic<int> state{idle};
std::atomic<uint32_t> producerFs{0};
std::atomic<win32::nativewaitaudit::CsHook> previousCs{nullptr};
std::array<Row, 65536> rows;
size_t count = 0, dropped = 0;
thread_local bool active = false;

thread_local uint32_t currentCredit = 0;
thread_local uint32_t currentSite = 0;

using namespace win32::mc2trace;
struct ActorRow {
    std::atomic<bool> ready{false};
    Kind kind;
    double time;
    uint64_t thread;
    uint32_t entry;
    double value;
    uint64_t pairedTicket;
};
std::array<ActorRow, 131072> actors;
std::atomic<size_t> actorCount{0};
bool actorStarted = false; // Browser thread only. A new capture requires a new page.
double actorStartedAt = 0, actorEndedAt = 0;
thread_local bool blockedOnCredit = false;
thread_local uint64_t releasedTicket = 0, acquiredTicket = 0;

// This aggregation is only accessed from VM admission or release under
// the existing metadata mutex. Individual spin turns never fill the trace.
struct Turn {
    uint64_t thread;
    uint32_t entry;
    uint32_t count;
    double duration;
};
std::array<Turn, 16> turns;
size_t ownerCount = 0;
bool gapOpen = false;
std::atomic<uint64_t> gapTicket{0};
std::atomic<unsigned> ownerOverflows{0};
constexpr size_t holdBuckets = 6001;
constexpr double holdWidthMs = .005;
using Histogram = std::array<std::atomic<uint32_t>, holdBuckets>;
Histogram holdHistogram{}, waitHistogram{};

void observeDuration(Histogram& histogram, double duration) {
    const auto bin = static_cast<size_t>(std::clamp(duration / holdWidthMs, 0., double(holdBuckets - 1)));
    histogram[bin].fetch_add(1, std::memory_order_relaxed);
}

void admissionWait(double duration) {
    observeDuration(waitHistogram, duration);
}

void appendActor(Kind kind, double time, uint64_t thread, uint32_t entry, double value, uint64_t pairedTicket = 0) {
    const auto index = actorCount.fetch_add(1, std::memory_order_relaxed);
    if (index >= actors.size()) return;
    auto& row = actors[index];
    row.kind = kind;
    row.time = time;
    row.thread = thread;
    row.entry = entry;
    row.value = value;
    row.pairedTicket = pairedTicket;
    row.ready.store(true, std::memory_order_release);
}

void actor(Kind kind, double time, uint64_t thread, uint32_t entry, double value) {
    if (kind == acquired && peerCall) {
        acquiredTicket = static_cast<uint64_t>(value);
    }
    if (kind == acquired && peerCall && gapOpen) {
        for (size_t index = 0; index < ownerCount; ++index) {
            const auto& turn = turns[index];
            appendActor(foreignTurns, time, turn.thread, turn.entry, turn.count, acquiredTicket);
            appendActor(foreignHold, time, turn.thread, turn.entry, turn.duration, acquiredTicket);
        }
        gapOpen = false;
        gapTicket.store(0, std::memory_order_relaxed);
    }
    appendActor(kind, time, thread, entry, value);
}

void ownerHold(double begin, double end, uint64_t thread, uint32_t entry, uint64_t ticket) {
    const double elapsed = end - begin;
    observeDuration(holdHistogram, elapsed);
    if (elapsed >= .1)
        appendActor(longHold, end, thread, entry, elapsed);
    if (peerCall) {
        releasedTicket = ticket;
        ownerCount = 0;
        gapOpen = true;
        gapTicket.store(ticket, std::memory_order_relaxed);
        appendActor(released, end, thread, entry, ticket);
        return;
    }
    if (!gapOpen) return;
    for (size_t index = 0; index < ownerCount; ++index) {
        auto& turn = turns[index];
        if (turn.thread != thread || turn.entry != entry) continue;
        turn.duration += elapsed;
        ++turn.count;
        return;
    }
    if (ownerCount == turns.size()) {
        ownerOverflows.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    turns[ownerCount++] = {thread, entry, 1, elapsed};
}

void record(uint32_t kind, uint32_t value = 0) {
    if (count == rows.size()) {
        ++dropped;
        return;
    }
    const uint64_t ticket = kind == 4 || kind == 9 ? releasedTicket :
                            kind == 5 || kind == 10 ? acquiredTicket : 0;
    rows[count++] = {win32::webperf::now(), currentCredit, kind, value, currentSite, ticket};
}

void cs(win32::WinApplication* app, const x86::CPU& cpu, unsigned stage,
        win32::Mutex** storage, win32::Mutex* object) {
    if (peerCall) record(stage, reinterpret_cast<uintptr_t>(storage));
    if (const auto existing = previousCs.load(std::memory_order_relaxed))
        existing(app, cpu, stage, storage, object);
}

}

InputScope::InputScope(win32::WinApplication* app, x86::CPU& cpu) {
    const auto requested = state.load(std::memory_order_acquire);
    if (active || (requested != armed && requested != finishRequested)) return;
    if (app->getMemory<x86::reg32>(0x7a22e0) != 3 ||
        app->getMemory<x86::reg32>(0x7a22e4) != 1 ||
        app->getMemory<x86::reg32>(0x6fd4f4) != 0 ||
        app->getMemory<x86::reg16>(0x7a22da) == 0) return;
    uint32_t initial = 0;
    const uint32_t fs = cpu.efs;
    if (!fs || (!producerFs.compare_exchange_strong(initial, fs) && initial != fs))
        return;
    if (!app->executionContextHeld(cpu)) return;
    active = enabled = true;
    currentCredit = app->getMemory<x86::reg32>(0x560104);
    record(21);
}

InputScope::~InputScope() {
    if (!enabled) return;
    record(25);
    active = false;
    if (state.load(std::memory_order_relaxed) == finishRequested)
        state.store(ready, std::memory_order_release);
}

PeerScope::PeerScope(uint32_t peer) : enabled(active), peer(peer) {
    if (!enabled) return;
    peerCall = true;
    record(23, peer);
}

PeerScope::~PeerScope() {
    if (!enabled) return;
    record(24, peer);
    peerCall = false;
}

SiteScope::SiteScope(uint32_t site) : previous(currentSite) {
    if (peerCall && !previous) currentSite = site;
}

SiteScope::~SiteScope() {
    currentSite = previous;
}

void work(Work type, uint32_t value) {
    if (!observer.load(std::memory_order_relaxed)) return;
    const Kind events[] = {timerPulse, timerSignal, worldStep, remoteCommand, remoteCredit};
    appendActor(events[static_cast<unsigned>(type)], win32::webperf::now(), SDL_GetCurrentThreadID(),
                win32::pauseaudit::entry(), value, gapTicket.load(std::memory_order_relaxed));
}

void creditGate(bool isBlocked, uint32_t cursor, uint32_t credit) {
    if (!observer.load(std::memory_order_relaxed) || isBlocked == blockedOnCredit) return;
    blockedOnCredit = isBlocked;
    const auto kind = !isBlocked ? creditEligible : (2 * uint64_t(credit) + 1 < cursor ? creditCapped : creditBlocked);
    observe(kind, win32::webperf::now(), SDL_GetCurrentThreadID(),
            win32::pauseaudit::entry(), cursor);
}

extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_mc2_begin() {
    if (actorStarted) return false;
    actorStarted = true;
    actorStartedAt = win32::webperf::now();
    observer.store(actor, std::memory_order_release);
    holdObserver.store(ownerHold, std::memory_order_release);
    waitObserver.store(admissionWait, std::memory_order_release);
    return true;
}

extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_mc2_end() {
    if (!holdObserver.exchange(nullptr, std::memory_order_acq_rel)) return false;
    observer.store(nullptr, std::memory_order_release);
    waitObserver.store(nullptr, std::memory_order_release);
    actorEndedAt = win32::webperf::now();
    return true;
}

extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_mc2_result() {
    if (!actorEndedAt) return "{}";
    const auto count = actorCount.load(std::memory_order_acquire);
    static std::string result;
    char line[160];
    std::snprintf(line, sizeof(line), "{\"start\":%.6f,\"end\":%.6f,\"dropped\":%zu,\"rows\":[",
                  actorStartedAt, actorEndedAt, count > actors.size() ? count - actors.size() : 0);
    result = line;
    bool first = true;
    size_t unfinished = 0;
    for (size_t index = 0; index < std::min(count, actors.size()); ++index) {
        const auto& row = actors[index];
        if (!row.ready.load(std::memory_order_acquire)) {
            ++unfinished;
            continue;
        }
        const int length = std::snprintf(line, sizeof(line), "%s[%.6f,%u,\"%llu\",%u,%.6f,%llu]",
            first ? "" : ",", row.time, unsigned(row.kind),
            static_cast<unsigned long long>(row.thread), row.entry, row.value, static_cast<unsigned long long>(row.pairedTicket));
        result.append(line, length);
        first = false;
    }
    result += "],\"unfinished\":" + std::to_string(unfinished) + "}";
    result.pop_back();
    result += ",\"ownerOverflows\":" + std::to_string(ownerOverflows.load()) +
              ",\"holdBinMs\":0.005,\"holdHistogram\":[";
    const auto appendHistogram = [&](const Histogram& histogram) {
        for (size_t bin = 0; bin < histogram.size(); ++bin) {
            if (bin) result += ',';
            result += std::to_string(histogram[bin].load(std::memory_order_relaxed));
        }
    };
    appendHistogram(holdHistogram);
    result += "],\"waitHistogram\":[";
    appendHistogram(waitHistogram);
    result += "]}";
    return result.c_str();
}

void credit(uint32_t cursor) {
    if (active) {
        currentCredit = cursor;
        record(22);
    }
}

extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_mc1_wire_begin() {
    if (state.load(std::memory_order_acquire) != idle) return false;
    auto expected = win32::nativewaitaudit::csHook.load(std::memory_order_acquire);
    if (expected == cs) return false;
    previousCs.store(expected, std::memory_order_relaxed);
    if (!win32::nativewaitaudit::csHook.compare_exchange_strong(expected, cs))
        return false;
    state.store(armed, std::memory_order_release);
    return true;
}

extern "C" EMSCRIPTEN_KEEPALIVE bool nfs_mc1_wire_end() {
    int prior = armed;
    return state.compare_exchange_strong(prior, finishRequested, std::memory_order_release, std::memory_order_relaxed);
}

extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_mc1_wire_result() {
    if (state.load(std::memory_order_acquire) != ready) return "{\"ready\":false}";
    win32::nativewaitaudit::CsHook expected = cs;
    win32::nativewaitaudit::csHook.compare_exchange_strong(expected, previousCs.load());
    static std::string result;
    result = "{\"ready\":true,\"dropped\":" + std::to_string(dropped) +
             ",\"fs\":" + std::to_string(producerFs.load()) + ",\"rows\":[";
    char line[96];
    for (size_t i = 0; i < count; ++i) {
        const auto& row = rows[i];
        const unsigned length = std::snprintf(line, sizeof(line), "%s[%.6f,%u,%u,%u,%u,%llu]",
                                             i ? "," : "", row.time, row.credit, row.kind, row.value, row.site, static_cast<unsigned long long>(row.ticket));
        result.append(line, length);
    }
    result += "]}";
    return result.c_str();
}

}
