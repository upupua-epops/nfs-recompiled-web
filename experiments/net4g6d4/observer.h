#pragma once
#include <lib/thread.h>
#include <lib/winapp.h>
#include <SDL3/SDL.h>
#include <cstdio>

namespace net4g6d4 {

// One record per anchored PC, while the translated caller already owns the VM.
inline unsigned sequence = 0;
template<uint32_t PC> void observe(win32::WinApplication* app, const x86::CPU& cpu,
                                   const char* event) {
    NFS2_ASSERT(app->executionContextHeld(cpu));
    static bool recorded = false; // one VM per process, access serialized by it
    if (recorded) return;
    recorded = true;
    const auto value = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    win32::Mutex::AdmissionSnapshot vm{};
    auto* const context = static_cast<win32::Mutex*>(app->getMemory<win32::Mutex*>(cpu.efs + 8));
    const bool sampled = context->tryAdmissionSnapshot(vm);
    const uint32_t binding = PC == 0x431a20 ? value(0x9ef96c) : 0;
    std::fprintf(stderr,
        "NET4G6D4 {\"seq\":%u,\"ticksNs\":%llu,\"event\":\"%s\",\"pc\":%u,"
        "\"machine\":%d,\"host\":%u,\"fs\":%u,\"thread\":%llu,\"vmSampled\":%s,"
        "\"vmOwner\":%llu,\"vmEntry\":%u,\"vmDepth\":%u,\"vmWaiting\":%u,"
        "\"eax\":%u,\"edx\":%u,\"inputCS\":%u,\"tcpCS\":%u,\"videoTarget\":%u,"
        "\"timer\":%u,\"eventHandle\":%u,\"players\":%u,\"world\":%u,"
        "\"produced\":%u,\"consumed\":%u,\"pending\":%u,\"target\":%u}\n",
        ++sequence, static_cast<unsigned long long>(SDL_GetTicksNS()), event, PC,
        int(app->getMemory<int16_t>(0x7a2278)), unsigned(app->getMemory<uint16_t>(0x7a22da)),
        uint32_t(cpu.efs), static_cast<unsigned long long>(SDL_GetCurrentThreadID()),
        sampled ? "true" : "false", static_cast<unsigned long long>(vm.ownerHost),
        vm.ownerEntry, vm.depth, vm.waiting, uint32_t(cpu.eax), uint32_t(cpu.edx),
        value(0x7d36d8), value(0x564480), binding, value(0x5537a4), value(0x5efdf0),
        value(0x6fd514), value(0x7d3684), value(0x7d5718), value(0x7d5714),
        value(0x7d36c0), value(0x7d36c8));
}

}
