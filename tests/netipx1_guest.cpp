// Calls the real IPX stdcall imports with transport fixtures, without an EA session.
#undef NDEBUG
#include "../experiments/netipx1/guest.h"
#include <lib/mutex.h>
#include <emscripten/threading.h>
#include <winapi/kernel32.h>
#include <winapi/wrapper.h>
#include <array>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <thread>
#include <future>
extern "C" uint8_t* nfs_ipx_buffer();
extern "C" void nfs_ipx_input(unsigned);
extern "C" void nfs_ipx_offline();
extern "C" unsigned nfs_ipx_pop();
extern "C" uint8_t* nfs_ipx_output_buffer();

namespace {
using namespace win32;
SDL_Semaphore* discoveryQueued = nullptr;
class App : public WinApplication {
public:
    App() : WinApplication("netipx1-fixture", 0x400000, {{nullptr,0x400000,0x500000}}) {}
};
void missing(WinApplication*, x86::CPU&) { assert(false); }
void input(std::initializer_list<uint8_t> bytes) {
    std::copy(bytes.begin(), bytes.end(), nfs_ipx_buffer());
    nfs_ipx_input(bytes.size());
}
void checkDiscoveryWait(WinApplication* app, x86::CPU& cpu) {
    const auto initial = cpu;
    app->getMemory<uint32_t>(0x55e71c)=1;
    app->getMemory<uint32_t>(0x79c1a4)=100;
    cpu.eax=1;
    cpu.ecx=101;
    cpu.edx=0;

    Mutex* vm=app->getMemory<Mutex*>(cpu.efs+8);
    std::atomic<bool> admitted{false};
    std::thread contender([&] {
        vm->lock();
        admitted.store(true);
        vm->unlock();
    });
    assert(SDL_WaitSemaphoreTimeout(discoveryQueued,10000));
    netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772d);
    assert(!admitted.load());
    {
        netipx1::DiscoveryWaitScope scope(app,cpu,netipx1::IpxWaitPurpose::PeerSetup);
        cpu.esp -= 12;
        netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772d);
        assert(!admitted.load() && app->executionContextHeld(cpu));
        cpu.esp += 12;
    }
    {
        netipx1::DiscoveryWaitScope scope(app,cpu,netipx1::IpxWaitPurpose::Connect);
        cpu.esp -= 12;
        netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772d);
        assert(!admitted.load());
        cpu.esp += 12;
    }
    {
        netipx1::DiscoveryWaitScope scope(app,cpu);
        cpu.esp -= 12;
        const auto pending = cpu;
        netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772c);
        assert(!admitted.load());
        cpu.esp -= 4;
        netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772d);
        assert(!admitted.load());
        cpu=pending;
        cpu.edx=1;
        netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772d);
        assert(!admitted.load());
        cpu=pending;
        cpu.ecx=100;
        netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772d);
        assert(!admitted.load());
        cpu=pending;
        app->getMemory<uint32_t>(0x55e71c)=2;
        netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772d);
        assert(!admitted.load());
        app->getMemory<uint32_t>(0x55e71c)=1;
        app->lockContext(cpu);
        netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772d);
        assert(!admitted.load());
        app->unlockContext(cpu);
        netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772d);
        assert(admitted.load() && app->executionContextHeld(cpu));
        assert(cpu.esp==pending.esp && cpu.ecx==pending.ecx && cpu.edx==pending.edx && cpu.efs==pending.efs);
        assert(app->getMemory<uint32_t>(0x79c1a4)==100);
    }
    contender.join();
    cpu=initial;
    std::puts("NET-IPX-2 SAP WAIT PASS: scoped pending tick, FIFO handoff, and native state preservation");
}
void checkClientJoinWait(WinApplication* app, x86::CPU& cpu) {
    const auto initial = cpu;
    const uint32_t savedStack = app->getMemory<uint32_t>(cpu.esp);
    app->getMemory<uint32_t>(0x55e71c)=1;
    app->getMemory<uint32_t>(0x79c1a4)=200;
    app->getMemory<uint32_t>(0x566ddc)=13;
    app->getMemory<uint32_t>(cpu.esp)=0x88;
    cpu.eax=0x7a0390;
    cpu.ebx=0xea616464;
    const auto caller = cpu;

    Mutex* vm=app->getMemory<Mutex*>(cpu.efs+8);
    std::atomic<bool> admitted{false};
    std::thread contender([&] {
        vm->lock();
        admitted.store(true);
        vm->unlock();
    });
    assert(SDL_WaitSemaphoreTimeout(discoveryQueued,10000));
    auto poll = [&](unsigned stackDelta, unsigned argument) {
        cpu.esp -= stackDelta;
        cpu.eax=argument;
        cpu.ecx=200+argument;
        cpu.edx=0;
        netipx1::DiscoveryWaitScope wait(app,cpu,netipx1::IpxWaitPurpose::Connect);
        cpu.esp -= 12;
        const auto before=cpu;
        netipx1::discoveryWaitCheckpoint(app,cpu,0x4e772d);
        assert(cpu.esp==before.esp && cpu.ecx==before.ecx && cpu.eax==before.eax &&
               cpu.edx==before.edx && cpu.efs==before.efs && app->executionContextHeld(cpu));
        cpu=caller;
    };
    {
        cpu.ebx=0;
        netipx1::ClientJoinScope wrongCall(app,cpu);
        poll(32,13);
        assert(!admitted.load());
    }
    {
        netipx1::ClientJoinScope join(app,cpu);
        poll(28,13);
        assert(!admitted.load());
        poll(32,12);
        assert(!admitted.load());
        poll(32,13);
        assert(admitted.load());
    }
    contender.join();
    assert(app->getMemory<uint32_t>(0x79c1a4)==200);
    app->getMemory<uint32_t>(initial.esp)=savedStack;
    cpu=initial;
    std::puts("NET-IPX-2 CLIENT JOIN WAIT PASS: original caller, nested frame, native interval and FIFO restoration");
}
void checkPeerSetupWait(WinApplication* app, x86::CPU& cpu, uint32_t slot) {
    const auto initial = cpu;
    const uint32_t peer = 0x7a22e8 + 108 * slot;
    // Both records have the native provider fields. Only the scoped record
    // can admit this wait.
    const uint32_t other = 0x7a22e8 + 108 * ((slot + 1) % 7);
    app->getMemory<uint32_t>(0x55e71c) = 1;
    app->getMemory<uint32_t>(0x79c1a4) = 300;
    app->getMemory<uint32_t>(peer + 4) = 0x56ac28;
    app->getMemory<uint32_t>(peer + 0x18) = 0x4f50b0;
    app->getMemory<uint32_t>(other + 4) = 0x56ac28;
    app->getMemory<uint32_t>(other + 0x18) = 0x4f50b0;
    cpu.esi = peer;
    cpu.ebp = 0;
    cpu.eax = 1;
    cpu.ecx = 301;
    cpu.edx = 0;
    const auto caller = cpu;
    Mutex* vm = app->getMemory<Mutex*>(cpu.efs + 8);
    std::atomic<bool> admitted{false};
    std::thread contender([&] {
        vm->lock();
        admitted.store(true);
        vm->unlock();
    });
    assert(SDL_WaitSemaphoreTimeout(discoveryQueued,10000));
    assert(vm->waitingCount() == 1);
    {
        cpu.eax = 2;
        netipx1::DiscoveryWaitScope wait(app, cpu, netipx1::IpxWaitPurpose::PeerSetup);
        cpu.esp -= 12;
        netipx1::discoveryWaitCheckpoint(app, cpu, 0x4e772d);
        assert(!admitted.load());
    }
    cpu = caller;
    {
        netipx1::DiscoveryWaitScope wait(app, cpu, netipx1::IpxWaitPurpose::PeerSetup);
        cpu.esp -= 12;
        cpu.esi = other;
        netipx1::discoveryWaitCheckpoint(app, cpu, 0x4e772d);
        assert(!admitted.load());
        cpu.esi = peer;
        app->getMemory<uint32_t>(peer + 0x18) = 0;
        netipx1::discoveryWaitCheckpoint(app, cpu, 0x4e772d);
        assert(!admitted.load());
        app->getMemory<uint32_t>(peer + 0x18) = 0x4f50b0;
        netipx1::discoveryWaitCheckpoint(app, cpu, 0x4e772d);
        assert(admitted.load() && app->executionContextHeld(cpu));
        assert(cpu.esi == peer && cpu.ebp == 0 && cpu.ecx == 301 && cpu.esp == caller.esp - 12);
    }
    contender.join();
    assert(app->getMemory<uint32_t>(0x79c1a4) == 300);
    cpu = initial;
    std::printf("NET-IPX-4 PEER SETUP WAIT PASS: arena slot=%u, native callback and FIFO restoration\n", slot);
}
void checkLobbyJoinWait(WinApplication* app, x86::CPU& cpu) {
    constexpr uint32_t provider = 0x55e71c, phase = 0x7a22e0;
    constexpr uint32_t ready = 0x7a2296, cancel = 0x7a22dc;
    app->getMemory<uint32_t>(provider) = 1;
    app->getMemory<uint32_t>(phase) = 3;
    app->getMemory<uint16_t>(ready) = 0;
    app->getMemory<uint16_t>(cancel) = 0;
    Mutex* vm = app->getMemory<Mutex*>(cpu.efs + 8);
    std::atomic<bool> admitted{false};
    std::thread contender([&] {
        vm->lock();
        admitted.store(true);
        vm->unlock();
    });
    assert(SDL_WaitSemaphoreTimeout(discoveryQueued,10000));
    app->getMemory<uint32_t>(provider) = 2;
    netipx1::lobbyJoinCheckpoint(app, cpu);
    assert(!admitted.load());
    app->getMemory<uint32_t>(provider) = 1;
    app->getMemory<uint32_t>(phase) = 2;
    netipx1::lobbyJoinCheckpoint(app, cpu);
    assert(!admitted.load());
    app->getMemory<uint32_t>(phase) = 3;
    for (auto address : {ready, cancel}) {
        app->getMemory<uint16_t>(address) = 1;
        netipx1::lobbyJoinCheckpoint(app, cpu);
        assert(!admitted.load());
        app->getMemory<uint16_t>(address) = 0;
    }
    app->lockContext(cpu);
    netipx1::lobbyJoinCheckpoint(app, cpu);
    assert(!admitted.load());
    app->unlockContext(cpu);
    const auto saved = cpu;
    netipx1::lobbyJoinCheckpoint(app, cpu);
    assert(admitted.load() && app->executionContextHeld(cpu));
    assert(cpu.esp == saved.esp && cpu.efs == saved.efs && cpu.eax == saved.eax);
    contender.join();
    assert(app->getMemory<uint16_t>(ready) == 0 && app->getMemory<uint16_t>(cancel) == 0);
    std::puts("NET-IPX-2 LOBBY JOIN WAIT PASS: scoped phase, pending latch and FIFO restoration");
}
void checkStartBarrierWait(WinApplication* app, x86::CPU& cpu, bool host,
                           uint32_t site, uint32_t ticks, uint32_t phase, bool indexed = false,
                           uint32_t machines = 2) {
    const auto initial = cpu;
    constexpr uint32_t arena = 0x7a22e8, peerTable = 0x7a21f0, gateTable = 0x7a22ca, ackTable = 0x7a22ba;
    const uint32_t machine = machines - 1;
    const uint32_t remote = arena + (machine - 1) * 108;
    app->getMemory<uint32_t>(0x55e71c) = 1;
    app->getMemory<uint32_t>(0x7a22e0) = 3;
    app->getMemory<uint16_t>(0x7a2276) = machines;
    app->getMemory<uint16_t>(0x7a2278) = host ? 0 : machine;
    app->getMemory<uint16_t>(0x7a22da) = host ? 1 : 0;
    app->getMemory<uint16_t>(0x7a22dc) = 0;
    for (uint32_t i = 1; i < machines; ++i) {
        const uint32_t record = arena + (i - 1) * 108;
        app->getMemory<uint32_t>(peerTable + 4 * i) = record;
        app->getMemory<uint32_t>(record + 36) = 1;
        app->getMemory<uint16_t>(gateTable + 2 * i) = 0;
        app->getMemory<uint16_t>(ackTable + 2 * i) = 0;
    }
    if (phase == 33) app->getMemory<uint32_t>(0x6fd3b0) = 2;
    const uint32_t pc = host ? 0x4a6ab0 : 0x4a6b87;
    const uint32_t mailbox = host ? ackTable + 2 * machine : 0x7a229c;
    app->getMemory<uint16_t>(mailbox) = 0;
    const bool pause = site == 0x4c56c7;
    const uint32_t basePhase = (site == 0x49bb07 || site == 0x49bb83) ? 15 : 23;
    const uint32_t source = pause ? 90 : (indexed ? phase - basePhase : 0);
    if (pause) {
        app->getMemory<uint32_t>(0x7d36c0) = 1;
        app->getMemory<uint32_t>(0x7d36c8) = source;
        app->getMemory<uint32_t>(0x7d36cc) = source;
        app->getMemory<uint32_t>(0x560108) = 1;
        app->getMemory<uint32_t>(0x7d5714) = source;
    }
    cpu.eax = ticks;
    cpu.edx = phase;
    cpu.ecx = source;
    uint32_t callerAction = 0;
    if (site == 0x4c588d) callerAction = 1;
    if (site == 0x4c58cc) callerAction = 2;
    if (site == 0x4c590c) callerAction = 4;
    if (site == 0x4c594c) callerAction = 3;
    cpu.esi = callerAction ? callerAction : machine;
    const uint32_t slot = cpu.esp - 28;
    const uint32_t saved = app->getMemory<uint32_t>(slot);
    const uint32_t indexSlot = cpu.esp - 12;
    const uint32_t savedIndex = app->getMemory<uint32_t>(indexSlot);
    app->getMemory<uint32_t>(slot) = phase;
    Mutex* vm = app->getMemory<Mutex*>(cpu.efs + 8);
    std::atomic<bool> admitted{false};
    std::thread contender([&] {
        vm->lock();
        admitted.store(true);
        vm->unlock();
    });
    assert(SDL_WaitSemaphoreTimeout(discoveryQueued,10000));
    // The ticket observer signals under the metadata mutex. Wait for its
    // release before exercising the production nonblocking snapshot.
    assert(vm->waitingCount() == 1);
    netipx1::barrierCheckpoint(app, cpu, pc);
    assert(!admitted.load());
    if (phase == 7 || phase == 10 || phase == 11 || phase == 32 || phase == 33) {
        auto rejectTuple = [&](uint32_t caller) {
            netipx1::BarrierScope wrongTuple(app, cpu, caller);
            cpu.esi = machine;
            cpu.ebp = cpu.esp - 24;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
            cpu.ebp = initial.ebp;
            cpu.esi = callerAction ? callerAction : machine;
        };
        rejectTuple(site + 1);
        cpu.eax = ticks + 1;
        rejectTuple(site);
        cpu.eax = ticks;
        cpu.edx = phase + 1;
        rejectTuple(site);
        cpu.edx = phase;
    }
    if (callerAction) {
        cpu.esi = callerAction + 1;
        {
            netipx1::BarrierScope wrongAction(app, cpu, site);
            cpu.esi = machine; // The native poll selects a peer independently of the caller action.
            cpu.ebp = cpu.esp - 24;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
        }
        cpu.ebp = initial.ebp;
        cpu.esi = callerAction;
    }
    {
        netipx1::BarrierScope scope(app, cpu, site);
        netipx1::barrierCheckpoint(app, cpu, pc);
        assert(!admitted.load());
        cpu.ebp = cpu.esp - 24;
        cpu.esi = machine;
        app->getMemory<uint32_t>(indexSlot) = source;
        app->getMemory<uint16_t>(mailbox) = phase;
        netipx1::barrierCheckpoint(app, cpu, pc);
        assert(!admitted.load());
        app->getMemory<uint16_t>(mailbox) = 0;
        for (uint32_t invalidCount : {1u, 9u}) {
            app->getMemory<uint16_t>(0x7a2276) = invalidCount;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
        }
        app->getMemory<uint16_t>(0x7a2276) = machines;
        app->getMemory<uint16_t>(0x7a2278) = machines;
        netipx1::barrierCheckpoint(app, cpu, pc);
        assert(!admitted.load());
        app->getMemory<uint16_t>(0x7a2278) = host ? 0 : machine;
        app->getMemory<uint16_t>(0x7a22da) = host ? 0 : 1;
        netipx1::barrierCheckpoint(app, cpu, pc);
        assert(!admitted.load());
        app->getMemory<uint16_t>(0x7a22da) = host ? 1 : 0;
        if (host) {
            cpu.esi = machines;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
            cpu.esi = machine;
            app->getMemory<uint16_t>(gateTable + 2 * machine) = 1;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
            app->getMemory<uint16_t>(gateTable + 2 * machine) = 0;
            app->getMemory<uint32_t>(remote + 36) = 0;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
            app->getMemory<uint32_t>(remote + 36) = 1;
            if (machine > 1) {
                app->getMemory<uint32_t>(peerTable + 4 * machine) = arena;
                netipx1::barrierCheckpoint(app, cpu, pc);
                assert(!admitted.load());
                app->getMemory<uint32_t>(peerTable + 4 * machine) = remote;
                // An earlier slot cannot block the native poll of the current peer.
                app->getMemory<uint16_t>(gateTable + 2) = 1;
                app->getMemory<uint16_t>(ackTable + 2) = phase;
            }
        }
        if (phase == 33) {
            app->getMemory<uint32_t>(0x6fd3b0) = 1;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
            app->getMemory<uint32_t>(0x6fd3b0) = 2;
        }
        if (indexed) {
            app->getMemory<uint32_t>(indexSlot) = source + 1;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
            app->getMemory<uint32_t>(indexSlot) = source;
        }
        if (pause) {
            app->getMemory<uint32_t>(0x7d5714) = source - 1;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
            app->getMemory<uint32_t>(0x7d5714) = source;
        }
        if (site == 0x4c58af || site == 0x4c5a0c) {
            app->getMemory<uint32_t>(0x56010c) = 1;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
            app->getMemory<uint32_t>(0x56010c) = 0;
        }
        if (site == 0x4c58af) {
            app->getMemory<uint32_t>(0x7d36c4) = 1;
            netipx1::barrierCheckpoint(app, cpu, pc);
            assert(!admitted.load());
            app->getMemory<uint32_t>(0x7d36c4) = 0;
        }
        netipx1::barrierCheckpoint(app, cpu, pc);
        assert(admitted.load() && app->executionContextHeld(cpu));
        assert(cpu.ebp == cpu.esp - 24 && cpu.edx == phase && app->getMemory<uint32_t>(slot) == phase);
    }
    contender.join();
    app->getMemory<uint32_t>(slot) = saved;
    app->getMemory<uint32_t>(indexSlot) = savedIndex;
    cpu = initial;
    std::printf("NET-IPX-4 BARRIER WAIT PASS: machines=%u host=%u phase=%u\n", machines, host, phase);
}
void checkUnscopedCriticalSectionLeave(WinApplication* app, x86::CPU& cpu) {
    const auto initial = cpu;
    constexpr uint32_t storage = 0x800100;
    Mutex section("fixture native critical section");
    Mutex* const original = app->getMemory<Mutex*>(storage);
    app->getMemory<Mutex*>(storage) = &section;
    assert(section.tryLockUncontendedResource());
    assert(!section.tryLockUncontendedResource());
    std::thread busy([&] { assert(!section.tryLockUncontendedResource()); });
    busy.join();
    assert(section.heldByCurrentThread());

    Mutex* const vm = app->getMemory<Mutex*>(cpu.efs + 8);
    assert(!vm->tryLockUncontendedResource());
    std::atomic<bool> admitted{false};
    std::thread contender([&] {
        vm->lock();
        admitted = true;
        vm->unlock();
    });
    assert(SDL_WaitSemaphoreTimeout(discoveryQueued, 10000));
    cpu.esp -= 8;
    app->getMemory<uint32_t>(cpu.esp + 4) = storage;
    app->dynamic_call(0x400a48, cpu);
    assert(admitted && app->executionContextHeld(cpu) && !section.heldByCurrentThread());
    assert(cpu.esp == initial.esp && cpu.eax == initial.eax && cpu.edx == initial.edx);
    contender.join();
    app->getMemory<Mutex*>(storage) = original;
    cpu = initial;
    std::puts("IPX-DRAIN-FALLBACK-PASS: unscoped Leave preserves stdcall, critical section and VM FIFO");
}

void check(WinApplication* app, x86::CPU& cpu) {
    for (unsigned token = 0x400a83; token <= 0x400a9b; ++token) app->registerMethod(token, {"fixture", missing});
    app->registerMethod(0x400ab5, {"fixture metrics", missing});
    app->registerMethod(0x400a14, {"fixture EnterCriticalSection", &Wrapper<decltype(&kernel32::EnterCriticalSection), &kernel32::EnterCriticalSection>::stdcall});
    app->registerMethod(0x400a48, {"fixture LeaveCriticalSection", &Wrapper<decltype(&kernel32::LeaveCriticalSection), &kernel32::LeaveCriticalSection>::stdcall});
    app->registerMethod(0x4f5b10, {"fixture receiver", missing});
    netipx1::install(*app);
    checkUnscopedCriticalSectionLeave(app,cpu);
    checkDiscoveryWait(app,cpu);
    checkClientJoinWait(app,cpu);
    for (uint32_t slot : {0u, 1u, 2u, 6u}) checkPeerSetupWait(app,cpu,slot);
    checkLobbyJoinWait(app,cpu);
    checkStartBarrierWait(app,cpu,true,0x49acb1,60,1);
    checkStartBarrierWait(app,cpu,false,0x49acc0,30,1);
    checkStartBarrierWait(app,cpu,true,0x49bb07,60,15,true);
    checkStartBarrierWait(app,cpu,false,0x49bb83,60,16,true);
    checkStartBarrierWait(app,cpu,true,0x49bc3b,60,23,true);
    checkStartBarrierWait(app,cpu,false,0x49bc5c,60,24,true);
    checkStartBarrierWait(app,cpu,true,0x49acea,30,31);
    checkStartBarrierWait(app,cpu,false,0x49acea,30,31);
    checkStartBarrierWait(app,cpu,true,0x474cae,60,13);
    checkStartBarrierWait(app,cpu,false,0x4c5f05,90,3);
    checkStartBarrierWait(app,cpu,false,0x4c5f9e,30,4);
    checkStartBarrierWait(app,cpu,true,0x4c6429,90,5);
    checkStartBarrierWait(app,cpu,false,0x4c64c8,60,6);
    checkStartBarrierWait(app,cpu,true,0x4c56c7,30,8);
    checkStartBarrierWait(app,cpu,false,0x4c56c7,30,8);
    checkStartBarrierWait(app,cpu,true,0x4c588d,20,9);
    checkStartBarrierWait(app,cpu,true,0x4c58cc,20,10);
    checkStartBarrierWait(app,cpu,true,0x4c590c,20,32);
    checkStartBarrierWait(app,cpu,true,0x4c594c,20,11);
    checkStartBarrierWait(app,cpu,true,0x4c556e,120,7);
    checkStartBarrierWait(app,cpu,false,0x4c556e,120,7);
    checkStartBarrierWait(app,cpu,true,0x44e4f4,40,33);
    checkStartBarrierWait(app,cpu,true,0x4c58af,20,1);
    checkStartBarrierWait(app,cpu,false,0x4c5a0c,20,1);
    for (uint32_t machines : {3u, 4u, 8u}) {
        checkStartBarrierWait(app,cpu,true,0x49acb1,60,1,false,machines);
        checkStartBarrierWait(app,cpu,false,0x49acc0,30,1,false,machines);
        checkStartBarrierWait(app,cpu,true,0x49bb07,60,14+machines,true,machines);
        checkStartBarrierWait(app,cpu,false,0x49bc5c,60,22+machines,true,machines);
        checkStartBarrierWait(app,cpu,true,0x4c56c7,30,8,false,machines);
        checkStartBarrierWait(app,cpu,false,0x4c5a0c,20,1,false,machines);
        checkStartBarrierWait(app,cpu,true,0x4c58cc,20,10,false,machines);
        checkStartBarrierWait(app,cpu,true,0x4c594c,20,11,false,machines);
        checkStartBarrierWait(app,cpu,true,0x4c590c,20,32,false,machines);
        checkStartBarrierWait(app,cpu,true,0x4c556e,120,7,false,machines);
        checkStartBarrierWait(app,cpu,false,0x4c556e,120,7,false,machines);
        checkStartBarrierWait(app,cpu,true,0x44e4f4,40,33,false,machines);
    }
    auto call = [&](unsigned code, std::initializer_list<uint32_t> args) {
        cpu.esp = 0x401000;
        unsigned i = 0;
        for (auto arg : args) app->getMemory<uint32_t>(cpu.esp+4+4*i++) = arg;
        const auto before = cpu;
        app->dynamic_call(code,cpu);
        assert(cpu.esp == before.esp + 4 + 4*args.size());
        assert(cpu.ebx==before.ebx && cpu.ecx==before.ecx && cpu.edx==before.edx &&
               cpu.esi==before.esi && cpu.edi==before.edi && cpu.ebp==before.ebp && cpu.efs==before.efs);
        return uint32_t(cpu.eax);
    };
    constexpr unsigned addr=0x402000, payload=0x402100, received=0x402200, len=0x402300;
    input({2,0,0,0,0,1});
    assert(call(0x400ab5,{63})==1);
    assert(call(0x400a9b,{0x101,0x403000})==0);
    assert(call(0x400a9a,{2,1,6})==0xffffffffu && call(0x400a91,{})==10047);
    auto handle=call(0x400a9a,{6,2,1000});
    assert(handle!=0xffffffffu);
    const std::array<uint8_t,14> any{6,0,0,0,0,0,0,0,0,0,0,0,4,0x52};
    std::memcpy(&app->getMemory<uint8_t>(addr),any.data(),any.size());
    assert(call(0x400a93,{handle,addr,14})==0);
    app->getMemory<uint32_t>(len)=14;
    assert(call(0x400a92,{handle,addr,len})==0);
    assert(app->getMemory<uint32_t>(len)==14 && app->getMemory<uint8_t>(addr+6)==2);
    std::memcpy(&app->getMemory<uint8_t>(payload),"AB",2);
    assert(call(0x400a90,{handle,payload,2,0,addr,14})==2);
    assert(call(0x400a87,{handle,0x4004667f,len})==0 && app->getMemory<uint32_t>(len)==2);
    assert(call(0x400a97,{handle,received,2,2,0,0})==2);
    assert(call(0x400a97,{handle,received,1,0,0,0})==0xffffffffu && call(0x400a91,{})==10040);
    assert(call(0x400a87,{handle,0x4004667f,len})==0 && app->getMemory<uint32_t>(len)==0);

    constexpr unsigned sapAddress=addr+32;
    const std::array<uint8_t,14> allNetworks{6,0,255,255,255,255,255,255,255,255,255,255,4,0x52};
    std::memcpy(&app->getMemory<uint8_t>(sapAddress),allNetworks.data(),allNetworks.size());
    assert(call(0x400a93,{handle,sapAddress,14})==0xffffffffu && call(0x400a91,{})==10049);
    assert(call(0x400a90,{handle,payload,2,0,sapAddress,14})==0xffffffffu && call(0x400a91,{})==10013);
    app->getMemory<uint32_t>(len)=1;
    assert(call(0x400a96,{handle,0xffff,0x20,len,4})==0);
    app->getMemory<uint8_t>(sapAddress+11)=1;
    assert(call(0x400a90,{handle,payload,2,0,sapAddress,14})==0xffffffffu && call(0x400a91,{})==10014);
    app->getMemory<uint8_t>(sapAddress+11)=255;
    app->getMemory<uint8_t>(sapAddress+2)=1;
    assert(call(0x400a90,{handle,payload,2,0,sapAddress,14})==0xffffffffu && call(0x400a91,{})==10014);
    app->getMemory<uint8_t>(sapAddress+2)=255;
    assert(nfs_ipx_pop()==0);
    assert(call(0x400a90,{handle,payload,2,0,sapAddress,14})==2);
    // The pending receive and a proxied drain may overlap during a main-thread
    // mutex wait. Neither staging area may overwrite the other datagram.
    const std::array<uint8_t,13> ingress{2,0,0,0,0,3,0x12,0x34,4,0x52,0,'C','D'};
    std::copy(ingress.begin(), ingress.end(), nfs_ipx_buffer());
    assert(nfs_ipx_pop()==13);
    const std::array<uint8_t,13> emitted{255,255,255,255,255,255,4,0x52,4,0x52,0,'A','B'};
    assert(std::memcmp(nfs_ipx_output_buffer(),emitted.data(),emitted.size())==0 && nfs_ipx_pop()==0);
    nfs_ipx_input(ingress.size());
    app->getMemory<uint32_t>(len)=14;
    assert(call(0x400a97,{handle,received,2,0,addr,len})==2);
    assert(std::memcmp(&app->getMemory<uint8_t>(received),"CD",2)==0);
    assert(app->getMemory<uint8_t>(addr+11)==3 &&
           app->getMemory<uint8_t>(addr+12)==0x12 && app->getMemory<uint8_t>(addr+13)==0x34);

    app->getMemory<uint32_t>(len)=1;
    assert(call(0x400a87,{handle,0x8004667e,len})==0);
    assert(call(0x400a97,{handle,received,12,0,0,0})==0xffffffffu && call(0x400a91,{})==10035);
    app->getMemory<uint32_t>(len)=0;
    assert(call(0x400a96,{handle,1000,0x400f,len,4})==0);
    input({2,0,0,0,0,2,0x12,0x34,4,0x52,1,99});
    assert(call(0x400a97,{handle,received,12,0,0,0})==0xffffffffu && call(0x400a91,{})==10035);
    assert(call(0x400a87,{handle,0x8004667e,len})==0);
    Mutex* vm=app->getMemory<Mutex*>(cpu.efs+8);
    std::promise<void> attempting;
    auto entered=attempting.get_future();
    std::thread io([&] {
        attempting.set_value();
        vm->lock();
        input({2,0,0,0,0,2,0x12,0x34,4,0x52,0,11,22,33});
        vm->unlock();
    });
    entered.get();
    app->getMemory<uint32_t>(len)=14;
    assert(call(0x400a97,{handle,received,8,0,addr,len})==3);
    assert(app->executionContextHeld(cpu));
    io.join();
    assert(app->getMemory<uint8_t>(received+2)==33 && app->getMemory<uint8_t>(addr+11)==2 &&
           app->getMemory<uint8_t>(addr+12)==0x12 && app->getMemory<uint8_t>(addr+13)==0x34);
    assert(call(0x400a90,{handle,payload,1467,0,addr,14})==0xffffffffu && call(0x400a91,{})==10040);
    assert(call(0x400a90,{handle,0xfffffff0,2,0,addr,14})==0xffffffffu && call(0x400a91,{})==10014);
    const auto fs = cpu.efs;
    std::thread closing([&] {
        vm->lock();
        nfs_ipx_offline();
        vm->unlock();
    });
    assert(call(0x400a97,{handle,received,8,0,0,0})==0xffffffffu && call(0x400a91,{})==10050);
    closing.join();
    assert(cpu.efs == fs && app->executionContextHeld(cpu));
    assert(call(0x400a99,{handle})==0);
    assert(call(0x400a98,{})==0);
    std::puts("NET-IPX-1 GUEST PASS: stdcall, datagram, truncation, peek, SAP broadcast, VM wait and transport close");
}
}
int main() {
    assert(SDL_Init(SDL_INIT_EVENTS));
    MAIN_THREAD_EM_ASM({ Module.netIpxDrain = () => {}; });
    {
        discoveryQueued=SDL_CreateSemaphore(0);
        assert(discoveryQueued);
        App app;
        app.enableFairExecutionAdmission(discoveryQueued);
        app.registerMethod(0x4f7fa0, {"IPX fixture",check});
        x86::CPU cpu{};
        app.runThread(cpu,0x4f7fa0);
    }
    SDL_DestroySemaphore(discoveryQueued);
    SDL_Quit();
}
