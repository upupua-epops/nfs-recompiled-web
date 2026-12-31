#include <lib/diagnostic_logging.h>
#include <lib/custom_event_files.h>
#include "../ipx17d_traffic_layout.h"
#include <cmath>
#ifdef NFS_NETIPX18B_ROOM_OPTIONS
#include "../lobby_room_options.h"
#endif
#ifdef SERVER_3A_WORLD_FOOTPRINT
#include "../server-3a/world_footprint.h"
#endif
#include "room_return_state.h"
#if NFS_CONVERSION_ROOM
#include "conversion_grid_vehicle.h"
#if NFS_DIAGNOSTICS
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_conversion_trial_at(unsigned tick, unsigned encoded) {
    return conversion_asset_trial::scheduleRoomFines(tick, encoded);
}
#endif
#endif
#include <nfs3hp.h>
#include <lib/file.h>
#include "headless_observer.h"
#include "headless_bindings.h"
#ifdef SERVER_1B_NATIVE_RACE_INPUT
#include <lib/server_1b_input.h>
#endif
#ifdef SERVER_1B_FRD_SFX
#include <winapi/user32.h>
#include <winapi/wrapper.h>
#include <winapi/winmm.h>
#include <lib/timer.h>
#include <atomic>
#endif
#include "simhts_crt_prefix.h"
#ifdef SERVER_1B_FRD_PROBE
#include "frd_block_observer.h"
#endif
#ifdef SERVER_1B_CPU_TEXTURES
#include "frd_cpu_texture.h"
#endif
#ifdef SERVER_1B_FRD_SFX
#include "../../net1/lobby_audit.h"
#include "session_init_fragments.h"
#include "world_init_observer.h"
#include "frd_logical_window.h"
#endif
#ifdef SERVER_1B_LIVE_IPX
#include "../guest.h"
#if defined(SERVER_IPX17A_ROLE_PROBE) && defined(NFS_NETIPX17B)
#include "lobby_profile_fanout.h"
#include "lobby_roster_delivery.h"
#endif
#include <lib/thread.h>
#include <winapi/gdi32.h>
#include <winapi/dsound.h>
#include <winapi/kernel32.h>
#include <lib/mutex.h>
#include "native_start_fragments.h"
#include "frd_probe_mode.h"
#endif
#ifdef SERVER_IPX17A_ROLE_PROBE
#include "ipx17a_command_clock.h"
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
#include "ipx17d_traffic_probe.h"
#endif
#ifdef NFS_NETIPX17C_TRACE
#include <lib/pauseaudit.h>
#endif
#include "ipx17a_race_roster.h"
#ifdef NFS_NETIPX18A_GRID
#include "../ipx18a_grid.h"
#endif
#include "native_room_settings.h"
#include <algorithm>
#include <deque>
#include <mutex>
#include <vector>
#endif

#ifdef NFS_NETIPX17B_VIEW_WATCH
#include <cstdio>
#include <cstring>
void win32::observeDedicatedViewAccess(const x86::reg8* memory, uint32_t address, const char* file, unsigned line)
{
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
    thread_local uint32_t previous = 0;
    thread_local unsigned observations = 0;
    uint32_t row;
    std::memcpy(&row, memory + 0x6fdbec, sizeof row);
    if (observations++ < 400 || row != previous) {
        const char* basename = std::strrchr(file, '/');
        std::fprintf(stderr, "[traffic-grid-watch] source=%s:%u addr=%x row0=%u previous=%u\n",
                     basename ? basename + 1 : file, line, address, row, previous);
    }
    previous = row;
#else
    // Log the original value at each candidate access before the caller uses it.
    thread_local unsigned observations = 0;
    thread_local uint32_t previous = 0;
    uint32_t width;
    std::memcpy(&width, memory + 0x7cda68, sizeof width);
    if (++observations <= 192 || width != previous) {
        const char* basename = std::strrchr(file, '/');
        std::fprintf(stderr, "[ipx17b-view-watch] source=%s:%u address=%x width=%u previous=%u\n",
                     basename ? basename + 1 : file, line, address, width, previous);
    }
    previous = width;
#endif
}
#endif

namespace {
constexpr uint32_t trackIndex = 0x6fd4ac;
constexpr uint32_t trackPath = 0x7a27b4;
constexpr uint32_t payloadSlot = 0x552e54;
constexpr uint32_t heapTable = 0x9ef5c0;
constexpr uint32_t bytes = 3836;
constexpr uint32_t component = 0x600000;
#ifdef SERVER_1B_FRD_SFX
bool worldInitBlocked = false;
std::atomic<bool> loadingTimerTrace{false};
constexpr uint32_t frontTimerCounter = 0x79c1a4, nativeTimerRate = 0x5643d8;
unsigned setEvents = 0, timerWrites = 0, presentsWaited = 0;
thread_local unsigned dispatchNumber = 0;
thread_local double presentWaitingSince = 0;
SDL_ThreadID loadingThread = 0;
#endif

[[noreturn]] void blocked(win32::WinApplication* app, x86::CPU& cpu, const char* reason)
{
    headless::unavailable(app, cpu, reason);
}

void requireHeadless(win32::WinApplication* app, x86::CPU& cpu)
{
    int windows = 0;
    auto** list = SDL_GetWindows(&windows);
    SDL_free(list);
    const auto videoAudio = SDL_WasInit(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    const auto context = SDL_GL_GetCurrentContext();
    NFS_DIAGNOSTIC(std::printf("[simhts-services] sdlVideoAudio=%u windows=%d glContext=%p\n", videoAudio, windows, context));
    if (videoAudio || windows || context) blocked(app, cpu, "unexpected video or audio service");
}

uint32_t call(win32::WinApplication* app, x86::CPU& cpu, uint32_t entry, bool trace = true)
{
    if (trace) {
        NFS_DIAGNOSTIC(std::printf("[simhts-call] entry=0x%x\n", entry));
        std::fflush(stdout);
    }
    const auto saved = cpu;
    cpu.esp -= 4;
    app->getMemory<uint32_t>(cpu.esp) = component;
    app->dynamic_call(entry, cpu);
    const uint32_t result = cpu.eax;
    if (cpu.terminate || cpu.esp != saved.esp || cpu.efs != saved.efs)
        blocked(app, cpu, "native return, stack or FS contract");
    if (trace) NFS_DIAGNOSTIC(std::printf("[simhts-return] entry=0x%x eax=0x%x\n", entry, result));
    cpu = saved;
    return result;
}

#ifdef SERVER_1B_LIVE_IPX
unsigned liveIpxMode = 0;
bool directNativeLobbyEnabled = false;
bool nativeStartEnabled = false;
#ifdef SERVER_1B_NATIVE_RACE_INPUT
bool nativeVirtualInputEnabled = false;
#endif
std::atomic<bool> lobbyStop{false};
std::atomic<bool> lobbyStart{false};
constexpr unsigned nativeCpuThrashMode = 5;
constexpr const char* nativeCpuThrashLibrary = "server_1b_cpu_thrash.dll";

void observeNativeStartup(win32::WinApplication* app, x86::CPU& cpu)
{
    int windows = 0;
    SDL_free(SDL_GetWindows(&windows));
    const char* video = SDL_GetCurrentVideoDriver();
    const auto gl = SDL_GL_GetCurrentContext();
    const char* audio = SDL_GetCurrentAudioDriver();
    const bool dummyAudio = liveIpxMode == nativeCpuThrashMode;
    NFS_DIAGNOSTIC(std::printf("[native-lobby-services] video=%s windows=%d glContext=%p audio=%s\n",
                video ? video : "none", windows, gl, audio ? audio : "none"));
    if (windows || gl || (video && std::strcmp(video, "dummy")) ||
        (dummyAudio ? !audio || std::strcmp(audio, "dummy") : audio != nullptr))
        blocked(app, cpu, "unexpected physical display, graphics context or audio driver at native entry");
}

void retireNativeFrontend(win32::WinApplication* app, x86::CPU& cpu, uint32_t hwnd, uint32_t module);

void stopAtNativeThrashExport(win32::WinApplication* app, x86::CPU& cpu, const char* reason)
{
    const auto hwnd = uint32_t(app->getMemory<uint32_t>(frdprobe::logical::gameWindow));
    const auto module = uint32_t(app->getMemory<uint32_t>(0x564a6c));
    NFS_DIAGNOSTIC(std::printf("[cpu-thrash-native-boundary] ip=0x%x contract=%s hwnd=0x%x module=0x%x\n",
                uint32_t(cpu.ip), reason, hwnd, module));
#ifdef SERVER_2A_AUTHORITY
    const uint32_t page = app->getMemory<uint32_t>(0x559230);
    const uint32_t name = win32::MemMap::containsRange(page, 0x18)
        ? uint32_t(app->getMemory<uint32_t>(page+0x14)) : 0;
    char menu[17]{};
    if (win32::MemMap::containsRange(name, sizeof(menu)-1))
        for (unsigned i = 0; i < sizeof(menu)-1 && (i == 0 || menu[i-1]); ++i)
            menu[i] = app->getMemory<char>(name+i);
    NFS_DIAGNOSTIC(std::printf("[server-2a-boundary] page=%x menu=%s frontend=%d tick=%u\n", page, menu,
                int(frdprobe::renderingOriginalFrontend),
                uint32_t(app->getMemory<uint32_t>(0x7d3684))));
#endif
    if (!frdprobe::logical::lookup(app, hwnd) || !app->getResource(module))
        blocked(app, cpu, "native THRASH boundary lacks a live HWND or module");
    if (frdprobe::liveNativeRace || frdprobe::nativeWorldPixelsOmitted) {
        // The failure frame may own live resources or omit pixels. The
        // diagnostic LFB control below requires a complete CPU image.
        observeNativeStartup(app, cpu);
        blocked(app, cpu, reason);
    }
    // Capture the first EA consumer before any post-stop lifecycle probes.
    if (cpu.ip == app->getMemory<uint32_t>(0x9ef92c) &&
        win32::MemMap::containsRange(cpu.esp, 20) && win32::MemMap::containsRange(0x56502c, 0x70)) {
        const auto word = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
        for (const uint32_t bitmap : {0x56502cu, 0x565064u}) {
            const auto pixels = word(bitmap + 0x20);
            NFS_DIAGNOSTIC(std::printf("[native-lfb-ea-bitmap] bitmap=0x%x tag=0x%x size=%ux%u bpp=%u pitch=%u"
                        " pixels=0x%x stillMapped=%u\n", bitmap, word(bitmap), word(bitmap + 4), word(bitmap + 8),
                        unsigned(app->getMemory<uint8_t>(bitmap + 0x1c)), word(bitmap + 0x28), pixels,
                        unsigned(win32::MemMap::containsRange(pixels, 2))));
        }
        NFS_DIAGNOSTIC(std::printf("[native-clip-boundary] rect=%u,%u,%u,%u\n", word(cpu.esp + 4),
                    word(cpu.esp + 8), word(cpu.esp + 12), word(cpu.esp + 16)));
    }
    retireNativeFrontend(app, cpu, hwnd, module);
    blocked(app, cpu, reason);
}

void retireNativeFrontend(win32::WinApplication* app, x86::CPU& cpu, uint32_t hwnd, uint32_t module)
{
    if (!hwnd || !module || !frdprobe::logical::lookup(app, hwnd) || !app->getResource(module))
        blocked(app, cpu, "native frontend teardown lacks its HWND or module");
    // Match the removal at EA 52466f before the provider or its imports retire.
    constexpr uint32_t idleCallback = 0x5244e0;
    const auto registered = [&] {
        for (uint32_t slot = 0x9ef7e8; slot < 0x9ef8e8; slot += 16)
            if (app->getMemory<uint32_t>(slot) == idleCallback) return true;
        return false;
    };
    const bool wasRegistered = registered();
    if (wasRegistered) {
        cpu.eax = idleCallback;
        call(app, cpu, 0x4e75e0);
    }
    if (registered()) blocked(app, cpu, "native THRASH idle callback remains registered");
    NFS_DIAGNOSTIC(std::printf("[cpu-thrash-native-idle] callback=0x%x wasRegistered=%u active=0\n",
                idleCallback, unsigned(wasRegistered)));
    static_cast<frdprobe::CpuTextureApp*>(app)->verifyAndRetireNativeDisplay(cpu);
    call(app, cpu, 0x4cdaa0);
    call(app, cpu, 0x4f8514);
    if (app->getResource(hwnd) || app->getResource(module) ||
        app->getMemory<uint32_t>(frdprobe::logical::gameWindow) ||
        app->getMemory<uint32_t>(0x564a6c) || app->getMemory<uint32_t>(0x9ef978))
        blocked(app, cpu, "native THRASH probe teardown did not retire HWND, module or import");
    NFS_DIAGNOSTIC(std::printf("[cpu-thrash-native-teardown] hwnd=0x%x module=0x%x retired=1\n", hwnd, module));
    observeNativeStartup(app, cpu);
}

void nativeDesktopCaps(win32::WinApplication* app, x86::CPU& cpu)
{
    using Caps = decltype(&win32::gdi32::GetDeviceCaps);
    win32::Wrapper<Caps, &win32::gdi32::GetDeviceCaps>::stdcall(app, cpu);
    NFS_DIAGNOSTIC(std::printf("[native-lobby-desktop-caps] bpp=%u\n", uint32_t(cpu.eax)));
    if (!cpu.eax) blocked(app, cpu, "SDL dummy display did not provide usable GDI capabilities");
}

std::array<char, 128> nativeImportText(win32::WinApplication* app, uint32_t address)
{
    std::array<char, 128> name{};
    for (size_t i = 0; i + 1 < name.size() && win32::MemMap::containsRange(uint64_t(address) + i, 1); ++i) {
        name[i] = app->getMemory<char>(address + i);
        if (!name[i]) break;
    }
    return name;
}

void observeNativeLibraryLoad(win32::WinApplication* app, x86::CPU& cpu)
{
    const auto name = nativeImportText(app, frdprobe::logical::arg(app, cpu, 0));
    const auto stack = cpu.esp, fs = cpu.efs;
    using LoadLibrary = decltype(&win32::kernel32::LoadLibraryA);
    win32::Wrapper<LoadLibrary, &win32::kernel32::LoadLibraryA>::stdcall(app, cpu);
    NFS_DIAGNOSTIC(std::printf("[native-lobby-load-library] path=%s handle=0x%x\n", name.data(), uint32_t(cpu.eax)));
    if (std::strstr(name.data(), "voodoo2a.dll")) {
        observeNativeStartup(app, cpu);
        if (liveIpxMode == nativeCpuThrashMode) {
            auto* handle = dynamic_cast<win32::LibraryHandle*>(app->getResource(cpu.eax));
            if (!handle || handle->getLibrary() != win32::Library::findLibrary(nativeCpuThrashLibrary) ||
                handle->path() != name.data() || cpu.esp != stack + 8 || cpu.efs != fs)
                blocked(app, cpu, "native CPU THRASH module handle, path or LoadLibraryA ABI");
            NFS_DIAGNOSTIC(std::printf("[cpu-thrash-native-handle] handle=0x%x registry=%s stdcall=4\n",
                        uint32_t(cpu.eax), nativeCpuThrashLibrary));
        }
    }
}

void observeNativeGetProc(win32::WinApplication* app, x86::CPU& cpu)
{
    const auto id = frdprobe::logical::arg(app, cpu, 0);
    auto* handle = dynamic_cast<win32::LibraryHandle*>(app->getResource(id));
    auto* library = win32::Library::findLibrary(nativeCpuThrashLibrary);
    const bool cpuModule = handle && handle->getLibrary() == library;
    const auto name = nativeImportText(app, frdprobe::logical::arg(app, cpu, 1));
    const auto stack = cpu.esp, fs = cpu.efs;
    using GetProc = decltype(&win32::kernel32::GetProcAddress);
    win32::Wrapper<GetProc, &win32::kernel32::GetProcAddress>::stdcall(app, cpu);
    if (cpuModule) {
        const auto symbol = (*library)[name.data()];
        if (!symbol.first || !symbol.second || cpu.eax != symbol.first || cpu.esp != stack + 12 || cpu.efs != fs)
            blocked(app, cpu, "native CPU THRASH export or GetProcAddress ABI");
        NFS_DIAGNOSTIC(std::printf("[cpu-thrash-native-export] handle=0x%x name=%s pc=0x%x\n",
                    id, name.data(), uint32_t(cpu.eax)));
    }
}

void stopBeforeStart(win32::WinApplication* app, x86::CPU& cpu)
{
    observeNativeStartup(app, cpu);
    blocked(app, cpu, "guard before native Start resource exchange");
}

void observeLobby(win32::WinApplication* app)
{
    net1::lobby::Snapshot state;
    if (net1::lobby::capture([&](uint32_t address, void* output, size_t length) {
            if (!win32::MemMap::containsRange(address, length)) return false;
            std::memcpy(output, &app->getMemory<uint8_t>(address), length);
            return true;
        }, state)) {
        NFS_DIAGNOSTIC(std::printf("[live-ipx-lobby] %s\n", net1::lobby::json(state).c_str()));
    }
}

void probeNativeCreate(win32::WinApplication* app, x86::CPU& cpu)
{
    requireHeadless(app, cpu);
    call(app, cpu, 0x4f1c70);
    cpu.eax = 128;
    call(app, cpu, 0x48eff0);

    cpu.eax = 1;
    const auto available = call(app, cpu, 0x49e360);
    NFS_DIAGNOSTIC(std::printf("[live-ipx-provider] available=%u\n", available));
    if (!available) {
        call(app, cpu, 0x48ef50);
        blocked(app, cpu, "EA IPX provider registration failed");
    }
    // 0x43f851..0x43f85b resolves the original IPX Create name then
    // calls the original Create helper with EDX=1.
    cpu.edx = 1;
    cpu.eax = call(app, cpu, 0x444c10);
    if (liveIpxMode == 2) {
        // Same input field edited and returned by the original name dialog.
        // The native Create routine derives the session records from it.
        constexpr char name[] = "Player1";
        if (!win32::MemMap::containsRange(cpu.eax, sizeof(name)))
            blocked(app, cpu, "unmapped name input");
        std::memcpy(&app->getMemory<char>(cpu.eax), name, sizeof(name));
    }
    const auto created = call(app, cpu, 0x49e5f0);
    NFS_DIAGNOSTIC(std::printf("[live-ipx-create] result=%u session=%u host=%u machines=%u topology=%u\n",
                created, uint32_t(app->getMemory<uint32_t>(0x7a22e0)),
                uint16_t(app->getMemory<uint16_t>(0x7a22da)),
                uint16_t(app->getMemory<uint16_t>(0x7a2276)),
                uint32_t(app->getMemory<uint32_t>(0x7a22e4))));
    if (created) {
        observeLobby(app);
        if (liveIpxMode == 2) {
            // 0x49a52b calls this original lobby pump. Release only the
            // harness's outer admission between polls of the native timer.
            const double deadline = emscripten_get_now() + 110000;
            uint32_t lastTick = 0, lastMachines = 1;
            while (!lobbyStop.load() && emscripten_get_now() < deadline) {
                const uint32_t tick = app->getMemory<uint32_t>(frontTimerCounter);
                if (tick != lastTick) {
                    const auto saved = cpu;
                    cpu.esp -= 4;
                    app->getMemory<uint32_t>(cpu.esp) = component;
                    app->dynamic_call(0x49eae0, cpu);
                    if (cpu.terminate || cpu.esp != saved.esp || cpu.efs != saved.efs)
                        blocked(app, cpu, "native lobby pump return, stack or FS contract");
                    cpu = saved;
                    lastTick = tick;
                    const uint16_t machines = app->getMemory<uint16_t>(0x7a2276);
                    if (machines != lastMachines) {
                        observeLobby(app);
                        lastMachines = machines;
                    }
                }
                app->unlockContext(cpu);
                win32::Thread::sleep(0);
                app->lockContext(cpu);
            }
            observeLobby(app);
        }
        call(app, cpu, 0x4a65e0);
    }
    call(app, cpu, 0x48ef50);
    requireHeadless(app, cpu);
    if (!created) blocked(app, cpu, "EA Create rejected IPX session");
    NFS_DIAGNOSTIC(std::puts("[live-ipx-probe-end] native session closed"));
}

#ifdef SERVER_IPX17A_ROLE_PROBE
thread_local bool dedicatedRoomClosing = false;

void exitDedicatedFrontend(win32::WinApplication* app, x86::CPU& cpu)
{
    if (app->getMemory<uint32_t>(0x7a22e0) != 0 || app->getMemory<uint32_t>(0x7a01e0) != 0)
        blocked(app, cpu, "native Close left the dedicated room active");
    retireNativeFrontend(app, cpu, app->getMemory<uint32_t>(frdprobe::logical::gameWindow),
                         app->getMemory<uint32_t>(0x564a6c));
    NFS_DIAGNOSTIC(std::puts("[ipx17a-room] closed nativeSession=0 nativeConnections=0"));
    dedicatedRoomClosing = true;
    win32::kernel32::ExitProcess(app, cpu, 0);
    NFS_DIAGNOSTIC(std::puts("[ipx17a-room-exit] request-returned"));
}
bool creatorControl = false;
bool creatorRestartEnabled = false;
int testTrafficOption = -1;
std::optional<std::array<uint8_t, 6>> requestedRoomOwner;
std::array<char, 12> requestedRoomName;
bool creatorAlternateTrack = false;
bool creatorHotPursuit = false;
#if defined(NFS_NETIPX18B_ROOM_OPTIONS) && defined(NFS_NETIPX17D_TRAFFIC_STORAGE)
bool lobbyTrafficEnabled = false;
#endif

struct RoomRequest {
    std::array<uint8_t, 6> node;
    unsigned op, serial, value;
    double receivedAt;
};
std::mutex roomRequestsLock;
std::deque<RoomRequest> roomRequests;
bool creatorEndDispatched = false;
bool voiceResultsProbeRequested = false;
bool voiceLobbyMayResume = false;
#if NFS_CONVERSION_ROOM
bool conversionResultsAwaitingCreator = false;
#endif
constexpr unsigned returnToLobbyOp = 10;

void replyRoomRequest(const RoomRequest& request, unsigned status)
{
    const auto& n = request.node;
    MAIN_THREAD_ASYNC_EM_ASM({ Module['replyDedicatedRoom']($0, $1, $2, $3, $4, $5, $6, $7, $8); },
        request.op, request.serial, status, n[0], n[1], n[2], n[3], n[4], n[5]);
    if (request.op != 1 && request.op != 40)
        NFS_DIAGNOSTIC(std::printf("[ipx17a-room-control] node=%02x%02x%02x%02x%02x%02x op=%u id=%u requested=%u result=%u\n",
                    unsigned(n[0]), unsigned(n[1]), unsigned(n[2]), unsigned(n[3]), unsigned(n[4]), unsigned(n[5]),
                    request.op, request.serial, request.value, status));
}

#ifdef NFS_NETIPX18B_ROOM_OPTIONS
std::optional<std::array<uint32_t, 2>> nativeTrackVariantsBeforeAddon;

void restoreNativeTrackVariants(win32::WinApplication* app)
{
    if (!nativeTrackVariantsBeforeAddon) return;
    for (unsigned i = 0; i < netipx1::lobby_options::trackVariantAddresses.size(); ++i)
        app->getMemory<uint32_t>(netipx1::lobby_options::trackVariantAddresses[i]) =
            (*nativeTrackVariantsBeforeAddon)[i];
    nativeTrackVariantsBeforeAddon.reset();
}

bool applyRoomOption(win32::WinApplication* app, x86::CPU& cpu, unsigned op, unsigned value,
                     unsigned mode)
{
    using namespace netipx1::lobby_options;
    if (!permitted(op, value, mode)) return false;
    if (op == classOp) {
        app->getMemory<uint32_t>(classAddress) = value;
    } else if (op == opponentOp) {
        if (value >= 4) {
            const auto saved = cpu;
            const unsigned catalogCount = call(app, cpu, 0x438bd0, false);
            cpu = saved;
            if (value - 4 >= catalogCount) return false;
        }
        app->getMemory<uint32_t>(opponentAddress) = value;
    } else if (trackVariant(op)) {
        const auto bit = op - reverseTrackOp;
        const bool supported = MAIN_THREAD_EM_ASM_INT({
            return +Boolean(Module.canSetCustomRoomTrackVariant?.($0, $1));
        }, bit, value);
        if (!supported) return false;
        if (!nativeTrackVariantsBeforeAddon)
            nativeTrackVariantsBeforeAddon = std::array<uint32_t, 2>{
                app->getMemory<uint32_t>(trackVariantAddresses[0]),
                app->getMemory<uint32_t>(trackVariantAddresses[1])};
        app->getMemory<uint32_t>(trackVariantAddresses[bit]) = value;
    } else {
        app->getMemory<uint32_t>(assists[op - firstAssistOp]) = value;
    }
    return true;
}

void publishRoomAssists(win32::WinApplication* app, const RoomRequest& request)
{
    using namespace netipx1::lobby_options;
    unsigned mask = 0;
    for (unsigned i = 0; i < assists.size(); ++i)
        if (app->getMemory<uint32_t>(assists[i])) mask |= 1u << i;
    RoomRequest snapshot = request;
    snapshot.op = assistStateOp;
    replyRoomRequest(snapshot, mask);
}
#endif

#ifdef NFS_NETIPX18A_GRID
std::optional<bool> lobbyPlayerIsInterceptor(win32::WinApplication* app, x86::CPU& cpu,
                                             unsigned machine, bool report, uint32_t* selectedModel = nullptr)
{
    for (unsigned slot = 0; slot < ipx17a::lobbyPlayerRows(app); ++slot) {
        const auto slotAddress = ipx17a::slotMapAddress(app) + 2 * slot;
        if (app->getMemory<uint16_t>(slotAddress) != machine) continue;
        const uint32_t row = ipx16b::readyRows + ipx16b::readyRowSize * slot;
        if (!win32::MemMap::containsRange(row, ipx16b::readyRowSize) ||
            app->getMemory<uint8_t>(row) != 3 || app->getMemory<uint32_t>(row + 4) != slot)
            return std::nullopt;
        // EA builds the race model from the 16-byte catalog key at 49ad66.
        // The earlier car ordinal is a separate selector field.
        const auto saved = cpu;
        cpu.eax = row + 0x19;
        const uint32_t model = call(app, cpu, 0x439990, false);
        uint32_t descriptor = 0;
        const uint32_t catalogCount = call(app, cpu, 0x438bd0, false);
        if (model < catalogCount) {
            cpu.eax = model;
            descriptor = call(app, cpu, 0x439a50, false);
        }
        cpu = saved;
        // 4396b0 reads this catalog flag. Check the descriptor range first.
        if (!descriptor || !win32::MemMap::containsRange(descriptor, 0x384))
            return std::nullopt;
        const bool interceptor = (app->getMemory<uint32_t>(descriptor + 0x380) & 0x10) != 0;
        if (selectedModel) *selectedModel = model;
        if (report)
            NFS_DIAGNOSTIC(std::printf("[ipx18a-interceptor] machine=%u slot=%u model=%u police=%d\n",
                        machine, slot, model, int(interceptor)));
        return interceptor;
    }
    return std::nullopt;
}

#if NFS_CONVERSION_ROOM
template<uint32_t Address>
void conversionNative(win32::WinApplication* app, x86::CPU& cpu) {
    // Same pinned, registered routines used at the translated grid and
    // resource hooks. Supply the return slot for this dynamic call.
    app->getMemory<uint32_t>(cpu.esp) = component;
    app->dynamic_call(Address, cpu);
}
#endif

#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
bool canStartExpandedPursuit(win32::WinApplication* app, x86::CPU& cpu, bool report)
{
    const auto roster = ipx17a::raceRoster(app, cpu);
    const auto traffic = ipx17d::configuredTrafficPool.load(std::memory_order_relaxed);
    if (!roster.players || (traffic && app->getMemory<uint32_t>(0x6fd4e8) != 0) ||
        !win32::MemMap::containsRange(ipx17d::arenaBase, ipx17d::arenaSize))
        return false;

    unsigned interceptors = 0;
    for (unsigned row = 0; row < roster.players; ++row) {
        const auto role = lobbyPlayerIsInterceptor(app, cpu, roster.machineByRow[row], report);
        if (!role)
            return false;
        interceptors += *role;
    }
    const auto plan = netipx1::hot_pursuit::population(roster.players - interceptors, interceptors, traffic);
    if (report && plan) {
        NFS_DIAGNOSTIC(std::printf("[pursuit-start] runners=%u interceptors=%u aiRunners=%u aiPolice=%u total=%u traffic=%u\n",
                    plan->runners, plan->interceptors, plan->aiRunners, plan->aiPolice, plan->vehicles() + traffic,
                    traffic));
    }
    return plan.has_value();
}
#endif
#endif

bool supportedStartRoster(win32::WinApplication* app, const x86::CPU& cpu, bool preparingConversion = false)
{
    if (!ipx16b::dedicatedLobbyCapacity(app)) return true;
#if defined(NFS_NETIPX17B) && defined(NFS_NETIPX18B_ROOM_OPTIONS) && defined(NFS_NETIPX17D_TRAFFIC_STORAGE)
    if (lobbyTrafficEnabled) {
#ifdef NFS_NETIPX_TOUCH_ROOM_AI
        if (app->getMemory<uint32_t>(0x6fd3b8) == 0)
            return ipx17a::namedDedicatedRaceRoster(app, cpu);
#endif
        return ipx17a::namedDedicatedRaceRoster(app, cpu, preparingConversion);
    }
#endif
    return ipx17a::fullDedicatedRaceRoster(app, cpu);
}

struct VoicePeer {
    uint32_t high = 0;
    uint16_t low = 0;
    unsigned role = 0;
};

using VoiceRoster = std::array<VoicePeer, ipx16b::playerCapacity>;
VoiceRoster startVoiceRoster;
std::array<unsigned, ipx16b::playerCapacity> voiceOrdinalByMachine{};
std::array<unsigned, ipx16b::playerCapacity> publishedVoiceRoles{};
#ifdef SERVER_IPX17A_ROLE_PROBE
ipx17a::RaceRoster eventResultRoster;
bool eventResultObserved = false;
bool eventSeriesReturn = false;
#if NFS_DIAGNOSTICS
unsigned eventReturnTraceBudget = 0;
#endif
#endif
int eventResultRow = -1;
unsigned pendingVoiceCount = 0;
unsigned pendingVoiceKind = 0;
unsigned voiceRaceCount = 0;
bool voiceRace = false;
bool voiceConversion = false;
bool voiceLobbyAnnounced = false;
double nextVoicePresence = 0;

VoicePeer voicePeer(const std::array<uint8_t, 6>& node, unsigned role = 0) {
    return {uint32_t(node[0]) << 24 | uint32_t(node[1]) << 16 |
                uint32_t(node[2]) << 8 | uint32_t(node[3]),
            uint16_t(uint16_t(node[4]) << 8 | node[5]), role};
}

void emitVoiceRoster(unsigned phase, unsigned kind, const VoiceRoster& rows, unsigned count) {
    static unsigned nextBatch = 0;
    const unsigned batch = ++nextBatch;
    // Capture copied scalars under the VM. JS publishes outside this call and
    // sends a single complete roster, never a pointer into guest memory.
    MAIN_THREAD_ASYNC_EM_ASM({ Module['beginNativeVoice']?.($0, $1, $2, $3); },
                            batch, phase, kind, count);
    for (unsigned i = 0; i < count; ++i) {
        const auto& row = rows[i];
        MAIN_THREAD_ASYNC_EM_ASM({ Module['appendNativeVoice']?.($0, $1, $2, $3); },
                                batch, row.high, row.low, row.role);
    }
}

#ifdef NFS_NETIPX18A_GRID
void captureVoiceStart(win32::WinApplication* app, x86::CPU& cpu, unsigned mode,
                       const std::array<std::array<uint8_t, 6>, ipx16b::playerCapacity>& live,
                       unsigned count, unsigned conversionOfficer)
{
    pendingVoiceCount = 0;
#ifdef SERVER_IPX17A_ROLE_PROBE
    eventResultRoster = {};
    eventResultObserved = false;
    eventSeriesReturn = false;
#endif
    unsigned minHumans = 2;
#ifdef NFS_NETIPX_TOUCH_ROOM_AI
    if (mode == 0) minHumans = 1;
#endif
    if (!requestedRoomOwner || count < minHumans || count > startVoiceRoster.size() || (mode != 0 && mode != 3))
        return;
    const auto roster = ipx17a::raceRoster(app, cpu);
    if (roster.players != count) return;
    for (unsigned row = 0; row < count; ++row) {
        const unsigned machine = roster.machineByRow[row];
        if (machine == 0 || machine > count) return;
        unsigned role = 0;
        if (mode == 3) {
            if (conversionOfficer) {
                role = machine == conversionOfficer ? 2 : 1;
            } else {
                const auto interceptor = lobbyPlayerIsInterceptor(app, cpu, machine, false);
                if (!interceptor) return;
                role = *interceptor ? 2 : 1;
            }
        }
        startVoiceRoster[machine - 1] = voicePeer(live[machine - 1], role);
        voiceOrdinalByMachine[machine - 1] = row;
        publishedVoiceRoles[machine - 1] = role;
    }
#ifdef SERVER_IPX17A_ROLE_PROBE
    eventResultRoster = roster;
#endif
    pendingVoiceCount = count;
    pendingVoiceKind = conversionOfficer ? 2 : unsigned(mode == 3);
}
#endif

void publishLobbyVoice(const win32::WinApplication* app, const x86::CPU& cpu,
                       const std::array<std::array<uint8_t, 6>, ipx16b::playerCapacity>& live,
                       const std::optional<unsigned>& population)
{
    // This call site is the original native lobby poll, after 49a520.
    if (!requestedRoomOwner || !population || voiceLobbyAnnounced) return;
    (void)app;
    (void)cpu;
    VoiceRoster rows{};
    for (unsigned i = 0; i < *population; ++i) rows[i] = voicePeer(live[i]);
    emitVoiceRoster(2, 0, rows, *population);
    voiceLobbyAnnounced = true;
    voiceRace = false;
}

void publishVoiceStart() {
    if (!pendingVoiceCount) return;
    voiceRaceCount = pendingVoiceCount;
    voiceConversion = pendingVoiceKind == 2;
    emitVoiceRoster(1, pendingVoiceKind, startVoiceRoster, voiceRaceCount);
    pendingVoiceCount = 0;
    voiceRace = true;
    voiceLobbyAnnounced = false;
    nextVoicePresence = 0;
}

bool pollCreatorControl(win32::WinApplication* app, x86::CPU& cpu,
                        std::optional<std::array<uint8_t, 6>>& creator, bool& ambiguousFirstJoin,
                        bool& creatorAdmitted, bool rosterDelivered)
{
    // Every request is revalidated against the roster that EA has published on
    // this VM poll. Machine and player indices can be reused after Leave.
    const auto population = ipx17a::publishedLobbyPopulation(app, cpu);
    std::array<std::array<uint8_t, 6>, ipx16b::playerCapacity> live{};
    for (unsigned i = 0; i < population.value_or(0); ++i) {
        const uint32_t record = app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * (i + 1));
        for (unsigned j = 0; j < live[i].size(); ++j)
            live[i][j] = app->getMemory<uint8_t>(record + 0x38 + j);
    }
    publishLobbyVoice(app, cpu, live, population);
    const auto end = live.begin() + population.value_or(0);
    if (creator && std::find(live.begin(), end, *creator) != end) creatorAdmitted = true;
    if (creatorAdmitted && population && *population && creator &&
        std::find(live.begin(), end, *creator) == end && ipx16b::dedicatedLobbyCapacity(app)) {
        const unsigned firstMachine = app->getMemory<uint16_t>(ipx17a::slotMapAddress(app));
        if (firstMachine == 0 || firstMachine > *population)
            blocked(app, cpu, "compact lobby has no first human machine");
        const auto old = voicePeer(*creator);
        creator = live[firstMachine - 1];
        requestedRoomOwner = creator;
        const auto next = voicePeer(*creator);
        NFS_DIAGNOSTIC(std::printf("[lobby-owner-migrated] previous=%08x%04x node=%08x%04x machine=%u row=0\n",
                    old.high, old.low, next.high, next.low, firstMachine));
    }
    if (!creator && !ambiguousFirstJoin && population && *population) {
        if (*population == 1) {
            creator = live[0];
            ipx17a::observePublishedLobbyAddresses(app, *population);
        } else {
            ambiguousFirstJoin = true;
            NFS_DIAGNOSTIC(std::puts("[ipx17a-room-control] first admission order unavailable"));
        }
    }
    std::deque<RoomRequest> pending;
    {
        const std::lock_guard<std::mutex> lock(roomRequestsLock);
        pending.swap(roomRequests);
    }
    bool start = false;
    for (const auto& request : pending) {
        const auto end = live.begin() + population.value_or(0);
        const auto peer = std::find(live.begin(), end, request.node);
        const bool member = peer != end;
        const bool isCreator = member && creator && *creator == request.node;
        const uint32_t mode = app->getMemory<uint32_t>(0x6fd3b8);
#ifdef NFS_NETIPX18B_ROOM_OPTIONS
        if (isCreator && nativeTrackVariantsBeforeAddon && (request.op == 1 || request.op == 4) &&
            !MAIN_THREAD_EM_ASM_INT({ return +Boolean(Module.keepsCustomRoomTrackVariants?.()); }))
            restoreNativeTrackVariants(app);
#endif
        unsigned variants = 0;
        for (unsigned bit = 0; bit < 4; ++bit)
            if (app->getMemory<uint32_t>(0x6fd4c0 + 4 * bit)) variants |= 1u << bit;
        bool trafficRequested = false;
#if defined(NFS_NETIPX18B_ROOM_OPTIONS) && defined(NFS_NETIPX17D_TRAFFIC_STORAGE)
        trafficRequested = lobbyTrafficEnabled && ipx17d::configuredTrafficPool.load(std::memory_order_relaxed) != 0;
#endif
        const int customTrack = isCreator && (request.op == 1 || request.op == 4)
            ? MAIN_THREAD_EM_ASM_INT({ return Module.customRoomTrack?.($0, $1, $2) ?? -1; }, mode, variants, trafficRequested) : -1;
        bool conversionRoom = false;
        unsigned conversionOfficer = 0;
#if NFS_CONVERSION_ROOM
        if (isCreator && (request.op == 1 || request.op == 4))
            conversionRoom = MAIN_THREAD_EM_ASM_INT({ return +Boolean(Module.hasConversionRoomPlan?.()); });
#endif
        const uint32_t track = customTrack >= 0 ? unsigned(customTrack) : uint32_t(app->getMemory<uint32_t>(trackIndex));
        const bool expandedPursuit = creatorHotPursuit && mode == 3 && track == 0 &&
            ipx16b::dedicatedLobbyCapacity(app);
        bool settingsSupported = (mode == 0 && (customTrack >= 0 || track == 0 || (creatorAlternateTrack && track == 1))) ||
            (creatorHotPursuit && mode == 3 && track == 0 && population == 2 && !expandedPursuit);
        unsigned result = member ? 1 : 0;
#ifdef NFS_NETIPX_TOUCH_ROOM_AI
        netipx1::lobby_options::NormalRacePlan normalPlan{};
        const bool normalRoom = lobbyTrafficEnabled && mode == 0 && ipx16b::dedicatedLobbyCapacity(app);
        if (normalRoom) {
            normalPlan = netipx1::lobby_options::normalRacePlan(population.value_or(0),
                app->getMemory<uint32_t>(netipx1::lobby_options::opponentCountOption),
                ipx17d::configuredTrafficPool.load(std::memory_order_relaxed));
        }
        if (lobbyTrafficEnabled && request.op == netipx1::lobby_options::opponentNumberOp) {
            if (isCreator && requestedRoomOwner == request.node && !start && normalRoom && request.value <= 2) {
                app->getMemory<uint32_t>(netipx1::lobby_options::opponentCountOption) = request.value;
                result = 0x80 | request.value;
            } else if (isCreator) result = 6;
            replyRoomRequest(request, result);
            continue;
        }
#endif
#if defined(NFS_NETIPX18B_ROOM_OPTIONS) && defined(NFS_NETIPX17D_TRAFFIC_STORAGE)
        using namespace netipx1::lobby_options;
        if (lobbyTrafficEnabled && request.op == trafficOp) {
            if (isCreator && requestedRoomOwner == request.node && !start) {
                if (request.value < trafficPools.size() && mode <= 3) {
                    const unsigned pool = trafficPools[request.value];
                    ipx17d::configuredTrafficPool.store(pool, std::memory_order_relaxed);
                    ipx17d::storageLive = pool != 0;
                    app->getMemory<uint32_t>(nativeTrafficOff) = pool == 0;
                    result = 0x80 | request.value;
                } else {
                    result = 6;
                }
            }
            replyRoomRequest(request, result);
            continue;
        }
        if (lobbyTrafficEnabled && (request.op == 1 || request.op == 4)) {
            const auto pool = ipx17d::configuredTrafficPool.load(std::memory_order_relaxed);
            app->getMemory<uint32_t>(nativeTrafficOff) = pool == 0;
        }
#endif
        bool ready = rosterDelivered && ipx17a::testStartBoundary && ipx17a::lobbyPeersReady(app) &&
            supportedStartRoster(app, cpu, conversionRoom);
#ifdef NFS_NETIPX_TOUCH_ROOM_AI
        if (normalRoom) ready &= normalPlan.canStart;
#endif
#if defined(NFS_NETIPX18A_GRID) && defined(NFS_NETIPX17D_TRAFFIC_STORAGE)
        if (!start && !conversionRoom && expandedPursuit && ready && isCreator && (request.op == 1 || request.op == 4))
            settingsSupported = canStartExpandedPursuit(app, cpu, request.op == 4);
#if NFS_CONVERSION_ROOM
        if (conversionRoom) {
            const auto roster = ipx17a::raceRoster(app, cpu);
            settingsSupported = mode == 3 && customTrack >= 0 && roster.players >= 2 &&
                roster.players == population.value_or(0);
            conversion_asset_trial::PoliceAssignments entrants{};
            for (unsigned machine = 1; settingsSupported && machine <= roster.players; ++machine)
                settingsSupported = !lobbyPlayerIsInterceptor(app, cpu, machine, request.op == 4,
                    &entrants[machine - 1].civilian).value_or(true);
            if (!start && ready && settingsSupported && request.op == 4) {
                const auto assignments = conversion_asset_trial::drawPolice(*app, cpu, entrants, roster.players,
                    conversionNative<0x438bd0>, conversionNative<0x439a50>,
                    conversionNative<0x42c950>, conversionNative<0x42c2a0>, conversionNative<0x42ca80>);
                if (assignments) {
                    conversionOfficer = MAIN_THREAD_EM_ASM_INT({
                        return Module.acceptConversionGrid?.($0, $1, $2, $3, $4) ?? 0;
                    }, request.serial, live.data(), roster.players, request.node.data(), assignments->data());
                }
                settingsSupported = conversionOfficer > 0 && conversionOfficer <= roster.players;
            }
        }
#endif
#endif
        if (customTrack == -2) settingsSupported = false;
#ifdef NFS_NETIPX18B_ROOM_OPTIONS
        if (requestedRoomOwner && member && request.op == 1 && mode == 0)
            publishRoomAssists(app, request);
        if (requestedRoomOwner && netipx1::lobby_options::writable(request.op)) {
            if (isCreator && !start)
                result = applyRoomOption(app, cpu, request.op, request.value, mode)
                    ? (0x80 | request.value) : 6;
            replyRoomRequest(request, result);
            continue;
        }
#endif
#ifdef NFS_NETIPX18A_GRID
        if (!start && settingsSupported && mode == 3 && !conversionRoom && !expandedPursuit && member &&
            (request.op == 1 || (request.op == 4 && isCreator))) {
            const auto machine = unsigned(peer - live.begin()) + 1;
            const bool report = request.op == 4;
            unsigned interceptorRequired = 0;
            if (!lobbyPlayerIsInterceptor(app, cpu, machine, report).value_or(false)) {
                interceptorRequired = isCreator ? 7 : 9;
            } else if (isCreator && !lobbyPlayerIsInterceptor(app, cpu, 3 - machine, report).value_or(false)) {
                interceptorRequired = 8;
            }
            if (interceptorRequired) {
                replyRoomRequest(request, interceptorRequired);
                continue;
            }
        }
#endif
        if (isCreator && !start) {
#ifdef NFS_NETIPX_TOUCH_ROOM_AI
            if (normalRoom && !normalPlan.valid && (request.op == 1 || request.op == 4)) {
                replyRoomRequest(request, netipx1::lobby_options::invalidRacePopulation);
                continue;
            }
#endif
            switch (request.op) {
            case 1: result = ready && settingsSupported ? 4 : 2; break;
            case 2: {
                if ((request.value != 0 && request.value != 3) || app->getMemory<uint32_t>(0x6fd50c) != 0) {
                    result = 6;
                    break;
                }
                const auto saved = cpu;
                constexpr uint32_t dialogChoice = 0x558b3c;
                const uint32_t previous = app->getMemory<uint32_t>(dialogChoice);
                app->getMemory<uint32_t>(dialogChoice) = request.value == 0 ? 0 : 1;
                cpu.eax = 1; // Accept the native race mode dialog's selected item.
                cpu.edx = 0;
                const auto next = call(app, cpu, 0x452ac0);
                if (cpu.terminate || cpu.esp != saved.esp || cpu.efs != saved.efs)
                    blocked(app, cpu, "native race mode selection ABI");
                cpu = saved;
                app->getMemory<uint32_t>(dialogChoice) = previous;
                if (next != 2 || app->getMemory<uint32_t>(0x6fd3b8) != request.value)
                    blocked(app, cpu, "native race mode selection disagreed");
#ifdef NFS_NETIPX18B_ROOM_OPTIONS
                restoreNativeTrackVariants(app);
#endif
                result = 0x80 | request.value;
                break;
            }
            case 3: {
                if (request.value > 1) { result = 6; break; }
                const auto saved = cpu;
                cpu.eax = request.value;
                commitNativeTrackChoice(app, cpu);
                cpu = saved;
#ifdef NFS_NETIPX18B_ROOM_OPTIONS
                restoreNativeTrackVariants(app);
#endif
                result = 0x80 | request.value;
                break;
            }
            case 4:
                result = !settingsSupported ? 6 : ready ? 5 : 2;
                start = result == 5;
#if NFS_CONVERSION_ROOM
                if (start)
                    ipx17a::conversionPlanAccepted.store(conversionOfficer != 0, std::memory_order_relaxed);
#endif
                if (start)
                    eventResultRow = -1;
                if (start && customTrack >= 0) {
                    const auto saved = cpu;
                    cpu.eax = track;
                    commitNativeTrackChoice(app, cpu);
                    cpu = saved;
                    eventResultRow = MAIN_THREAD_EM_ASM_INT({ return Module.openCustomRoomTrack?.() ?? -1; });
                }
#ifdef NFS_NETIPX_TOUCH_ROOM_AI
                if (start && normalRoom) {
                    // Type 2 carries the original option. EA expands option 2
                    // to eight minus the verified human rows at 0x473cf3.
                    if (!normalPlan.rivals)
                        app->getMemory<uint32_t>(netipx1::lobby_options::opponentCountOption) = 0;
                    NFS_DIAGNOSTIC(std::printf("[touch-room-race-plan] humans=%u rivals=%u traffic=%u opponent=%u\n",
                        population.value_or(0), normalPlan.rivals, ipx17d::configuredTrafficPool.load(std::memory_order_relaxed),
                        uint32_t(app->getMemory<uint32_t>(netipx1::lobby_options::opponentAddress))));
                }
#endif
#ifdef NFS_NETIPX18A_GRID
                if (start) captureVoiceStart(app, cpu, mode, live, population.value_or(0), conversionOfficer);
#endif
                break;
            }
        }
        replyRoomRequest(request, result);
    }
    return start;
}

bool liveRaceMember(win32::WinApplication* app, const x86::CPU& cpu,
                    const std::array<uint8_t, 6>& node)
{
    const auto roster = ipx17a::raceRoster(app, cpu);
    for (unsigned row = 0; row < roster.players; ++row) {
        const unsigned machine = roster.machineByRow[row];
        if (app->getMemory<uint16_t>(ipx16b::gates + 2 * machine) != 0) continue;
        const uint32_t record = app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * machine);
        if (record < ipx16b::peerRecords ||
            (record - ipx16b::peerRecords) % ipx16b::peerRecordSize ||
            (record - ipx16b::peerRecords) / ipx16b::peerRecordSize >= ipx16b::remoteCapacity ||
            !win32::MemMap::containsRange(record, ipx16b::peerRecordSize) ||
            !app->getMemory<uint32_t>(record + 36))
            continue;
        std::array<uint8_t, 6> nativeNode;
        for (unsigned i = 0; i < nativeNode.size(); ++i)
            nativeNode[i] = app->getMemory<uint8_t>(record + 0x38 + i);
        if (nativeNode == node) return true;
    }
    return false;
}

void observeCreatorEndClose(win32::WinApplication* app, const char* stage)
{
    const auto word = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    unsigned disconnectable = 0, nativeMembers = 0;
    for (unsigned row = 0; row < ipx16b::remoteCapacity; ++row) {
        const auto record = ipx16b::peerRecords + ipx16b::peerRecordSize * row;
        if (!win32::MemMap::containsRange(record, ipx16b::peerRecordSize)) break;
        disconnectable += word(record + 16) != 0;
        nativeMembers += word(record + 36) != 0;
    }
    const auto get16 = [&](uint32_t address) { return unsigned(app->getMemory<uint16_t>(address)); };
    NFS_DIAGNOSTIC(std::printf("[ipx17d-room-close] stage=%s session=%u connections=%u machines=%u hostWord=%u"
                " closeEligible=%u members=%u pending=%u providerState=%u topology=%u\n",
                stage, word(0x7a22e0), word(0x7a01e0), get16(0x7a2276), get16(0x7a22da),
                disconnectable, nativeMembers, word(0x7a01ec), word(0x55e860), word(0x7a22e4)));
}

void disconnectCreatorRoomPeers(win32::WinApplication* app, x86::CPU& cpu)
{
    constexpr uint32_t connections = 0x7a01e0;
    const unsigned expected = app->getMemory<uint32_t>(connections);
    const unsigned machines = app->getMemory<uint16_t>(0x7a2276);
    const bool wide = ipx16b::dedicatedLobbyCapacity(app);
    const unsigned capacity = wide ? ipx16b::remoteCapacity : ipx17a::legacySlots - 1;
    const bool legacyRoom = requestedRoomName[0] && ipx16b::lobbyCapacity(app) == ipx16b::legacyMachines;
    if (!requestedRoomOwner || !app->executionContextHeld(cpu) ||
        (!wide && !legacyRoom) || app->getMemory<uint16_t>(0x7a22dau) != 1 ||
        app->getMemory<uint32_t>(0x7a22e0) != 3 || app->getMemory<uint32_t>(0x7a01ec) ||
        machines < 1 || machines > capacity + 1 || expected >= machines ||
        !win32::MemMap::containsRange(ipx16b::peerRecords, capacity * ipx16b::peerRecordSize))
        blocked(app, cpu, "creator End lacks a complete native IPX close state");

    const auto peerRecord = [](unsigned row) { return ipx16b::peerRecords + ipx16b::peerRecordSize * row; };
    const auto attached = [app](uint32_t record) { return app->getMemory<uint32_t>(record + 16) != 0; };
    unsigned attachedPeers = 0;
    for (unsigned row = 0; row < capacity; ++row)
        attachedPeers += attached(peerRecord(row));
    if (attachedPeers != expected)
        blocked(app, cpu, "creator End count does not match native attached peers");

    // The session close normally calls 49ecb0 only after 4f5280 has swept
    // the provider's handles. Run the same per-peer native close while
    // those handles still exist. The shared sweep and provider close follow.
    const auto saved = cpu;
    unsigned remaining = expected;
    for (unsigned row = 0; row < capacity; ++row) {
        const auto record = peerRecord(row);
        if (!attached(record)) continue;
        if (!remaining || app->getMemory<uint32_t>(connections) != remaining)
            blocked(app, cpu, "creator End peer count changed before native disconnect");
        cpu.eax = record;
        call(app, cpu, 0x49ecb0);
        --remaining;
        if (!app->executionContextHeld(cpu) || attached(record) ||
            app->getMemory<uint32_t>(connections) != remaining)
            blocked(app, cpu, "creator End per-peer native disconnect did not retire one connection");
        NFS_DIAGNOSTIC(std::printf("[ipx17d-room-disconnect] row=%u remaining=%u\n", row, remaining));
    }
    if (remaining) blocked(app, cpu, "creator End left native peers attached");
    cpu = saved;
}

// EA's native pause coordinator owns both actions and their barriers.
bool supplyCreatorPauseAction(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!requestedRoomOwner || creatorEndDispatched || ipx17a::hostClock.app != app ||
        !ipx17a::hostClock.goAt || !ipx17a::useHostCommandClock(app, cpu) ||
        app->getMemory<uint32_t>(0x7d36a0) != 1 || app->getMemory<uint32_t>(0x7d369c))
        return false;
    std::deque<RoomRequest> pending;
    {
        const std::lock_guard<std::mutex> lock(roomRequestsLock);
        pending.swap(roomRequests);
    }
    bool restart = false;
    for (const auto& request : pending) {
        const bool asksRestart = creatorRestartEnabled && request.op == 8;
        const bool asksReturn = request.op == returnToLobbyOp;
        if (request.op != 7 && !asksRestart && !asksReturn) {
            replyRoomRequest(request, 6);
            continue;
        }
        const double age = emscripten_get_now() - request.receivedAt;
        const bool creator = request.node == *requestedRoomOwner && liveRaceMember(app, cpu, request.node);
        const auto raceMode = uint32_t(app->getMemory<uint32_t>(0x6fd3b8));
        const bool rosterRequired = asksRestart || asksReturn;
        const bool accept = creator && cpu.eax == 0 && age >= 0 && age <= 5000 &&
            (!rosterRequired || (int32_t(app->getMemory<uint32_t>(0x6fd3a0)) <= 1 &&
                                 netipx1::dedicatedRestartRoster(app, cpu))) &&
            (!asksReturn || (!voiceResultsProbeRequested && voiceRace &&
                (raceMode == 0 || raceMode == 3) && voiceRaceCount >= 2 &&
                voiceRaceCount <= frdprobe::nativeLobbyReturnCapacity &&
                unsigned(app->getMemory<uint16_t>(0x7a2276)) == voiceRaceCount + 1));
        replyRoomRequest(request, accept ? 5 : creator ? 6 : 1);
        if (accept && asksRestart) {
            restart = true;
            cpu.eax = 2;
            NFS_DIAGNOSTIC(std::printf("[ipx18b-native-room-restart] pc=4c4c0c action=2 tick=%u connections=%u\n",
                        uint32_t(app->getMemory<uint32_t>(0x7d3684)),
                        uint32_t(app->getMemory<uint32_t>(0x7a01e0))));
        } else if (accept && asksReturn) {
            voiceResultsProbeRequested = true;
            frdprobe::resultsRoomPopulation = voiceRaceCount;
            cpu.eax = 3;
            NFS_DIAGNOSTIC(std::printf("[voice-results-probe] pc=4c4c0c action=3 age=%.3f\n", age));
        } else if (accept) {
            creatorEndDispatched = true;
            cpu.eax = 4;
            NFS_DIAGNOSTIC(std::printf("[ipx17d-native-room-end] pc=4c4c0c action=4 age=%.3f\n", age));
            observeCreatorEndClose(app, "native-action");
        }
    }
    return restart;
}
struct DedicatedReceiver {
    uint32_t handle;
    uint32_t threadId;
};
std::vector<DedicatedReceiver> dedicatedReceivers;

void observeDedicatedThreadCreate(win32::WinApplication* app, x86::CPU& cpu)
{
    const uint32_t entry = frdprobe::logical::arg(app, cpu, 2);
    const uint32_t callback = frdprobe::logical::arg(app, cpu, 3);
    const uint32_t flags = frdprobe::logical::arg(app, cpu, 4);
    using Create = decltype(&win32::kernel32::CreateThread);
    win32::Wrapper<Create, &win32::kernel32::CreateThread>::stdcall(app, cpu);
    static unsigned reports = 0;
    if (reports++ < 32)
        NFS_DIAGNOSTIC(std::printf("[ipx17a-thread-create] entry=%06x callback=%06x flags=%x handle=%x\n",
                    entry, callback, flags, uint32_t(cpu.eax)));
    // EA's 4f5e01 creation path passes its receiver as the parameter of
    // 4df730, which invokes it. Remember Win32 handles only for this factory.
    if (entry == 0x4df730 && callback == 0x4f5b10 && cpu.eax) {
        const auto* thread = dynamic_cast<win32::Thread*>(app->getResource(cpu.eax));
        if (!thread) blocked(app, cpu, "dedicated IPX factory returned no Thread resource");
        dedicatedReceivers.push_back({uint32_t(cpu.eax), uint32_t(thread->threadId())});
    }
}

void joinDedicatedReceivers(win32::WinApplication& app)
{
    // Application::execute has returned, so this thread owns no guest VM lease.
    // Retire the provider's receivers before the application destructor takes
    // the resource lock. Their original exits may still use the Win32 table.
    for (const auto& receiver : dedicatedReceivers) {
        auto* thread = dynamic_cast<win32::Thread*>(app.getResource(receiver.handle));
        if (!thread || uint32_t(thread->threadId()) != receiver.threadId || !thread->m_thread)
            continue;
        NFS_DIAGNOSTIC(std::printf("[ipx17a-room-exit] joining-receiver handle=%x thread=%u\n", receiver.handle, receiver.threadId));
        thread->terminate();
        NFS_DIAGNOSTIC(std::printf("[ipx17a-room-exit] receiver-joined handle=%x\n", receiver.handle));
    }
    dedicatedReceivers.clear();
}
#endif

void runNativeLobbyPoll(win32::WinApplication*, x86::CPU&);

void directNativeLobby(win32::WinApplication* app, x86::CPU& cpu)
{
    const win32::Mutex* mutex = app->getMemory<win32::Mutex*>(cpu.efs + 8);
    win32::Mutex::AdmissionSnapshot vm;
    if (!mutex || !mutex->tryAdmissionSnapshot(vm) || vm.ownerEntry != 0x4f7fa0 || vm.depth != 1 ||
        !app->executionContextHeld(cpu) || cpu.terminate)
        blocked(app, cpu, "native lobby does not own the original frontend entry");
    const auto tickBefore = uint32_t(app->getMemory<uint32_t>(frontTimerCounter));
    if (!tickBefore || app->getMemory<uint32_t>(0x7a22e0) != 0)
        blocked(app, cpu, "native lobby has no initialized timer or already has a session");
    observeNativeStartup(app, cpu);
    NFS_DIAGNOSTIC(std::printf("[direct-native-lobby-entry] site=0x4a3ec6 owner=0x%x fs=0x%x depth=%u timer=%u\n",
                vm.ownerEntry, uint32_t(cpu.efs), vm.depth, tickBefore));
    bool selectNativeIpxMode = nativeStartEnabled;
#ifdef SERVER_IPX17A_ROLE_PROBE
    selectNativeIpxMode |= ipx17a::testStartBoundary || ipx17a::lobbyEmptyGrace;
#endif
    if (selectNativeIpxMode) {
        const auto beforeSelection = cpu;
        cpu.eax = 0x537900; // Original control ID "ipx".
        cpu.edx = 0x537900;
        selectIpxMode(app, cpu);
        if (cpu.terminate || cpu.esp != beforeSelection.esp || cpu.efs != beforeSelection.efs ||
            app->getMemory<uint32_t>(0x6fd3b0) != 4)
            blocked(app, cpu, "native IPX frontend did not select multiplayer mode");
        cpu = beforeSelection;
        NFS_DIAGNOSTIC(std::puts("[native-start-profile] choice=ipx mode=4 selected by 0x4407c1"));
    }
    cpu.eax = 1;
    if (!call(app, cpu, 0x49e360)) blocked(app, cpu, "native frontend IPX provider unavailable");
    cpu.edx = 1;
    const auto name = call(app, cpu, 0x444c10);
    // This is the text field returned to the original IPX Create action.
    // Use the same input as the visible Player1/Player2 reference.
    constexpr char hostName[] = "Player1";
    if (name != 0x558b58 || !win32::MemMap::containsRange(name, sizeof(hostName)))
        blocked(app, cpu, "native frontend name input");
    std::memcpy(&app->getMemory<char>(name), hostName, sizeof(hostName));
    // Run the dialog's original Confirm callback with its completion byte.
    // The callback updates the name used by EA's later roster publication.
    const auto beforeConfirm = cpu;
    const auto confirmation = uint32_t(cpu.esp) - 4;
    if (!win32::MemMap::containsRange(confirmation, 4))
        blocked(app, cpu, "native frontend name dialog output");
    cpu.esp = confirmation;
    cpu.eax = 1;
    cpu.edx = confirmation;
    const auto nextMenu = call(app, cpu, 0x44af90);
    const auto accepted = unsigned(app->getMemory<uint8_t>(confirmation));
    cpu = beforeConfirm;
    const auto profileName = nativeImportText(app, 0x6fd2fc);
    if (nextMenu != 5 || accepted != 1 || std::strcmp(profileName.data(), hostName) != 0)
        blocked(app, cpu, "native frontend name callback did not accept Player1");
    NFS_DIAGNOSTIC(std::printf("[direct-native-lobby-name] accepted=%u next=%u nativeName=%s\n",
                accepted, nextMenu, profileName.data()));
    cpu.eax = name;
    const auto beforeCreate = cpu;
    const char* advertisedName = hostName;
#ifdef SERVER_IPX17A_ROLE_PROBE
    if (requestedRoomName[0]) {
        const uint32_t nativeName = uint32_t(cpu.esp) - 16;
        if (!requestedRoomOwner || !win32::MemMap::containsRange(nativeName, 16))
            blocked(app, cpu, "native Create lacks room-name storage");
        std::memcpy(&app->getMemory<char>(nativeName), requestedRoomName.data(), requestedRoomName.size());
        advertisedName = requestedRoomName.data();
        cpu.esp = nativeName;
        cpu.eax = nativeName;
    }
#endif
    const auto created = call(app, cpu, 0x49e5f0);
    cpu = beforeCreate;
    NFS_DIAGNOSTIC(std::printf("[direct-native-lobby-create] result=%u name=%s machines=%u timer=%u\n", created, advertisedName,
                unsigned(app->getMemory<uint16_t>(0x7a2276)), uint32_t(app->getMemory<uint32_t>(frontTimerCounter))));
    if (!created) blocked(app, cpu, "native frontend Create rejected");
#ifdef SERVER_IPX17A_ROLE_PROBE
    const auto slotFree = ipx17a::observeHostedParkingPoint(app);
    if (ipx17a::requireSlotFreeGate) {
        observeNativeStartup(app, cpu);
        NFS_DIAGNOSTIC(std::printf("[ipx17a-gate] slotFree=%u\n", unsigned(slotFree)));
        const bool wideStart = ipx16b::dedicatedLobbyCapacity(app) && ipx17a::testStartBoundary;
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
        const bool originalTwo = requestedRoomOwner && ipx17d::storageLive &&
            ipx16b::lobbyCapacity(app) == ipx16b::legacyMachines && ipx17a::testStartBoundary &&
            testTrafficOption == 0;
#else
        constexpr bool originalTwo = false;
#endif
        if (wideStart || originalTwo) {
            if (!ipx17a::testRaceConfiguration || (ipx17a::testNoLocalView && !ipx17a::testActiveRace))
                blocked(app, cpu, "ten-machine native camera requires the active-race probe");
            // Same Opponent Car: None selection as the visible 16B fixture.
            // The lobby's original poll publishes it through the options callback.
            app->getMemory<uint32_t>(0x6fd4d0) = 0;
#ifdef NFS_NETIPX_TOUCH_ROOM_AI
            if (lobbyTrafficEnabled && app->getMemory<uint32_t>(0x6fd3b8) == 0)
                app->getMemory<uint32_t>(netipx1::lobby_options::opponentAddress) = 0;
#endif
            NFS_DIAGNOSTIC(std::puts("[ipx17a-start-fixture] track=Hometown opponentCar=none"));
        }
        bool setTrafficOption = originalTwo || (wideStart && (testTrafficOption == 0 || testTrafficOption == 1));
#ifdef NFS_NETIPX18A_GRID
        setTrafficOption |= requestedRoomOwner && testTrafficOption == 1;
#endif
        if (setTrafficOption) {
            // Let the original lobby publish the selected preference in type 2.
            const uint32_t previous = app->getMemory<uint32_t>(0x6fd4e8);
            app->getMemory<uint32_t>(0x6fd4e8) = unsigned(testTrafficOption);
            NFS_DIAGNOSTIC(std::printf("[ipx17d-traffic-option] nativeBefore=%u requested=%d\n", previous, testTrafficOption));
        }
        if (!slotFree || !ipx17a::observeFirstJoin) {
            call(app, cpu, 0x4a65e0);
            call(app, cpu, 0x48ef50);
            stopAtNativeThrashExport(app, cpu, slotFree ? "17A slot-free Create boundary reached" :
                "17A original Create allocated a player slot to its local machine");
            std::abort();
        }
        NFS_DIAGNOSTIC(std::printf("[ipx17a-await-first-join] startBoundaryProbe=%u\n", unsigned(ipx17a::testStartBoundary)));
        // Native Create has returned successfully with an empty EA roster
        // and both provider sockets bound. The private control plane can
        // now point the creator at this HOST before the next native SAP.
        if (requestedRoomOwner && netipx1::dedicatedLobbyTransportReady()) {
            const auto population = ipx17a::publishedLobbyPopulation(app, cpu);
            if (population && *population == 0)
                MAIN_THREAD_ASYNC_EM_ASM({ Module['publishDedicatedLobbyReady']?.(); });
        }
    }
#endif
    runNativeLobbyPoll(app, cpu);
}

void runNativeLobbyPoll(win32::WinApplication* app, x86::CPU& cpu)
{
#ifdef SERVER_IPX17A_ROLE_PROBE
    ipx17a::LobbyMigrationScope lobbyMigration;
#ifdef NFS_NETIPX17B
    ipx17a::LobbyProfileFanout profileFanout(app, cpu, creatorControl && ipx17a::dedicatedLobby);
    ipx17a::LobbyRosterDelivery rosterDelivery(app, cpu, creatorControl && ipx17a::dedicatedLobby);
#endif
    bool reportedJoin = false;
    bool reportedAllReady = false;
    bool hadPlayer = false;
    bool expired = false;
    std::optional<double> vacantSince;
    const auto ownerJoinDeadline = requestedRoomOwner
        ? emscripten_get_now() + ipx17a::reconnectGraceMs : 0;
    auto roomCreator = requestedRoomOwner;
    bool ambiguousFirstJoin = false;
    bool creatorAdmitted = false;
    unsigned membershipWitnesses = 0;
    unsigned previousPopulation = 0;
#endif
    observeLobby(app);

    std::optional<net1::lobby::Snapshot> previous;
    unsigned reports = 0;
    double lobbyBudgetMs = 110000;
#ifdef SERVER_IPX17A_ROLE_PROBE
    if (ipx17a::dedicatedLobby)
        lobbyBudgetMs = 210000;
#endif
    const double deadline = emscripten_get_now() + lobbyBudgetMs;
    uint32_t lastTick = 0;
    bool startRequested = false;
    while (!lobbyStop.load() && (
#ifdef SERVER_IPX17A_ROLE_PROBE
        requestedRoomOwner ||
#endif
        emscripten_get_now() < deadline)) {
#if defined(SERVER_IPX17A_ROLE_PROBE) && defined(NFS_NETIPX17B)
        profileFanout.sendNext(call);
#endif
        const uint32_t tick = app->getMemory<uint32_t>(frontTimerCounter);
        if (tick != lastTick) {
            // The timer gates polls in the headless harness. The guest helper
            // and its inner wait retain the original FIFO admission rules.
            const auto saved = cpu;
            cpu.esp -= 4;
            app->getMemory<uint32_t>(cpu.esp) = component;
            app->dynamic_call(0x49a520, cpu);
            if (cpu.terminate || cpu.esp != saved.esp || cpu.efs != saved.efs)
                blocked(app, cpu, "native lobby poll ABI");
            cpu = saved;
            lastTick = tick;
#ifdef SERVER_IPX17A_ROLE_PROBE
            if (ipx17a::observeFirstJoin && !reportedJoin && app->getMemory<uint16_t>(0x7a2276) > 1) {
                const auto local = app->getMemory<uint16_t>(0x7a2278);
                const auto slotZero = app->getMemory<uint16_t>(0x7a227a);
                const auto slotOne = app->getMemory<uint16_t>(0x7a227c);
                NFS_DIAGNOSTIC(std::printf("[ipx17a-first-join] machineCount=%u rosterType=%u localMachine=%u "
                            "slot0Machine=%u slot1Machine=%u localPlayerRestored=%u\n",
                            unsigned(app->getMemory<uint16_t>(0x7a2276)), unsigned(app->getMemory<uint8_t>(0x7a2214)),
                            unsigned(local), unsigned(slotZero), unsigned(slotOne),
                            unsigned(local == slotZero || local == slotOne)));
                reportedJoin = true;
            }
            if (ipx17a::dedicatedLobby && !reportedAllReady &&
                ipx17a::lobbyPeersReady(app)) {
                const auto eligible = call(app, cpu, 0x49ab60);
                const auto eligibilityCpu = cpu;
                cpu.eax = 0;
                const int localSlot = int16_t(call(app, cpu, 0x4a6690));
                cpu = eligibilityCpu;
                NFS_DIAGNOSTIC(std::printf("[ipx17a-native-ready] pc=49ab60 eligible=%u hostMachine=0 hostSlot=%d\n",
                            eligible, localSlot));
                if (eligible != 1 || localSlot != -1)
                    blocked(app, cpu, "dedicated lobby disagrees with native readiness or HOST slot lookup");
                reportedAllReady = true;
            }
            if (requestedRoomOwner && !hadPlayer && !reportedJoin && emscripten_get_now() >= ownerJoinDeadline &&
                app->getMemory<uint32_t>(0x7a01e0) == 0) {
                NFS_DIAGNOSTIC(std::puts("[ipx17a-room] creator join deadline expired"));
                expired = true;
                break;
            }
            if (ipx17a::lobbyEmptyGrace) {
                const auto population = ipx17a::publishedLobbyPopulation(app, cpu);
                const double now = emscripten_get_now();
                if (population && *population != 0) {
                    if (vacantSince || !hadPlayer)
                        NFS_DIAGNOSTIC(std::printf("[ipx17a-room] occupied players=%u at=%.3f\n", *population, now));
                    if (*population != previousPopulation && membershipWitnesses++ < 12)
                        ipx17a::observePublishedLobbyAddresses(app, *population);
                    hadPlayer = true;
                    vacantSince.reset();
                } else if (!population) {
                    if (vacantSince) {
                        unsigned live = 0;
                        for (unsigned row = 0; row < ipx16b::remoteCapacity; ++row)
                            live += app->getMemory<uint32_t>(ipx16b::peerRecords + row * ipx16b::peerRecordSize + 36) != 0;
                        NFS_DIAGNOSTIC(std::printf("[ipx17a-room] pending-native-membership at=%.3f connections=%u live=%u"
                                    " machines=%u mode=%u phase=%u dirty=%u slot0=%u\n", now,
                                    uint32_t(app->getMemory<uint32_t>(0x7a01e0)), live,
                                    unsigned(app->getMemory<uint16_t>(ipx17a::machineCountAddress)),
                                    uint32_t(app->getMemory<uint32_t>(0x6fd3b0)),
                                    uint32_t(app->getMemory<uint32_t>(0x7a22e0)),
                                    unsigned(app->getMemory<uint16_t>(0x7a2296)),
                                    unsigned(app->getMemory<uint16_t>(ipx17a::slotMapAddress(app)))));
                    }
                    vacantSince.reset();
                } else if (hadPlayer && !vacantSince) {
                    vacantSince = now;
                    NFS_DIAGNOSTIC(std::printf("[ipx17a-room] vacant at=%.3f graceMs=%.0f\n", now, ipx17a::reconnectGraceMs));
                } else if (vacantSince && now - *vacantSince >= ipx17a::reconnectGraceMs) {
                    NFS_DIAGNOSTIC(std::printf("[ipx17a-room] expired at=%.3f emptyMs=%.3f\n", now, now - *vacantSince));
                    expired = true;
                    break;
                }
                previousPopulation = population.value_or(0);
            }
#endif
            net1::lobby::Snapshot current;
            if (net1::lobby::capture([&](uint32_t address, void* output, size_t count) {
#ifdef SERVER_IPX17A_ROLE_PROBE
                    if (ipx17a::dedicatedLobby && address == net1::lobby::Players)
                        address = ipx16b::readyRows;
#endif
                    if (!win32::MemMap::containsRange(address, count)) return false;
                    std::memcpy(output, &app->getMemory<uint8_t>(address), count);
                    return true;
                }, current) && (!previous || !(current == *previous))) {
                previous = current;
                if (++reports <= 24) NFS_DIAGNOSTIC(std::printf("[direct-native-lobby-state] timer=%u %s\n",
                                                tick, net1::lobby::json(current).c_str()));
            }
#ifdef SERVER_IPX17A_ROLE_PROBE
#ifdef NFS_NETIPX17B
            const bool rosterDelivered = rosterDelivery.service(call);
#else
            constexpr bool rosterDelivered = true;
#endif
            const bool wantsStart =
#ifdef NFS_NETIPX17B
                profileFanout.empty() &&
#endif
                (creatorControl ? pollCreatorControl(app, cpu, roomCreator, ambiguousFirstJoin, creatorAdmitted, rosterDelivered)
                                : lobbyStart.exchange(false));
            if (ipx17a::testStartBoundary && wantsStart) {
                if (!reportedAllReady || !ipx17a::lobbyPeersReady(app))
                    blocked(app, cpu, "Start probe requires live Ready records from every human peer");
                if (!supportedStartRoster(app, cpu))
                    blocked(app, cpu, "dedicated Start requires a complete supported native roster");
                const auto baseline = call(app, cpu, 0x49abd0);
                NFS_DIAGNOSTIC(std::printf("[ipx17a-start-control] pc=49abd0 result=%u\n", baseline));
                if (baseline || !requestRaceStart(app, cpu))
                    blocked(app, cpu, "original readiness control or native Start action disagreed");
                unsigned started;
                {
                    ipx17a::StartBoundaryScope scope(cpu);
                    started = call(app, cpu, 0x49abd0);
                }
                NFS_DIAGNOSTIC(std::printf("[ipx17a-start-result] pc=49abd0 result=%u phase=%u cancel=%u\n", started,
                            uint32_t(app->getMemory<uint32_t>(0x7a22e0)),
                            unsigned(app->getMemory<uint16_t>(0x7a22dc))));
                if (started) {
                    publishVoiceStart();
                    prepareRaceStart(app, cpu);
                    if (cpu.terminate || cpu.eax != 6)
                        blocked(app, cpu, "Start reached no native dispatch for Loading");
#ifdef NFS_NETIPX18A_GRID
                    ipx18a::armGridDraw(app, cpu);
#endif
                    const uint16_t count = app->getMemory<uint16_t>(ipx17a::machineCountAddress);
                    const auto roster = ipx17a::raceRoster(app, cpu);
                    const unsigned rows = roster.players ? roster.players : count;
                    for (unsigned row = 0; row < rows; ++row) {
                        char name[12]{};
                        const uint32_t config = ipx17d::liveConfig + ipx17d::configStride * row;
                        for (unsigned ch = 0; ch < 11; ++ch)
                            name[ch] = app->getMemory<char>(config + 0x34 + ch);
                        NFS_DIAGNOSTIC(std::printf("[ipx17a-world-input] row=%u name=%s car=%u\n", row, name,
                                    uint32_t(app->getMemory<uint32_t>(config + 0x14))));
                    }
                    if (ipx17a::testLoadWorld) {
                        if (!ipx17a::raceRoster(app, cpu).players)
                            blocked(app, cpu, "dedicated race configuration roster rejected");
                            NFS_DIAGNOSTIC(std::printf("[ipx17a-start-dispatch] next=6 native Loading via 0x4a3690 track=%u mode=%u\n",
                                uint32_t(app->getMemory<uint32_t>(trackIndex)), uint32_t(app->getMemory<uint32_t>(0x6fd3b8))));
                        return;
                    }
                    if (ipx17a::testRaceConfiguration) {
                        if (!roster.players)
                            blocked(app, cpu, "dedicated race configuration roster rejected");
                        // Same phase-13 coordinator and selector called by
                        // 4a36f3. Stop before entering the Loading renderer.
                        call(app, cpu, 0x474ca0);
                        const auto humans = app->getMemory<uint32_t>(0x6fd514);
                        const auto local = app->getMemory<uint32_t>(0x6fd4f4);
                        if (humans != roster.players || int32_t(local) != -1 ||
                            app->getMemory<uint16_t>(ipx17a::machineCountAddress) != count)
                            blocked(app, cpu, "dedicated configuration did not separate machines and race rows");
                        if (ipx16b::dedicatedLobbyCapacity(app) &&
                            app->getMemory<uint32_t>(0x6fd510) != roster.players)
                            blocked(app, cpu, "native nine-player fixture produced a different car count");
                        NFS_DIAGNOSTIC(std::puts("[ipx17a-config-boundary] native race configured before Loading"));
                        const double collectUntil = emscripten_get_now() + 18000;
                        while (!lobbyStop.load() && emscripten_get_now() < collectUntil) {
                            app->unlockContext(cpu);
                            win32::Thread::sleep(0);
                            app->lockContext(cpu);
                        }
                    }
                }
                // This experiment does not dispatch Loading or the race loop.
                NFS_DIAGNOSTIC(std::puts("[ipx17a-start-boundary] no HOST Loading dispatch"));
                break;
            }
#endif
            if (nativeStartEnabled && lobbyStart.exchange(false) && !startRequested) {
                if (app->getMemory<uint32_t>(0x7a22e0) != 3 ||
                    app->getMemory<uint32_t>(0x7a22e4) != 1 ||
                    app->getMemory<uint16_t>(0x7a22da) != 1 ||
                    app->getMemory<uint16_t>(0x7a2276) != 2 ||
                    app->getMemory<uint16_t>(0x7a2278) != 0 ||
                    app->getMemory<uint16_t>(0x7a22dc) != 0)
                    blocked(app, cpu, "Start requires an active two-player EA Client-Server lobby");
                startRequested = requestRaceStart(app, cpu);
                NFS_DIAGNOSTIC(std::printf("[native-start-action] timer=%u accepted=%u\n", tick, unsigned(startRequested)));
            }
            if (startRequested && call(app, cpu, 0x49abd0)) {
                NFS_DIAGNOSTIC(std::printf("[native-start-prepared] timer=%u, entering 0x49acd0\n",
                            uint32_t(app->getMemory<uint32_t>(frontTimerCounter))));
                prepareRaceStart(app, cpu);
                if (cpu.terminate || cpu.eax != 6)
                    blocked(app, cpu, "EA Start did not produce original next screen");
                NFS_DIAGNOSTIC(std::printf("[native-start-dispatch] next=%u, native Loading via 0x4a3690\n", uint32_t(cpu.eax)));
                return;
            }
        }
        app->unlockContext(cpu);
        win32::Thread::sleep(0);
        app->lockContext(cpu);
    }
    observeLobby(app);
    call(app, cpu, 0x4a65e0);
    call(app, cpu, 0x48ef50);
#ifdef SERVER_IPX17A_ROLE_PROBE
    if (expired) {
        exitDedicatedFrontend(app, cpu);
        return;
    }
    if (ipx17a::testStartBoundary)
        stopAtNativeThrashExport(app, cpu, "dedicated native lobby checkpoint completed before HOST Loading");
#endif
    stopAtNativeThrashExport(app, cpu, "direct native lobby checkpoint completed before Start");
    std::abort();
}
#endif

#ifdef SERVER_1B_COL_PROBE
#ifdef SERVER_1B_FRD_SFX
thread_local std::array<uint32_t,2> loadingBitmaps{};
constexpr uint32_t liveBitmapTag = 0x57494e44;

void observeTimeSetEvent(win32::WinApplication* app, x86::CPU& cpu)
{
    constexpr uint32_t bytes = 24;
    if (!win32::MemMap::containsRange(cpu.esp, bytes)) blocked(app, cpu, "unmapped timer registration stack");
    const auto read = [&](uint32_t offset) { return uint32_t(app->getMemory<uint32_t>(cpu.esp + offset)); };
    const auto delay = read(4), resolution = read(8), callback = read(12), user = read(16), flags = read(20);
    const double before = emscripten_get_now();
    using Register = decltype(&win32::winmm::timeSetEvent);
    win32::Wrapper<Register, &win32::winmm::timeSetEvent>::stdcall(app, cpu);
    if (++setEvents <= 10 || !cpu.eax)
        NFS_DIAGNOSTIC(std::printf("[loading-timer-register] nth=%u beginMs=%.3f endMs=%.3f delay=%u resolution=%u callback=0x%x user=%u flags=%u handle=0x%x thread=%llu\n",
                    setEvents, before, emscripten_get_now(), delay, resolution, callback, user, flags, uint32_t(cpu.eax),
                    static_cast<unsigned long long>(SDL_GetCurrentThreadID())));
}

void observeTimeKillEvent(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!win32::MemMap::containsRange(cpu.esp, 8)) blocked(app, cpu, "unmapped timer cancellation stack");
    const uint32_t handle = app->getMemory<uint32_t>(cpu.esp + 4);
    const bool wasLive = dynamic_cast<win32::Timer*>(app->getResource(handle)) != nullptr;
    using Cancel = decltype(&win32::winmm::timeKillEvent);
    win32::Wrapper<Cancel, &win32::winmm::timeKillEvent>::stdcall(app, cpu);
    NFS_DIAGNOSTIC(std::printf("[loading-timer-cancel] atMs=%.3f handle=0x%x wasLive=%u retired=%u result=%u\n",
                emscripten_get_now(), handle, wasLive, app->getResource(handle) == nullptr, uint32_t(cpu.eax)));
}

void releaseLoadingBitmap(win32::WinApplication* app, x86::CPU& cpu, unsigned index)
{
    const auto address = std::exchange(loadingBitmaps[index], 0);
    if (!address) return;
    if (!win32::MemMap::containsRange(address, 0x38) || app->getMemory<uint32_t>(address) != liveBitmapTag)
        blocked(app, cpu, "Loading bitmap was not live at teardown");
    cpu.eax = address;
    call(app, cpu, 0x4eff00);
    if (!win32::MemMap::containsRange(address, 4) || app->getMemory<uint32_t>(address) == liveBitmapTag)
        blocked(app, cpu, "EA bitmap destructor did not retire its allocation");
    NFS_DIAGNOSTIC(std::printf("[loading-bitmap-released] index=%u address=0x%x\n", index, address));
}

[[noreturn]] void stopLogicalLoading(win32::WinApplication* app, x86::CPU& cpu, const char* reason)
{
    const auto stopped = cpu;
    const auto hwnd = uint32_t(app->getMemory<uint32_t>(frdprobe::logical::gameWindow));
    NFS_DIAGNOSTIC(std::printf("[loading-window-frontier] reason=%s hwnd=0x%x mode=%u frontend=%u cancel=%u\n", reason, hwnd,
                uint32_t(app->getMemory<uint32_t>(0x55fec0)), uint32_t(app->getMemory<uint32_t>(0x79f288)),
                uint32_t(app->getMemory<uint32_t>(0x55e88c))));
    frdprobe::observeWorldInit(app, "logical-loading-frontier");
    if (loadingTimerTrace.load()) {
        call(app, cpu, 0x48ef50);
        const auto read = [&](uint32_t slot) { return uint32_t(app->getMemory<uint32_t>(slot)); };
        if (read(nativeTimerRate) || read(0x79c19c) || read(0x79c194) || read(0x79c17c))
            blocked(app, cpu, "EA frontend timer or notifier still live after cancellation");
        NFS_DIAGNOSTIC(std::printf("[loading-timer-retired] current=%u rate=0 event=0 mmHandle=0 frontendThread=0\n", read(frontTimerCounter)));
        loadingTimerTrace.store(false);
    }
    auto& textureApp = *static_cast<frdprobe::CpuTextureApp*>(app);
    if (loadingBitmaps[0] || loadingBitmaps[1]) {
        // Same order as the native epilogue at 0x494e87..0x494e94.
        releaseLoadingBitmap(app, cpu, 0);
        call(app, cpu, 0x4ead90);
        releaseLoadingBitmap(app, cpu, 1);
    }
    if (textureApp.textureCount()) call(app, cpu, 0x4d5c40);
    textureApp.retireLoadingSurface(cpu);
    if (app->getMemory<uint32_t>(0x568380)) {
        call(app, cpu, 0x509a00);
        if (app->getMemory<uint32_t>(0x568380)) blocked(app, cpu, "EA row table was not released");
        NFS_DIAGNOSTIC(std::puts("[loading-row-table-released] slot=0x568380 value=0"));
    }
    if (hwnd && frdprobe::logical::lookup(app, hwnd)) {
        call(app, cpu, 0x4cdaa0);
        if (frdprobe::logical::lookup(app, hwnd) || app->getMemory<uint32_t>(frdprobe::logical::gameWindow))
            blocked(app, cpu, "original EA window teardown did not retire logical HWND");
        NFS_DIAGNOSTIC(std::printf("[logical-window-retired] hwnd=0x%x slot=0 live=0\n", hwnd));
        for (const auto invalid : {0u, hwnd}) {
            const auto saved = cpu;
            cpu.esp -= 12;
            app->getMemory<uint32_t>(cpu.esp) = component;
            app->getMemory<uint32_t>(cpu.esp + 4) = invalid;
            app->getMemory<uint32_t>(cpu.esp + 8) = frdprobe::logical::styleIndex;
            app->dynamic_call(0x400ab7, cpu);
            if (cpu.eax || cpu.esp != saved.esp || cpu.efs != saved.efs ||
                win32::kernel32::GetLastError(app, cpu) != 1400)
                blocked(app, cpu, "logical GetWindowLongA accepted null or retired HWND");
            cpu = saved;
            NFS_DIAGNOSTIC(std::printf("[logical-window-invalid] hwnd=0x%x result=0 error=1400\n", invalid));
        }
    }
    requireHeadless(app, cpu);
    cpu = stopped;
    blocked(app, cpu, reason);
}

[[noreturn]] void stopLoadingAtNativeMessage(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!win32::MemMap::containsRange(cpu.esp, 20)) blocked(app, cpu, "unmapped MessageBoxA arguments");
    const uint32_t message = app->getMemory<uint32_t>(cpu.esp + 8);
    std::array<char, 257> diagnostic{};
    if (message) {
        for (size_t i = 0; i < diagnostic.size() - 1; ++i) {
            if (!win32::MemMap::containsRange(uint64_t(message) + i, 1)) break;
            diagnostic[i] = app->getMemory<char>(message + i);
            if (!diagnostic[i]) break;
        }
    }
    std::printf("[loading-native-error] code=0x%x message=%s\n",
                uint32_t(app->getMemory<uint32_t>(0x552198)), diagnostic.data());
    stopLogicalLoading(app, cpu, "EA requested MessageBoxA during Loading");
}

void initializeCapturedScene(win32::WinApplication* app, x86::CPU& cpu)
{
    constexpr uint32_t machineMap = 0x7a2276, players = 0x79f5f0;
    constexpr auto configAddresses = net1::lobby::ConfigAddresses;
    if (!win32::MemMap::containsRange(machineMap, 20) || !win32::MemMap::containsRange(players, 192))
        blocked(app, cpu, "captured session input ranges");
    std::array<uint32_t, configAddresses.size()> config{};
    const auto mode = EM_ASM_INT({ return Module['stageCapturedRoster']($0, $1, $2, $3); },
                                &app->getMemory<uint8_t>(machineMap), &app->getMemory<uint8_t>(players),
                                config.data(), config.size());
    app->getMemory<uint32_t>(0x6fd3b0) = mode;
    for (size_t i = 0; i < config.size(); ++i)
        app->getMemory<uint32_t>(configAddresses[i]) = config[i];

    call(app, cpu, 0x43bcf0);
    call(app, cpu, 0x439d90);
    const auto catalogCount = call(app, cpu, 0x438bd0);
    if (!catalogCount || catalogCount > 50) blocked(app, cpu, "native car catalog not available");
    const auto saved = cpu;
    convertCapturedRoster(app, cpu);
    if (cpu.terminate || cpu.esp != saved.esp || cpu.efs != saved.efs)
        blocked(app, cpu, "captured roster conversion did not complete");
    const uint32_t first = app->getMemory<uint32_t>(ipx17d::liveConfig + 0x14);
    const uint32_t second = app->getMemory<uint32_t>(ipx17d::liveConfig + 0x14 + ipx17d::configStride);
    if (first >= catalogCount || second >= catalogCount)
        blocked(app, cpu, "native car IDs from captured player records did not resolve in the catalog");
    for (unsigned i = 0; i < 2; ++i) {
        cpu.eax = i == 0 ? first : second;
        const auto identifier = call(app, cpu, 0x439520);
        if (!identifier || !win32::MemMap::containsRange(identifier, 16) ||
            std::memcmp(&app->getMemory<uint8_t>(identifier), &app->getMemory<uint8_t>(players + 96 * i + 25), 16))
            blocked(app, cpu, "native car ordinal identifies a different model than the capture");
        NFS_DIAGNOSTIC(std::printf("[session-roster-conversion] site=0x49ad6e catalog=%u slot=%u ordinal=%u\n",
                    catalogCount, i, unsigned(cpu.eax)));
    }
    frdprobe::observeWorldInit(app, "before-slot-selector");
    prepareCapturedScene(app, cpu);
    if (cpu.terminate || cpu.esp != saved.esp || cpu.efs != saved.efs || cpu.eax != 0 ||
        app->getMemory<uint32_t>(0x474c88) != 0x474ce0)
        blocked(app, cpu, "captured scene did not select the original Single Race branch");
    call(app, cpu, 0x473bf0);
    frdprobe::observeWorldInit(app, "after-slot-selector");
    finishCapturedScene(app, cpu);
    if (cpu.terminate || cpu.esp != saved.esp || cpu.efs != saved.efs)
        blocked(app, cpu, "native scene suffix did not return");
    cpu = saved;
}
#endif

uint32_t coveringFreeBlock(win32::WinApplication& app, uint32_t heap, uint32_t base, uint32_t length)
{
    if (!win32::MemMap::containsRange(heap, 0x28)) return 0;
    const auto read = [&](uint32_t address) { return uint32_t(app.getMemory<uint32_t>(address)); };
    // 4e1080 links free blocks through +0x10/+0x14, anchored at heap+0x10.
    const uint32_t sentinel = heap + 0x10;
    uint32_t previous = sentinel;
    for (unsigned count = 0; count < 128; ++count) {
        const uint32_t node = read(previous + 0x10);
        if (node == sentinel || !win32::MemMap::containsRange(node, 24)) return 0;
        if (read(node + 0x14) != previous || uint16_t(app.getMemory<uint16_t>(node)) != 0x4246) return 0;
        const uint32_t size = read(node + 4);
        if (node + 16 <= base && uint64_t(base) + length <= uint64_t(node) + 16 + size
            && win32::MemMap::containsRange(node + 16, size))
            return node;
        previous = node;
    }
    return 0;
}

void loadResource(win32::WinApplication* app, x86::CPU& cpu)
{
    struct Resource { uint32_t owner, length; };
    constexpr Resource resources[] = {{0x552e18, 0x16800}, {0x552e48, 176}, {payloadSlot, bytes}};
    const auto read = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    for (const auto& resource : resources)
        if (read(resource.owner)) blocked(app, cpu, "collision fixture already owns a resource");
    if (read(0x55e88c)) blocked(app, cpu, "native load already cancelled");

    EM_ASM({ Module['simhtsPhase']('load'); });
#ifdef SERVER_1B_FRD_PROBE
    // The original resource bootstrap installs codecs and its file transform
    // at 4f85ab and 4f85b9. SHPI still needs to be verified independently.
    call(app, cpu, 0x517de0);
    call(app, cpu, 0x518040);
    if (read(0x567868) != 0x517f10) blocked(app, cpu, "original QFS transform not installed");
#ifdef SERVER_1B_FRD_SFX
    auto& textureApp = *static_cast<frdprobe::CpuTextureApp*>(app);
    textureApp.startTextureLoading(cpu);
    if (EM_ASM_INT({ return Module['loadingFrontendProbe']; })) {
        textureApp.startLoadingSurface(cpu, &stopLogicalLoading);
        if (read(0x55fec0) != UINT32_MAX || read(0x79f288) || read(0x55e88c))
            blocked(app, cpu, "unexpected native Loading entry state");
        // The native Graphics menu enumerates the active THRASH catalog before
        // 0x448374 reads its selected row in the Loading coordinator.
        call(app, cpu, 0x448320);
        if (read(0xa18260) != 1 || call(app, cpu, 0x448374) != 1 ||
            read(0xa18334) != frdprobe::LoadingSurface::width || read(0xa18338) != frdprobe::LoadingSurface::height ||
            read(0xa1833c) != 16)
            blocked(app, cpu, "native graphics enumeration did not select the only backed Loading mode");
        NFS_DIAGNOSTIC(std::puts("[loading-ea-mode-row] nativeId=1 modes=1 size=1920x1080x16"));
        loadingThread = SDL_GetCurrentThreadID();
        loadingTimerTrace.store(true);
        cpu.eax = 128; // Original 0x4b5cca → 0x4b5ccf, before Loading.
        call(app, cpu, 0x48eff0);
        if (read(nativeTimerRate) != 128 || read(0x79c170) != 512000 || !read(0x79c194) || !read(frontTimerCounter))
            stopLogicalLoading(app, cpu, "EA frontend timer did not start");
        NFS_DIAGNOSTIC(std::printf("[loading-timer-started] atMs=%.3f rate=%u period16_16=%u current=%u mmHandle=0x%x event=0x%x\n",
                    emscripten_get_now(), read(nativeTimerRate), read(0x79c170), read(frontTimerCounter), read(0x79c194), read(0x79c17c)));
        probeLoadingMode(app, cpu);
        stopLogicalLoading(app, cpu, "Loading configuration coordinator returned without reaching the phase 3 guard");
    }
    const auto* renderRoot = &app->getMemory<char>(0x7a2934);
    if (!win32::MemMap::containsRange(0x7a2934, 128) || !renderRoot[0] || !std::memchr(renderRoot, 0, 128))
        blocked(app, cpu, "original EA render directory");
    NFS_DIAGNOSTIC(std::printf("[frd-sfx-root] path=%s alternate5Before=0x%x\n", renderRoot, read(0x8b41b4)));
    // 4a34a5 calls this resource initializer before the track load at 4a34c2.
    call(app, cpu, 0x4d56f0);
    if (!read(0x8b41b4)) blocked(app, cpu, "original SFX initializer did not populate lin5");
    const bool worldInit = EM_ASM_INT({ return Module['worldInitProbe']; });
#endif
    // 4dbbe3 opens the track archive. The descriptor table and FRD arena are
    // created at 41d99e and 41da06 before collision loading in 41d960.
    NFS_DIAGNOSTIC(std::printf("[frd-input] modeFlags=0x%x trackVariant=%u\n", read(0x7a3a58), read(0x6fd4c4)));
    call(app, cpu, 0x41dbc0);
#ifdef SERVER_1B_FRD_SFX
    if (worldInit) {
        frdprobe::observeWorldInit(app, "before-horizon");
        // 4dbbf3 loads the horizon before 41d960 enters the track loader.
        cpu.eax = read(trackIndex);
        call(app, cpu, 0x478340);
        const auto red = read(0x55d148), green = read(0x55d14c), blue = read(0x55d150);
        NFS_DIAGNOSTIC(std::printf("[world-horizon] ambientPercent=%u,%u,%u night=%u weather=%u\n",
                    red, green, blue, read(0x6fd4c8), read(0x6fd4cc)));
        if (red != 100 || green != 100 || blue != 100)
            blocked(app, cpu, "Hometown ambient light was not loaded from the original horizon");
    }
    const auto preTrackTextures = textureApp.textureCount();
#endif
    call(app, cpu, 0x41dae0);
    call(app, cpu, 0x419b60);
    const auto archive = read(0x5dd850);
    const auto descriptors = read(0x5dd858);
    const auto arena = read(0x552dfc);
    if (!win32::MemMap::containsRange(archive, 16) ||
        !win32::MemMap::containsRange(descriptors, 44 * 2048) ||
        !win32::MemMap::containsRange(arena, 0x310000) || read(0x552e00) != 0)
        blocked(app, cpu, "native FRD prerequisites missing");
    const auto archiveBytes = read(archive + 4);
    const auto entries = read(archive + 8);
    NFS_DIAGNOSTIC(std::printf("[frd-archive-header] word0=0x%x word1=0x%x word2=0x%x\n", read(archive), archiveBytes, entries));
    if (read(archive) != 0x49504853 || archiveBytes != 1056304 || entries != 176 ||
        !win32::MemMap::containsRange(archive, archiveBytes))
        blocked(app, cpu, "decoded QFS archive or native SHPI directory");
    const bool sameArchive = EM_ASM_INT({ return Module['frdShpiCompare']($0, $1); },
                                      &app->getMemory<uint8_t>(archive), archiveBytes);
    if (!sameArchive) blocked(app, cpu, "decoded QFS bytes differ from the original archive");
    NFS_DIAGNOSTIC(std::printf("[frd-shpi] bytes=%u entries=%u nativeTransform=0x%x\n", archiveBytes, entries, read(0x567868)));
    NFS_DIAGNOSTIC(std::printf("[frd-prepared] qfs=0x%x descriptorBase=0x%x descriptorCapacity=2048 frdArena=0x%x arenaBytes=%u\n",
                archive, descriptors, arena, 0x310000u));
#endif

    // EAX and the path builder are the original 41da0b..41da15 callsite inputs.
    cpu.eax = 0x536d14;
    cpu.eax = call(app, cpu, 0x41d8a0);
    if (!win32::MemMap::containsRange(cpu.eax, 80)) blocked(app, cpu, "COL pathname mapping");
    NFS_DIAGNOSTIC(std::printf("[col-path] guest=0x%x path=%.80s\n", cpu.eax, &app->getMemory<char>(cpu.eax)));
    call(app, cpu, 0x41dcc0);
    EM_ASM({ Module['simhtsPhase']('inspect'); });
    if (read(0x55e88c) || read(0x5eff18)) blocked(app, cpu, "COL load cancelled or file still open");

    std::array<uint32_t, 3> bases{}, heaps{};
    for (size_t i = 0; i < bases.size(); ++i) {
        const auto [owner, length] = resources[i];
        const auto base = read(owner);
        if (base < 16 || !win32::MemMap::containsRange(base - 16, length + 16)
            || uint16_t(app->getMemory<uint16_t>(base - 16)) != 0x424d)
            blocked(app, cpu, "collision resource is missing or outside a live allocation");
        const auto* mapping = win32::MemMap::findBlock(base);
        if (!mapping) blocked(app, cpu, "collision resource has no live MemMap");
        const auto mappingBase = mapping->getBlockStart();
        NFS_DIAGNOSTIC(std::printf("[col-live] owner=0x%x range=[0x%x,0x%x) heap=[0x%x,0x%x) tag=0x424d\n",
                    owner, base, base + length, mappingBase, mappingBase + mapping->getBlockSize()));
        bases[i] = base;
        const auto heapIndex = uint16_t(app->getMemory<uint16_t>(base - 14)) & 0xf;
        heaps[i] = read(heapTable + 4 * heapIndex);
    }
    const std::array<uint32_t, 11> fields = {
        bases[0], read(0x552e14), read(0x5dd840), read(0x5dd844), read(0x5dd938),
        read(0x5dd93c), read(0x5dd948), read(0x5dd940), bases[1], read(0x552e4c), read(0x552e50),
    };
    EM_ASM({ Module['colInspect']($0, $1, $2, $3); },
           &app->getMemory<uint8_t>(bases[0]), &app->getMemory<uint8_t>(bases[1]),
           &app->getMemory<uint8_t>(bases[2]), fields.data());

#ifdef SERVER_1B_FRD_PROBE
    requireHeadless(app, cpu);
    EM_ASM({ Module['simhtsPhase']('frd'); });
#ifdef SERVER_1B_CPU_TEXTURES
#ifndef SERVER_1B_FRD_SFX
    auto& textureApp = *static_cast<frdprobe::CpuTextureApp*>(app);
    textureApp.startTextureLoading(cpu);
    constexpr size_t preTrackTextures = 0;
#endif
#endif
    call(app, cpu, 0x41dc60);
#ifdef SERVER_1B_CPU_TEXTURES
    textureApp.checkTextures(cpu, read(0x5dd858), entries, preTrackTextures);
    if (!EM_ASM_INT({ return Module['textureProbeOnly']; }))
#endif
    {
        call(app, cpu, 0x419c20);
        frdprobe::inspectTrackBlocks(app, cpu);
#ifdef SERVER_1B_FRD_SFX
        if (worldInit) {
            frdprobe::observeWorldInit(app, "after-frd");
            // 41a108/41a116 and 41da29/41da2e continue the original track load.
            call(app, cpu, 0x419750);
            if (read(0x7a3a58) & 2) call(app, cpu, 0x419870);
            cpu.eax = read(trackIndex);
            call(app, cpu, 0x470b90);
            call(app, cpu, 0x41d900);
            frdprobe::observeWorldInit(app, "after-track-initializers");
            if (EM_ASM_INT({ return Module['sessionInitProbe']; })) {
                const auto saved = cpu;
                finishTrackComponent(app, cpu);
                if (cpu.terminate || cpu.esp != saved.esp || cpu.efs != saved.efs || cpu.eax)
                    blocked(app, cpu, "native post-track continuation cancelled or did not return");
                frdprobe::observeWorldInit(app, "after-track-continuation");
                if (!loadRaceCars(app, cpu) || cpu.terminate || cpu.esp != saved.esp || cpu.efs != saved.efs)
                    blocked(app, cpu, "original car loading stopped before its normal return");
                frdprobe::observeWorldInit(app, "after-car-loading");
                const bool ready = requestWorldInitialization(app, cpu);
                if (cpu.terminate || cpu.esp != saved.esp || cpu.efs != saved.efs)
                    blocked(app, cpu, "native loading completion frame");
                if (ready) {
                    call(app, cpu, 0x4c62a0);
                    frdprobe::observeWorldInit(app, "after-world-initialization");
                } else {
                    // The original caller would retry without a Loading frontend.
                    NFS_DIAGNOSTIC(std::printf("[session-world-boundary] site=0x4a3529 progress=%u loadingFrontend=0x%x cancel=%u\n",
                                cpu.eax, read(0x79f288), read(0x55e88c)));
                    worldInitBlocked = true;
                }
                cpu = saved;
            }
        }
#endif
    }
#endif

    // Owner cleanup calls in the order at 41da84 / 41da8e.
    EM_ASM({ Module['simhtsPhase']('free'); });
#ifdef SERVER_1B_FRD_PROBE
    call(app, cpu, 0x419b90);
    if (read(0x552dfc) || read(0x552e00)) blocked(app, cpu, "original FRD arena cleanup");
#endif
    call(app, cpu, 0x41e3b0);
    call(app, cpu, 0x41de10);
#ifdef SERVER_1B_FRD_PROBE
    call(app, cpu, 0x41db00);
    if (read(0x5dd858)) blocked(app, cpu, "original descriptor arena cleanup");
#ifdef SERVER_1B_CPU_TEXTURES
#ifdef SERVER_1B_FRD_SFX
    call(app, cpu, 0x4d5c40);
    textureApp.checkTextureRelease(cpu);
#else
    textureApp.finishTextureLoading(cpu);
#endif
#endif
#endif
    for (size_t i = 0; i < bases.size(); ++i) {
        const auto [owner, length] = resources[i];
        const auto block = coveringFreeBlock(*app, heaps[i], bases[i], length);
        NFS_DIAGNOSTIC(std::printf("[col-freed] owner=0x%x slot=%u freeHeader=0x%x capacity=%u\n",
                    owner, read(owner), block, block ? read(block + 4) : 0));
        if (read(owner) || !block)
            blocked(app, cpu, "original collision cleanup did not retire allocation");
    }
}
#else
void loadResource(win32::WinApplication* app, x86::CPU& cpu)
{
    EM_ASM({ Module['simhtsPhase']('load'); });
    const auto result = call(app, cpu, 0x41e2f0);
    const uint32_t payload = app->getMemory<uint32_t>(payloadSlot);
    EM_ASM({ Module['simhtsPhase']('inspect'); });
    if (payload < 16 || payload != result || !win32::MemMap::containsRange(payload - 16, bytes + 16))
        blocked(app, cpu, "simhts allocation missing or out of range");

    const auto* mapping = win32::MemMap::findBlock(payload);
    if (!mapping) blocked(app, cpu, "simhts payload has no live MemMap");
    const uint32_t mappingBase = mapping->getBlockStart();
    const uint32_t mappingSize = mapping->getBlockSize();
    const uint32_t header = payload - 16;
    const uint16_t allocated = app->getMemory<uint16_t>(header);
    auto* data = &app->getMemory<uint8_t>(payload);
    const int equal = EM_ASM_INT({ return Module['simhtsCompare']($0, $1); }, data, bytes);
    NFS_DIAGNOSTIC(std::printf("[simhts-live] slot=0x%x payload=[0x%x,0x%x) bytes=%u mapping=[0x%x,0x%x) heapTag=0x%x equal=%d\n",
                payloadSlot, payload, payload + bytes, bytes, mappingBase, mappingBase + mappingSize, allocated, equal));
    if (allocated != 0x424d || !equal) blocked(app, cpu, "EA heap header or payload bytes");

    EM_ASM({ Module['simhtsPhase']('free'); });
    call(app, cpu, 0x41e340);
    const bool heapMapped = win32::MemMap::containsRange(header, 16);
    const uint16_t freeTag = heapMapped ? uint16_t(app->getMemory<uint16_t>(header)) : 0;
    const uint32_t slot = app->getMemory<uint32_t>(payloadSlot);
    NFS_DIAGNOSTIC(std::printf("[simhts-freed] slot=0x%x heapStillMapped=%d oldHeaderTag=0x%x\n", slot, heapMapped, freeTag));
    if (slot || (heapMapped && freeTag != 0x4246)) blocked(app, cpu, "EA release did not retire the allocation");
}
#endif

void run(win32::WinApplication* app, x86::CPU& cpu)
{
    const auto harness = cpu;
    requireHeadless(app, cpu);
    NFS_DIAGNOSTIC(std::puts("[simhts-crt] 5158a0..5158e4 original initializer prefix, frame held until component returns"));
    std::fflush(stdout);
    enterSimhtsCrt(app, cpu);
    if (cpu.terminate || !uint32_t(app->getMemory<uint32_t>(0x9f642c)))
        blocked(app, cpu, "EA CRT thread data");

    // Original pathname, INI, I/O and heap initialization siblings in caller order.
    for (const uint32_t pc : {0x4a6e10, 0x4a6e68, 0x4a6ec4, 0x4b5580, 0x4df740, 0x4f92d0})
        call(app, cpu, pc);
    if (!uint32_t(app->getMemory<uint32_t>(heapTable))) blocked(app, cpu, "EA heap table not initialized");
    if (uint32_t(app->getMemory<uint32_t>(payloadSlot))) blocked(app, cpu, "unexpected existing simhts allocation");
    requireHeadless(app, cpu);

#ifdef SERVER_1B_LIVE_IPX
    if (liveIpxMode) {
        probeNativeCreate(app, cpu);
        cpu = harness;
        cpu.esp += 4;
        return;
    }
#endif
#ifdef SERVER_1B_FRD_SFX
    if (EM_ASM_INT({ return Module['loadingFrontendProbe']; })) {
        // Original GetModuleHandleA caller, followed by EA's genuine window
        // bootstrap with the 640x480 popup arguments of its 0x5246ef caller.
        initializeLoadingModule(app, cpu);
        if (!uint32_t(app->getMemory<uint32_t>(0x9f3d48))) blocked(app, cpu, "EA startup module handle");
        // 0x51762d calls initrow before the original graphics/window bootstrap.
        const uint32_t rowCapacity = app->getMemory<uint32_t>(0x56837c);
        if (rowCapacity != 0x3800 || app->getMemory<uint32_t>(0x568380))
            blocked(app, cpu, "unexpected EA row-table entry state");
        call(app, cpu, 0x509940);
        const uint32_t rowTable = app->getMemory<uint32_t>(0x568380);
        if (!rowTable || !win32::MemMap::containsRange(rowTable, rowCapacity * 4) ||
            app->getMemory<uint32_t>(rowTable) != rowCapacity - 2 ||
            app->getMemory<uint32_t>(rowTable + 4) ||
            app->getMemory<uint32_t>(0xa0a810) != rowTable + rowCapacity * 4)
            blocked(app, cpu, "EA initrow did not produce a valid row table");
        NFS_DIAGNOSTIC(std::printf("[loading-row-table] site=0x5099f3 capacity=%u range=[0x%x,0x%x)\n",
                    rowCapacity, rowTable, rowTable + rowCapacity * 4));
        cpu.eax = 640;
        cpu.edx = 480;
        cpu.ebx = 1;
        const auto hwnd = call(app, cpu, 0x4cd6c0);
        if (!hwnd || hwnd != uint32_t(app->getMemory<uint32_t>(frdprobe::logical::gameWindow)) ||
            !frdprobe::logical::lookup(app, hwnd))
            blocked(app, cpu, "EA window bootstrap did not publish a live logical HWND");
        requireHeadless(app, cpu);
    }
    if (EM_ASM_INT({ return Module['sessionInitProbe']; })) initializeCapturedScene(app, cpu);
    else
#endif
        // Recovered from the reference's start.dat route, built from the same index.
        app->getMemory<uint32_t>(trackIndex) = 0;
    NFS_DIAGNOSTIC(std::printf("[simhts-input] trackIndex=%u trackRoot=%.80s\n", uint32_t(app->getMemory<uint32_t>(trackIndex)),
                &app->getMemory<char>(trackPath)));
    loadResource(app, cpu);
    requireHeadless(app, cpu);
    EM_ASM({ Module['simhtsPhase']('done'); });
    cpu = harness;
    cpu.esp += 4;
}
}

#ifdef SERVER_1B_FRD_SFX
namespace {
void queryLoadingDesktopMetrics(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!win32::MemMap::containsRange(cpu.esp, 8))
        blocked(app, cpu, "unmapped GetSystemMetrics stack");
    const uint32_t index = app->getMemory<uint32_t>(cpu.esp + 4);
    if (index > 1) blocked(app, cpu, "GetSystemMetrics outside the verified desktop extent");
    using Metrics = decltype(&win32::user32::GetSystemMetrics);
    win32::Wrapper<Metrics, &win32::user32::GetSystemMetrics>::stdcall(app, cpu);
    NFS_DIAGNOSTIC(std::printf("[loading-desktop-metrics] index=%u value=%u\n", index, uint32_t(cpu.eax)));
}
}
void frdprobe::observeLoadingBitmaps(win32::WinApplication* app, const x86::CPU& cpu)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    loadingSlideTile = false;
    if (!win32::MemMap::containsRange(cpu.ebp + 0x6e, 16)) return;
    const auto read = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const std::array<uint32_t,2> bitmaps{read(cpu.ebp + 0x7a), read(cpu.ebp + 0x6e)};
    if (bitmaps[0] == bitmaps[1]) return;
    for (const auto bitmap : bitmaps)
        if (!bitmap || !win32::MemMap::containsRange(bitmap, 0x38) || read(bitmap) != liveBitmapTag) return;
    loadingSlideTile = true;
    if (loadingBitmaps == bitmaps) return;
    loadingBitmaps = bitmaps;
    NFS_DIAGNOSTIC(std::printf("[loading-bitmaps] site=0x494e73 tile=0x%x %ux%ux%u pitch=%u slide=0x%x %ux%ux%u pitch=%u\n",
                bitmaps[0], read(bitmaps[0]+4), read(bitmaps[0]+8), unsigned(app->getMemory<uint8_t>(bitmaps[0]+0x1c)),
                read(bitmaps[0]+0x28), bitmaps[1], read(bitmaps[1]+4), read(bitmaps[1]+8),
                unsigned(app->getMemory<uint8_t>(bitmaps[1]+0x1c)), read(bitmaps[1]+0x28)));
}

void frdprobe::finishLoadingSlideTile()
{
    loadingSlideTile = false;
}

void frdprobe::forgetLoadingBitmap(unsigned index)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    NFS_DIAGNOSTIC(std::printf("[loading-bitmap-native-release] index=%u address=0x%x\n", index, loadingBitmaps[index]));
    std::fflush(stdout);
    loadingBitmaps[index] = 0;
}

void frdprobe::observeLoadingPresentWait(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    const double now = emscripten_get_now();
    if (!presentWaitingSince) {
        presentWaitingSince = now;
        const uint32_t previous = app->getMemory<uint32_t>(0x56415c);
        NFS_DIAGNOSTIC(std::printf("[loading-present-wait] atMs=%.3f site=0x4d916b next=0x4c9860 previous=%u minimum=%u current=%u\n",
                    now, previous, previous + 2u, uint32_t(cpu.edx)));
    }
    if (now - presentWaitingSince > 1000)
        stopLogicalLoading(app, cpu, "EA Loading pageflip reached harness observation deadline");
}

void frdprobe::observeLoadingPresentReturn(win32::WinApplication* app, const x86::CPU& cpu)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    const double now = emscripten_get_now();
    NFS_DIAGNOSTIC(std::printf("[loading-present-return] pass=%u site=0x4d9172 atMs=%.3f previous=%u accepted=%u waitMs=%.3f\n",
                ++presentsWaited, now, uint32_t(app->getMemory<uint32_t>(0x56415c)), uint32_t(cpu.edx),
                presentWaitingSince ? now - presentWaitingSince : 0.));
    presentWaitingSince = 0;
}

#ifdef NFS_NETIPX17C_TRACE
extern "C" void __real__ZN5win3210pauseaudit8acquiredEdyj(double, uint64_t, uint32_t);
extern "C" void __wrap__ZN5win3210pauseaudit8acquiredEdyj(double elapsed, uint64_t owner, uint32_t entry)
{
    const auto thread = win32::pauseaudit::entry();
    if (thread == 0x48ed30)
        ipx17c::onTimerAcquired(elapsed, entry);
    else if (thread == 0x48eb90)
        ipx17c::onOtherVm(ipx17c::Stage::signalVm, ipx17c::lastSignalId, elapsed, entry);
    else if (ipx17c::fanoutCredit)
        ipx17c::onOtherVm(ipx17c::Stage::fanoutVm, ipx17c::fanoutCredit, elapsed, entry);
    __real__ZN5win3210pauseaudit8acquiredEdyj(elapsed, owner, entry);
}

extern "C" EMSCRIPTEN_KEEPALIVE const void* nfs_ipx17c_trace_data(unsigned stream)
{
    if (stream == 2) return ipx17c::queued.rows;
    return stream ? ipx17c::guest.rows : ipx17c::scheduler.rows;
}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_ipx17c_trace_count(unsigned stream)
{
    if (stream == 2) return ipx17c::queued.published.load(std::memory_order_acquire);
    return (stream ? ipx17c::guest.published : ipx17c::scheduler.published).load(std::memory_order_acquire);
}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_ipx17c_trace_omitted(unsigned stream)
{
    if (stream == 2) return ipx17c::queued.omitted.load(std::memory_order_relaxed);
    return (stream ? ipx17c::guest.omitted : ipx17c::scheduler.omitted).load(std::memory_order_relaxed);
}
#endif

#ifdef SERVER_1B_LIVE_IPX
extern "C" void __real__ZN5win327webperf8timerDueEdd(double, double);
extern "C" void __wrap__ZN5win327webperf8timerDueEdd(double at, double lateness)
{
    __real__ZN5win327webperf8timerDueEdd(at, lateness);
#ifdef NFS_NETIPX17C_TRACE
    ipx17c::onDispatch(at, lateness);
#endif
#else
extern "C" void __real__ZN5win327webperf8timerDueEd(double);
extern "C" void __wrap__ZN5win327webperf8timerDueEd(double at)
{
    __real__ZN5win327webperf8timerDueEd(at);
#endif
    if (loadingTimerTrace.load() && ++dispatchNumber <= 10)
        NFS_DIAGNOSTIC(std::printf("[loading-timer-dispatch] nth=%u atMs=%.3f thread=%llu\n", dispatchNumber, at,
                    static_cast<unsigned long long>(SDL_GetCurrentThreadID())));
}

void frdprobe::observeLoadingTimerEntry(win32::WinApplication* app, const x86::CPU& cpu, unsigned entry)
{
    if (!loadingTimerTrace.load()) return;
    const auto host = SDL_GetCurrentThreadID();
    if (entry == 0x48eb90 || host == loadingThread || dispatchNumber <= 10)
        NFS_DIAGNOSTIC(std::printf("[loading-timer-vm-entry] entry=0x%x atMs=%.3f thread=%llu contextHeld=%u delivery=%s nth=%u fs=0x%x\n",
                    entry, emscripten_get_now(), static_cast<unsigned long long>(host), app->executionContextHeld(cpu),
                    entry == 0x48eb90 ? "native-worker" : host == loadingThread ? "native-bootstrap" : "scheduler",
                    dispatchNumber, uint32_t(cpu.efs)));
}

void frdprobe::observeLoadingTimerWrite(win32::WinApplication* app, const x86::CPU& cpu)
{
    if (loadingTimerTrace.load() && ++timerWrites <= 10)
        NFS_DIAGNOSTIC(std::printf("[loading-timer-write] nth=%u site=0x48ebd8 atMs=%.3f thread=%llu contextHeld=%u value=%u\n",
                    timerWrites, emscripten_get_now(), static_cast<unsigned long long>(SDL_GetCurrentThreadID()),
                    app->executionContextHeld(cpu), uint32_t(app->getMemory<uint32_t>(frontTimerCounter))));
}

void frdprobe::observeLoadingTimerSignal(const x86::CPU& cpu)
{
#ifdef NFS_NETIPX17C_TRACE
    ipx17c::onSignalSet(cpu.edx);
#endif
    if (loadingTimerTrace.load() && dispatchNumber && dispatchNumber <= 10)
        NFS_DIAGNOSTIC(std::printf("[loading-timer-signal] nth=%u site=0x48ee00 atMs=%.3f event=0x%x\n",
                    dispatchNumber, emscripten_get_now(), uint32_t(cpu.edx)));
}

void frdprobe::observeLoadingInputQueue(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    const auto read = [&](uint32_t slot) { return uint32_t(app->getMemory<uint32_t>(slot)); };
    const uint32_t critical = win32::MemMap::containsRange(cpu.esp, 4) ? read(cpu.esp) : 0;
    NFS_DIAGNOSTIC(std::printf("[loading-input-queue] site=0x4cc986 slot=0x7f7478 object=0x%x capacity=%u read=%u write=%u\n",
                critical, read(0x7f7480), read(0x7f7474), read(0x7f747c)));
    if (!critical) stopLogicalLoading(app, cpu, "EA Loading input queue lacks its native critical section");
}

void frdprobe::observeLoadingBarrier3(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    const uint32_t session = app->getMemory<uint32_t>(0x7a22e0);
    const uint16_t host = app->getMemory<uint16_t>(0x7a22da);
    NFS_DIAGNOSTIC(std::printf("[loading-barrier-frontier] site=0x4c5f05 timeout=%u phase=%u session=%u host=%u\n",
                uint32_t(cpu.eax), uint32_t(cpu.edx), session, unsigned(host)));
    if (session || host || cpu.eax != 90 || cpu.edx != 3 || !win32::MemMap::containsRange(cpu.ebp + 0x7a, 4))
        stopLogicalLoading(app, cpu, "phase 3 reached outside the captured-roster harness contract");
    // On this branch 0x4c5ec2 allocated the temporary. Use the original
    // destructor from 0x4c6024 before abandoning the native frame.
    constexpr uint32_t bytes = 0x6c0;
    const uint32_t temporary = app->getMemory<uint32_t>(cpu.ebp + 0x7a);
    if (temporary < 16 || !win32::MemMap::containsRange(temporary - 16, bytes + 16) ||
        app->getMemory<uint16_t>(temporary - 16) != 0x424d)
        stopLogicalLoading(app, cpu, "phase 3 temporary allocation was missing");
    const auto saved = cpu;
    cpu.eax = temporary;
    const auto released = call(app, cpu, 0x4e1890);
    const uint32_t heap = app->getMemory<uint32_t>(heapTable);
    if (!released || !coveringFreeBlock(*app, heap, temporary, bytes))
        stopLogicalLoading(app, cpu, "phase 3 temporary allocation did not retire");
    NFS_DIAGNOSTIC(std::printf("[loading-barrier-temporary-released] bytes=%u address=0x%x\n", bytes, temporary));
    cpu = saved;
    stopLogicalLoading(app, cpu, "EA phase 3 requires a live peer pair; this fixture provides only captured roster inputs");
}

void frdprobe::checkLoadingWindowStyle(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    if (!win32::MemMap::containsRange(cpu.esp, 8) || !win32::MemMap::containsRange(cpu.ebp - 16, 16))
        blocked(app, cpu, "unmapped Loading window-style call");
    const auto read = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const uint32_t hwnd = read(cpu.esp);
    const auto* window = logical::lookup(app, hwnd);
    if (!window || hwnd != read(logical::gameWindow) || read(cpu.esp + 4) != logical::styleIndex)
        blocked(app, cpu, "Loading style request lacks the original live logical game window");
    NFS_DIAGNOSTIC(std::printf("[logical-window-consume] site=0x4cdb33 hwnd=0x%x index=%d style=0x%x rect=%d,%d,%d,%d\n",
                hwnd, int32_t(read(cpu.esp + 4)), window->style,
                int32_t(read(cpu.ebp - 16)), int32_t(read(cpu.ebp - 12)),
                int32_t(read(cpu.ebp - 8)), int32_t(read(cpu.ebp - 4))));
}

void frdprobe::observeLogicalHandle(win32::WinApplication* app, x86::CPU& cpu)
{
    const uint32_t hwnd = app->getMemory<uint32_t>(logical::gameWindow);
    if (!logical::lookup(app, hwnd)) return;
    if (hwnd != cpu.ebx)
        blocked(app, cpu, "native HWND store did not publish the CreateWindowExA resource");
    NFS_DIAGNOSTIC(std::printf("[logical-window-published] site=0x4cd51a slot=0x9f3d24 hwnd=0x%x\n", hwnd));
}

void frdprobe::observeLogicalGeometry(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!EM_ASM_INT({ return Module['loadingFrontendProbe']; })) return;
    const auto read = [&](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const uint32_t hwnd = read(logical::gameWindow);
    const auto* window = logical::lookup(app, hwnd);
    if (!window || read(0x9f38e4) != uint32_t(window->w) || read(0x9f38e8) != uint32_t(window->h) ||
        read(0x9f3d34) != uint32_t(window->x) || read(0x9f3d38) != uint32_t(window->y))
        blocked(app, cpu, "native geometry does not match the logical client");
    NFS_DIAGNOSTIC(std::printf("[logical-window-ea-geometry] site=0x4cdbc7 hwnd=0x%x origin=%d,%d client=%ux%u frontend=%u\n",
                hwnd, int32_t(read(0x9f3d34)), int32_t(read(0x9f3d38)), read(0x9f38e4), read(0x9f38e8), read(0x79f288)));
}

#endif

int runProbe()
{
    headless::started = emscripten_get_now();
    SDL_InitFlags services = SDL_INIT_EVENTS;
#ifdef SERVER_1B_NATIVE_RACE_INPUT
    if (nativeVirtualInputEnabled) services |= SDL_INIT_JOYSTICK;
#endif
#ifdef SERVER_1B_LIVE_IPX
    const bool useDummyDesktop = liveIpxMode >= 4;
    if (useDummyDesktop) {
        if (!SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE)) {
            std::fprintf(stderr, "[native-lobby-desktop] could not select SDL dummy\n");
            return 78;
        }
        services |= SDL_INIT_VIDEO;
    }
    if (liveIpxMode == nativeCpuThrashMode) {
        if (!SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, "dummy", SDL_HINT_OVERRIDE)) {
            std::fprintf(stderr, "[native-lobby-audio] could not select SDL dummy\n");
            return 78;
        }
        services |= SDL_INIT_AUDIO;
    }
#endif
    if (!SDL_Init(services)) {
        std::fprintf(stderr, "SDL startup: %s\n", SDL_GetError());
        return 78;
    }
#ifdef SERVER_1B_NATIVE_RACE_INPUT
    if (nativeVirtualInputEnabled && !server_1b_input::attach()) {
        std::fprintf(stderr, "[server-1b-input] virtual joystick unavailable: %s\n", SDL_GetError());
        SDL_Quit();
        return 78;
    }
#endif
    win32::File::setDataDirectory("/game/");
    win32::File::setCdDirectory("/game/");
    {
#ifdef SERVER_1B_LIVE_IPX
        std::optional<win32::Library> cpuThrash;
#endif
#ifdef SERVER_1B_CPU_TEXTURES
        frdprobe::CpuTextureApp app;
#else
        nfs3hp::Application app("nfs3.exe");
#endif
        installHeadlessBoundaries(app);
#ifdef SERVER_1B_LIVE_IPX
        if (liveIpxMode) {
            // Select the same per-app FIFO implementation as the web profile.
            app.enableFairExecutionAdmission();
            if (liveIpxMode == nativeCpuThrashMode)
                app.replaceMethod(0x400ab5, {"logical window desktop metrics", queryLoadingDesktopMetrics});
#ifndef SERVER_2A_AUTHORITY
            netipx1::install(app);
#endif
        }
        if (liveIpxMode >= 3) {
            x86::CPU cpu{};
            observeNativeStartup(&app, cpu);
            if (useDummyDesktop) {
                const auto display = SDL_GetPrimaryDisplay();
                const auto* mode = display ? SDL_GetDesktopDisplayMode(display) : nullptr;
                if (!mode) {
                    std::fprintf(stderr, "[native-lobby-desktop] no SDL dummy display mode: %s\n", SDL_GetError());
                    return 78;
                }
                NFS_DIAGNOSTIC(std::printf("[native-lobby-desktop] display=%u mode=%dx%d format=%s\n",
                            display, mode->w, mode->h, SDL_GetPixelFormatName(mode->format)));
                using Desktop = decltype(&win32::user32::GetDesktopWindow);
                app.replaceMethod(0x400ab1, {"original GetDesktopWindow on SDL dummy",
                    &win32::Wrapper<Desktop, &win32::user32::GetDesktopWindow>::stdcall});
                app.replaceMethod(0x400a00, {"observe original GetDeviceCaps on SDL dummy", nativeDesktopCaps});
                if (app.getMemory<uint32_t>(0x53458c) != 0x400a49)
                    blocked(&app, cpu, "unexpected native THRASH loader import");
                app.replaceMethod(0x400a49, {"observe original LoadLibraryA", observeNativeLibraryLoad});
                if (liveIpxMode == nativeCpuThrashMode) {
                    using DirectSoundCreate = decltype(&win32::dsound::DirectSoundCreate);
                    app.replaceMethod(0x400afe, {"original DirectSoundCreate on SDL dummy",
                        &win32::Wrapper<DirectSoundCreate, &win32::dsound::DirectSoundCreate>::stdcall});
                    cpuThrash.emplace(nativeCpuThrashLibrary);
                    app.registerNativeModule(*cpuThrash, stopAtNativeThrashExport);
                    if (!app.bindLibraryPath("drivers\\nglide\\voodoo2a.dll", nativeCpuThrashLibrary))
                        blocked(&app, cpu, "could not associate verified THRASH DLL with CPU module");
                    if (app.getMemory<uint32_t>(0x534558) != 0x400a3c)
                        blocked(&app, cpu, "unexpected native THRASH GetProcAddress import");
                    app.replaceMethod(0x400a3c, {"observe original GetProcAddress", observeNativeGetProc});
                    frdprobe::logical::bind(app);
#ifdef SERVER_IPX17A_ROLE_PROBE
                    if (ipx17a::lobbyEmptyGrace || ipx17a::expireRaceVacancy) {
                        for (const uint32_t import : {0x400a0fu, 0x400ad3u, 0x400b09u, 0x400b49u})
                            app.replaceMethod(import, {"observe original dedicated CreateThread", observeDedicatedThreadCreate});
                    }
#endif
                }
            }
            if (!nativeStartEnabled)
                app.replaceMethod(0x49acd0, {"native lobby probe stop before Start", stopBeforeStart});
        }
#endif
#ifdef SERVER_1B_FRD_SFX
        // The existing web Win32 implementation reports its virtual desktop
        // geometry without creating a window. Other USER32 imports stay blocked.
        if (EM_ASM_INT({ return Module['loadingFrontendProbe']; })) {
            app.replaceMethod(0x400ab5, {"Loading probe: original virtual desktop metrics", &queryLoadingDesktopMetrics});
            app.replaceMethod(0x400aba, {"Loading probe: stop at native error dialog", &stopLoadingAtNativeMessage});
            app.replaceMethod(0x400a7d, {"Loading probe: observe original timeSetEvent", &observeTimeSetEvent});
            app.replaceMethod(0x400a7c, {"Loading probe: observe original timeKillEvent", &observeTimeKillEvent});
            frdprobe::logical::bind(app);
        }
#endif
        app.registerMethod(component, {"isolated simhts resource component", &run});
#ifdef SERVER_3A_WORLD_FOOTPRINT
        server_3a::installPlatformObservers(&app);
#endif
#ifdef SERVER_1B_LIVE_IPX
        if (liveIpxMode >= 3) {
            NFS_DIAGNOSTIC(std::puts("[native-lobby-entry] Application::execute through native 0x4f7fa0"));
            app.execute();
#ifdef SERVER_IPX17A_ROLE_PROBE
            if (dedicatedRoomClosing) {
                NFS_DIAGNOSTIC(std::puts("[ipx17a-room-exit] guest-returned"));
                // The native session is gone. End this profile's transport
                // before joining its workers in WinApplication's destructor.
                const bool closing = MAIN_THREAD_EM_ASM_INT({
                    const close = Module['closeDedicatedIpxBridge'];
                    if (typeof close !== 'function') return 0;
                    close();
                    return 1;
                });
                if (!closing) {
                    std::fputs("[ipx17a-room-exit] missing isolated bridge shutdown\n", stderr);
                    std::abort();
                }
                joinDedicatedReceivers(app);
            }
#endif
        } else
#endif
        {
            x86::CPU cpu{};
            app.runThread(cpu, component);
        }
    }
#ifdef SERVER_IPX17A_ROLE_PROBE
    if (dedicatedRoomClosing) NFS_DIAGNOSTIC(std::puts("[ipx17a-room-exit] application-destroyed"));
#endif
    headless::counters();
    SDL_Quit();
#ifdef SERVER_IPX17A_ROLE_PROBE
    if (dedicatedRoomClosing) NFS_DIAGNOSTIC(std::puts("[ipx17a-room-exit] sdl-finished"));
#endif
#ifdef SERVER_1B_LIVE_IPX
    if (liveIpxMode) return 0;
#endif
#ifdef SERVER_1B_FRD_SFX
    if (worldInitBlocked) return 78;
#endif
    if (headless::worldUpdates || headless::timerCallbacks || headless::controls) return 78;
    NFS_DIAGNOSTIC(std::puts("SIMHTS-COMPONENT-RETURNED"));
    return 0;
}

#ifdef SERVER_1B_LIVE_IPX
void observeVoiceNativeResults(win32::WinApplication*, const x86::CPU&, unsigned);

bool nativeLobbyBeforeSetup(win32::WinApplication* app, x86::CPU& cpu)
{
    if (liveIpxMode != nativeCpuThrashMode || !directNativeLobbyEnabled) return false;
    static thread_local bool bootstrapped = false;
    if (bootstrapped) {
#ifdef SERVER_IPX17A_ROLE_PROBE
        observeVoiceNativeResults(app, cpu, 0x4a3ec6);
        if (voiceRace && !voiceLobbyMayResume) {
            emitVoiceRoster(4, 0, VoiceRoster{}, 0);
            voiceRace = false;
        }
#endif
        observeNativeStartup(app, cpu);
        NFS_DIAGNOSTIC(std::printf("[native-frontend-return] site=0x4a3ec6 at=%.3f session=%u machines=%u dispatch=%u "
                    "mode=%u cancelled=%u\n",
                    emscripten_get_now(), uint32_t(app->getMemory<uint32_t>(0x7a22e0)),
                    unsigned(app->getMemory<uint16_t>(0x7a2276)), uint32_t(cpu.eax),
                    uint32_t(app->getMemory<uint32_t>(0x6fd3b0)),
                    unsigned(app->getMemory<uint16_t>(0x7a22dc))));
        observeLobby(app);
        return false;
    }
    bootstrapped = true;
    directNativeLobby(app, cpu);
    return true;
}

#ifdef SERVER_IPX17A_ROLE_PROBE
void stopBeforeDedicatedCamera(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!ipx17a::testLoadWorld)
        return;
    const auto roster = ipx17a::raceRoster(app, cpu);
    if (!roster.players || int32_t(app->getMemory<uint32_t>(0x6fd4f4)) != -1)
        blocked(app, cpu, "dedicated Loading lost the local row or roster");
    frdprobe::observeWorldInit(app, "ipx17a-before-camera");
    observeNativeStartup(app, cpu);
    if (ipx17a::testNoLocalView)
        return;
    NFS_DIAGNOSTIC(std::puts("[ipx17a-loading-boundary] pc=4a3500 camera expects a local vehicle"));
    blocked(app, cpu, "dedicated Loading probe reached the local camera boundary");
}

void stopBeforeDedicatedRace(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!ipx17a::testNoLocalView)
        return;
    if (!ipx17a::omitDedicatedPresentation(app, cpu))
        blocked(app, cpu, "dedicated view probe lost the local row or roster");
    frdprobe::observeWorldInit(app, "ipx17a-before-race");
    observeNativeStartup(app, cpu);
    NFS_DIAGNOSTIC(std::puts("[ipx17a-before-race] pc=4a352b before the native race entry"));
    if (ipx17a::testRacePrefix)
        return;
    blocked(app, cpu, "dedicated view probe reached the native race entry");
}

#ifdef NFS_NETIPX_TOUCH_ROOM_AI
// Only the native retirement boundary and the pause coordinator use this flag.
static bool creatorQuitResumePending = false;
#endif

void observeDedicatedVoiceRetirement(win32::WinApplication* app, const x86::CPU& cpu)
{
    // The native 49ecb0 call returned and 49eca1 changed the gate from 2 to 1.
    // The race can be paused, and its live roster can change, at this boundary.
    // Identify the cleared machine using the copy taken at accepted Start.
    const unsigned machine = cpu.edx;
    if (!voiceRace || !app->executionContextHeld(cpu) || machine == 0 || machine > voiceRaceCount ||
        app->getMemory<uint16_t>(ipx16b::gates + 2 * machine) != 1)
        return;
    const uint32_t record = app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * machine);
    if (record < ipx16b::peerRecords ||
        (record - ipx16b::peerRecords) % ipx16b::peerRecordSize ||
        (record - ipx16b::peerRecords) / ipx16b::peerRecordSize >= ipx16b::remoteCapacity ||
        !win32::MemMap::containsRange(record, ipx16b::peerRecordSize) ||
        app->getMemory<uint32_t>(record + 16) || app->getMemory<uint32_t>(record + 36))
        return;
    auto peer = startVoiceRoster[machine - 1];
#ifdef NFS_NETIPX_TOUCH_ROOM_AI
    const auto remaining = uint32_t(app->getMemory<uint32_t>(0x7a01e0));
    if (requestedRoomOwner && lobbyTrafficEnabled && remaining &&
        ipx17a::useHostCommandClock(app, cpu) && ipx17a::hostClock.goAt &&
        app->getMemory<uint32_t>(0x6fd3b8) == 0 && app->getMemory<uint32_t>(0x6fd520) &&
        app->getMemory<uint32_t>(0x7d36a0) == 1 && !app->getMemory<uint32_t>(0x7d369c)) {
        const auto owner = voicePeer(*requestedRoomOwner);
        if (peer.high == owner.high && peer.low == owner.low) {
            creatorQuitResumePending = true;
            NFS_DIAGNOSTIC(std::printf("[touch-room-creator-quit] pc=49eca8 machine=%u peers=%u\n", machine, remaining));
        }
    }
#endif
    peer.role = 0;
    emitVoiceRoster(5, 0, VoiceRoster{peer}, 1);
}

#define VOICE_LIVE_POSITIONS
void traceVoicePositions(win32::WinApplication* app, const ipx17a::RaceRoster& roster,
                         const VoiceRoster& peers,
                         const std::array<unsigned, ipx16b::playerCapacity>& machines,
                         unsigned count, double measuredAt)
{
#ifndef VOICE_LIVE_POSITIONS
    // Diagnostic build only. This is reached at the owned native tick return.
    static unsigned remainingSamples = 96;
    if (!remainingSamples || !count) return;
    --remainingSamples;
#endif
    const auto tick = app->getMemory<uint32_t>(0x7d3684);
    const unsigned total = app->getMemory<uint32_t>(0x6fd510);
    if (total < roster.players || total > ipx17d::capacity ||
        !win32::MemMap::containsRange(ipx17d::liveAllCars, total * 4))
        return;

    std::array<uint32_t, ipx16b::playerCapacity> cars{};
    std::array<bool, ipx16b::playerCapacity> ambiguous{};
    for (unsigned index = 0; index < total; ++index) {
        const uint32_t car = app->getMemory<uint32_t>(ipx17d::liveAllCars + 4 * index);
        if (!win32::MemMap::containsRange(car, 0x224) ||
            app->getMemory<uint32_t>(car + 0x1f0) != index)
            continue;
        const uint32_t config = app->getMemory<uint32_t>(car + 0x220);
        if (config < ipx17d::liveConfig ||
            (config - ipx17d::liveConfig) % ipx17d::configStride)
            continue;
        const unsigned row = (config - ipx17d::liveConfig) / ipx17d::configStride;
        if (row >= roster.players) continue;
        ambiguous[row] |= cars[row] != 0;
        cars[row] = car;
    }

#ifdef VOICE_LIVE_POSITIONS
    struct Position {
        VoicePeer peer;
        float x, y, z;
    };
    std::array<Position, ipx16b::playerCapacity> positions{};
    unsigned valid = 0;
#endif
    for (unsigned i = 0; i < count; ++i) {
        const int row = roster.rowFor(uint16_t(machines[i]));
        if (row < 0 || ambiguous[row] || !cars[row]) continue;
        const uint32_t car = cars[row];
        const double x = app->getMemory<float>(car + 0x98);
        const double y = app->getMemory<float>(car + 0x9c);
        const double z = app->getMemory<float>(car + 0xa0);
#ifdef VOICE_LIVE_POSITIONS
        if (std::isfinite(x) && std::isfinite(y) && std::isfinite(z))
            positions[valid++] = {peers[i], float(x), float(y), float(z)};
#else
        // Copy scalars; formatting and logging run on the Node main thread.
        MAIN_THREAD_ASYNC_EM_ASM({
            if (!Number.isFinite($6) || !Number.isFinite($7) || !Number.isFinite($8)) return;
            const node = ($4 >>> 0).toString(16).padStart(8, '0') +
                         ($5 >>> 0).toString(16).padStart(4, '0');
            console.log('[voice-position] ' + JSON.stringify({
              tick: $0 >>> 0, measuredAt: $1, publishedAt: performance.timeOrigin + performance.now(),
              machine: $2, row: $3, node, x: $6, y: $7, z: $8
            }));
        }, uint32_t(tick), measuredAt, machines[i], row, peers[i].high, unsigned(peers[i].low), x, y, z);
#endif
    }
#ifdef VOICE_LIVE_POSITIONS
    // Snapshots are queued outside the simulation. The dedicated Node process
    // assembles each batch from copied values before handing it to the relay.
    static unsigned seq = 0;
    ++seq;
    MAIN_THREAD_ASYNC_EM_ASM({ Module['beginVoicePositions']?.($0, $1, $2, $3); },
                           seq, uint32_t(tick), measuredAt, valid);
    for (unsigned i = 0; i < valid; ++i) {
        const auto& p = positions[i];
        MAIN_THREAD_ASYNC_EM_ASM({ Module['appendVoicePosition']?.($0, $1, $2, $3, $4, $5); },
                               seq, p.peer.high, unsigned(p.peer.low), double(p.x), double(p.y), double(p.z));
    }
#endif
}

#undef VOICE_LIVE_POSITIONS

void publishConversionVoiceRoles() {
#if NFS_CONVERSION_ROOM
    if (!voiceConversion || !conversion_asset_trial::roomConversionGrid ||
        !conversion_asset_trial::raceRules.generation()) return;
    auto rows = startVoiceRoster;
    auto roles = publishedVoiceRoles;
    for (unsigned i = 0; i < voiceRaceCount; ++i) {
        const auto* driver = conversion_asset_trial::raceRules.entry(voiceOrdinalByMachine[i]);
        if (driver)
            roles[i] = driver->role == conversion::Role::Police ||
                driver->role == conversion::Role::LeftPolice ? 2 : 1;
        rows[i].role = roles[i];
    }
    if (roles == publishedVoiceRoles) return;
    publishedVoiceRoles = roles;
    emitVoiceRoster(6, 2, rows, voiceRaceCount);
#endif
}

void observeDedicatedVoicePresence(win32::WinApplication* app, const x86::CPU& cpu)
{
    if (!voiceRace || !app->executionContextHeld(cpu) || !ipx17a::useHostCommandClock(app, cpu) ||
        !app->getMemory<uint32_t>(0x7d3680) || app->getMemory<uint32_t>(0x7d369c) ||
        app->getMemory<uint32_t>(0x56010c))
        return;
    publishConversionVoiceRoles();
    const double now = emscripten_get_now();
    if (now < nextVoicePresence) return;
    nextVoicePresence = now + 300;
    const auto roster = ipx17a::raceRoster(app, cpu);
    if (!roster.players) return;
    VoiceRoster rows{};
    std::array<unsigned, ipx16b::playerCapacity> machines{};
    unsigned count = 0;
    for (unsigned i = 0; i < roster.players; ++i) {
        const auto machine = roster.machineByRow[i];
        if (machine == 0 || machine >= ipx16b::machines) return;
        if (app->getMemory<uint16_t>(ipx16b::gates + 2 * machine)) continue;
        const uint32_t record = app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * machine);
        if (record < ipx16b::peerRecords ||
            (record - ipx16b::peerRecords) % ipx16b::peerRecordSize ||
            (record - ipx16b::peerRecords) / ipx16b::peerRecordSize >= ipx16b::remoteCapacity ||
            !win32::MemMap::containsRange(record, ipx16b::peerRecordSize) ||
            !app->getMemory<uint32_t>(record + 36))
            continue;
        std::array<uint8_t, 6> node{};
        for (unsigned j = 0; j < node.size(); ++j) node[j] = app->getMemory<uint8_t>(record + 0x38 + j);
        machines[count] = machine;
        rows[count++] = voicePeer(node);
    }
    traceVoicePositions(app, roster, rows, machines, count, now);
    emitVoiceRoster(3, 0, rows, count);
}

#ifdef NFS_NETIPX_TOUCH_ROOM_AI
void continueAfterCreatorQuit(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!creatorQuitResumePending) return;
    creatorQuitResumePending = false;
    const auto remaining = uint32_t(app->getMemory<uint32_t>(0x7a01e0));
    if (cpu.eax == 0 && remaining && app->getMemory<uint32_t>(0x7d36a0) == 1 &&
        !app->getMemory<uint32_t>(0x7d369c)) {
        // Action 1 goes through EA's Continue (9, then 1) barriers and its
        // own pause clear. The normal vacancy path owns the zero-peer case.
        cpu.eax = 1;
        NFS_DIAGNOSTIC(std::printf("[touch-room-creator-quit-continue] pc=4c4c0c peers=%u\n", remaining));
    }
}
#endif

bool supplyCreatorRoomPause(win32::WinApplication* app, x86::CPU& cpu)
{
    return supplyCreatorPauseAction(app, cpu);
}

void creatorRoomCloseBoundary(win32::WinApplication* app, x86::CPU& cpu, unsigned pc)
{
    if (!creatorEndDispatched) return;
    char stage[16];
    std::snprintf(stage, sizeof(stage), "pc=%06x", pc);
    observeCreatorEndClose(app, stage);
    if (pc == 0x4a6616) disconnectCreatorRoomPeers(app, cpu);
}

void stopDedicatedRacePrefix(win32::WinApplication* app, x86::CPU& cpu, uint32_t pc)
{
    if (!ipx17a::testRacePrefix || !app->executionContextHeld(cpu) ||
        app->getMemory<uint16_t>(0x7a2278) != 0 || int32_t(app->getMemory<uint32_t>(0x6fd4f4)) != -1)
        return;
    if (pc == 0x4c51e5 && int32_t(cpu.edx) != -1)
        return;
    if (pc == 0x4c638f) {
        frdprobe::observeWorldInit(app, "ipx17a-before-sync-panel");
        observeNativeStartup(app, cpu);
        if (ipx17a::testRaceSync && ipx17a::omitDedicatedPresentation(app, cpu))
            return;
    } else if (pc == 0x4c64cd) {
        frdprobe::observeWorldInit(app, "ipx17a-after-barrier6");
        observeNativeStartup(app, cpu);
    }
    if (ipx17a::testCreditBoundary && pc != 0x4c638f) {
        if (ipx17a::testActiveRace) {
            if (pc == 0x4c51ca || ((pc == 0x4c60f6 || pc == 0x4c6253) &&
                                   ipx17a::useHostCommandClock(app, cpu)))
                return;
        }
        const auto word = [app](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
        NFS_DIAGNOSTIC(std::printf("[ipx17a-credit-boundary] pc=%06x at=%.3f fs=%x localRow=-1 phaseHold=%u"
                    " stopFlag=%u credit=%u consumed=%u slot0Cursor=%u slot1Cursor=%u limit=%u"
                    " sample=%u raceTick=%u lead=%u remoteHint=%d\n",
                    pc, emscripten_get_now(), uint32_t(cpu.efs), word(0x56010c), word(0x560108),
                    word(0x560104), word(0x7d5714), word(ipx16b::slotCursors),
                    word(ipx16b::slotCursors + 4), word(0x7d573c), word(0x79c4ac), word(0x7d3684),
                    word(0x7d5738), int(app->getMemory<int8_t>(0x7d5740))));
        if ((pc == 0x4c64cd || pc == 0x4c4e40) && ipx17a::omitDedicatedPresentation(app, cpu))
            return;
        if (ipx17a::testCommandClock && (pc == 0x4c51ca ||
                (pc == 0x4c60f6 && ipx17a::useHostCommandClock(app, cpu))))
            return;
        if (ipx17a::testCommandReceive && pc == 0x4c6253 && ipx17a::useHostCommandClock(app, cpu))
            return;
    }
    NFS_DIAGNOSTIC(std::printf("[ipx17a-race-prefix-stop] pc=%06x localRow=%d raceTick=%u sample=%u\n", pc,
                int32_t(app->getMemory<uint32_t>(0x6fd4f4)),
                uint32_t(app->getMemory<uint32_t>(0x7d3684)),
                uint32_t(app->getMemory<uint32_t>(0x79c4ac))));
    blocked(app, cpu, "dedicated race prefix reached a guarded boundary");
}
#endif

#ifdef SERVER_IPX17A_ROLE_PROBE
void observeCustomTrackResult(win32::WinApplication* app, const x86::CPU& cpu)
{
    const auto word = [app](uint32_t address) { return uint32_t(app->getMemory<uint32_t>(address)); };
    const auto projection = custom_event::roomTrackProjection.load(std::memory_order_acquire);
    if (eventResultRow < 0 || eventResultObserved || !voiceRace || !eventResultRoster.players ||
        !app->executionContextHeld(cpu) || cpu.terminate || !ipx17a::hostClock.goAt ||
        creatorEndDispatched || voiceResultsProbeRequested || ipx17a::hostClock.expiryActionDispatched ||
        word(0x6fd3b8) != 0 || word(0x7d36b4) != 0 || !word(0x7d369c))
        return;

    constexpr uint32_t sortedRows = 0x5595d8;
    const unsigned count = word(0x677d30), laps = word(0x6fd4b4);
    // 455c10 sorts group zero into 16 WORD rows. Summary33 separately
    // checks the retained native roster before entering its barrier.
    static_assert(ipx16b::playerCapacity == 16);
    if (count < eventResultRoster.players || count > ipx16b::playerCapacity || !laps ||
        !win32::MemMap::containsRange(sortedRows, 2 * count) ||
        !win32::MemMap::containsRange(ipx17d::liveAllCars, 4 * count))
        return;

    struct Result {
        unsigned machine, position, laps, time;
        bool finished;
    };
    std::array<Result, ipx16b::playerCapacity> results{};
    std::array<bool, ipx16b::playerCapacity> seen{};
    unsigned players = 0, finishers = 0;
    for (unsigned position = 0; position < count; ++position) {
        const unsigned slot = app->getMemory<uint16_t>(sortedRows + 2 * position);
        if (slot >= count || seen[slot]) return;
        seen[slot] = true;
        if (slot >= eventResultRoster.players) continue;
        const auto car = word(ipx17d::liveAllCars + 4 * slot);
        if (!win32::MemMap::containsRange(car, 0x2c8) || word(car + 0x1f0) != slot ||
            word(car + 0x220) != ipx17d::liveConfig + ipx17d::configStride * slot)
            return;
        const unsigned completed = word(car + 0x234), time = word(car + 0x228);
        const bool finished = word(car + 0x2c4) == 3 && completed == laps && time != 0;
        finishers += finished;
        results[players++] = {eventResultRoster.machineByRow[slot], position + 1, completed, time, finished};
    }
    if (players != eventResultRoster.players || !finishers) return;
    eventResultObserved = true;
    for (unsigned i = 0; i < players; ++i) {
        const auto& result = results[i];
        NFS_DIAGNOSTIC(std::fprintf(stderr,
                     "[custom-event-native-result] addon=%d machine=%u position=%u laps=%u time=%u finished=%u\n",
                     projection < 0 ? -1 : projection & 255, result.machine, result.position, result.laps, result.time,
                     unsigned(result.finished)));
    }
    if (finishers != players)
        return;
    MAIN_THREAD_ASYNC_EM_ASM({ Module.beginNativeTrackFinish?.($0, $1); }, eventResultRow, players);
    for (unsigned i = 0; i < players; ++i) {
        const auto& result = results[i];
        const auto& node = startVoiceRoster[result.machine - 1];
        MAIN_THREAD_ASYNC_EM_ASM({ Module.appendNativeTrackFinish?.($0, $1, $2, $3, $4); },
            node.high, unsigned(node.low), result.position, result.laps, result.time);
    }
    eventSeriesReturn = MAIN_THREAD_EM_ASM_INT({
        return Module.nativeTrackSeriesReturnsToLobby?.($0) ? 1 : 0;
    }, eventResultRow);
    const unsigned machines = app->getMemory<uint16_t>(0x7a2276);
    const unsigned connected = word(0x7a01e0);
    if (eventSeriesReturn) {
#if NFS_DIAGNOSTICS
        eventReturnTraceBudget = 16;
#endif
        NFS_DIAGNOSTIC(std::fprintf(stderr,
            "[custom-event-native-return] from=44e1ca machines=%u connected=%u players=%u hostRole=%u cancelled=%u\n",
            machines, connected, players, unsigned(app->getMemory<uint16_t>(0x7a22da)),
            unsigned(app->getMemory<uint16_t>(0x7a22dc))));
    }
    if (eventSeriesReturn && players >= 2 &&
        players <= frdprobe::nativeLobbyReturnCapacity &&
        connected == players && machines == players + 1) {
        // Use the existing native Results-to-lobby frontend for the dedicated
        // host after a verified natural finish with the full original roster.
        voiceResultsProbeRequested = true;
        frdprobe::resultsRoomPopulation = players;
    }
}
#endif

void observeVoiceNativeResults(win32::WinApplication* app, const x86::CPU& cpu, unsigned pc)
{
#if NFS_CONVERSION_ROOM
    // A Conversion can finish through a genuine fine without a classified
    // lap finisher. Arm the existing dedicated Results frontend before its
    // first draw, using the terminal Conversion outcome captured by EA.
    if (pc == 0x4a3ed7 && !voiceResultsProbeRequested && voiceRace && !cpu.terminate &&
        app->executionContextHeld(cpu) && conversion_asset_trial::raceSummary.generation &&
        conversion_asset_trial::raceSummary.outcome != conversion::Outcome::Running &&
        app->getMemory<uint32_t>(0x6fd3b8) == 3 && app->getMemory<uint32_t>(0x7d369c) &&
        app->getMemory<uint32_t>(0x7d36b4) == 0 && voiceRaceCount >= 2 &&
        voiceRaceCount <= frdprobe::nativeLobbyReturnCapacity &&
        netipx1::dedicatedRestartRoster(app, cpu, true) &&
        MAIN_THREAD_EM_ASM_INT({ return +Boolean(Module.hasConversionRoomPlan?.()); })) {
        voiceResultsProbeRequested = true;
        frdprobe::resultsRoomPopulation = voiceRaceCount;
        conversionResultsAwaitingCreator = true;
        NFS_DIAGNOSTIC(std::printf("[conversion-native-results] pc=4a3ed7 roster=%u attempt-complete=1\n", voiceRaceCount));
    }
#endif
    if (pc == 0x44e1ca) {
#ifdef SERVER_IPX17A_ROLE_PROBE
        observeCustomTrackResult(app, cpu);
#endif
        return;
    }
#if defined(SERVER_IPX17A_ROLE_PROBE) && NFS_DIAGNOSTICS
    if (eventSeriesReturn && eventReturnTraceBudget && app->executionContextHeld(cpu)) {
        --eventReturnTraceBudget;
        std::fprintf(stderr, "[custom-event-native-return] from=%06x requested=%u eax=%u session=%u machines=%u connected=%u hostRole=%u cancelled=%u\n",
            pc, unsigned(voiceResultsProbeRequested), uint32_t(cpu.eax), uint32_t(app->getMemory<uint32_t>(0x7a22e0)),
            unsigned(app->getMemory<uint16_t>(0x7a2276)), uint32_t(app->getMemory<uint32_t>(0x7a01e0)),
            unsigned(app->getMemory<uint16_t>(0x7a22da)), unsigned(app->getMemory<uint16_t>(0x7a22dc)));
    }
#endif
    if (!voiceResultsProbeRequested || !app->executionContextHeld(cpu)) return;
    if (pc == 0x4a3edc) voiceLobbyMayResume = voiceRace && cpu.eax == 11;
    NFS_DIAGNOSTIC(std::printf("[voice-results-probe] pc=%06x eax=%u edx=%u session=%u machines=%u connections=%u "
                "ended=%u reason=%u paused=%u at=%.3f\n", pc, uint32_t(cpu.eax), uint32_t(cpu.edx),
                uint32_t(app->getMemory<uint32_t>(0x7a22e0)),
                unsigned(app->getMemory<uint16_t>(0x7a2276)),
                uint32_t(app->getMemory<uint32_t>(0x7a01e0)),
                uint32_t(app->getMemory<uint32_t>(0x7d369c)),
                uint32_t(app->getMemory<uint32_t>(0x7d36b4)),
                uint32_t(app->getMemory<uint32_t>(0x7d36a0)), emscripten_get_now()));
}

#if NFS_CONVERSION_ROOM
bool allowDedicatedResultsReturn(win32::WinApplication* app, const x86::CPU& cpu)
{
    if (!conversionResultsAwaitingCreator) return true;
    std::deque<RoomRequest> pending;
    {
        const std::lock_guard<std::mutex> lock(roomRequestsLock);
        pending.swap(roomRequests);
    }
    for (const auto& request : pending) {
        const auto age = emscripten_get_now() - request.receivedAt;
        const bool accepted = request.op == returnToLobbyOp && requestedRoomOwner == request.node &&
            liveRaceMember(app, cpu, request.node) && age >= 0 && age <= 5000;
        replyRoomRequest(request, accepted ? 5 : 6);
        if (accepted) conversionResultsAwaitingCreator = false;
    }
    return !conversionResultsAwaitingCreator;
}
#endif

void restoreRetiredFrontendBatches(win32::WinApplication* app, x86::CPU& cpu)
{
    // Results has already reset THRASH. Retire the unowned font batches
    // and both UI batches to which 484070 binds the same menu texture.
    auto& textures = *static_cast<frdprobe::CpuTextureApp*>(app);
    for (const uint32_t batch : {0x7f74c0u, 0x81b4d0u, 0x749a38u, 0x700248u}) {
        if (!win32::MemMap::containsRange(batch, 0x24010))
            blocked(app, cpu, "unmapped retained frontend draw batch");
        const auto descriptor = uint32_t(app->getMemory<uint32_t>(batch));
        const bool glyphBatch = batch == 0x7f74c0 || batch == 0x81b4d0;
        // The texture arena can reuse a retired atlas address for another texture.
        if (!descriptor || (glyphBatch ? textures.ownsGlyphTextureDescriptor(descriptor)
                                       : textures.ownsTextureDescriptor(descriptor))) continue;

        const auto queued = uint32_t(app->getMemory<uint32_t>(batch + 0xc));
        const auto saved = cpu;
        cpu.eax = batch;
        cpu.edx = 0;
        call(app, cpu, 0x49bc80);
        cpu = saved;
        if (app->getMemory<uint32_t>(batch) || app->getMemory<uint32_t>(batch + 8) ||
            app->getMemory<uint32_t>(batch + 0xc))
            blocked(app, cpu, "native retained frontend batch initialization failed");
        NFS_DIAGNOSTIC(std::printf("[voice-results-batch-retired] batch=%x descriptor=%x queued=%u at=%.3f\n",
                    batch, descriptor, queued, emscripten_get_now()));
    }
}

bool resumeVoiceLobby(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!voiceLobbyMayResume) return false;
    voiceLobbyMayResume = false;
    const win32::Mutex* mutex = app->getMemory<win32::Mutex*>(cpu.efs + 8);
    win32::Mutex::AdmissionSnapshot vm;
    const bool frontend = mutex && mutex->tryAdmissionSnapshot(vm) &&
        vm.ownerEntry == 0x4f7fa0 && vm.depth == 1 && liveIpxMode == nativeCpuThrashMode &&
        directNativeLobbyEnabled;
    const auto population = frontend ? ipx17a::publishedLobbyPopulation(app, cpu) : std::nullopt;
    bool retained = voiceRace && population && *population == voiceRaceCount &&
        *population >= 2 && *population <= startVoiceRoster.size() && requestedRoomOwner;
    for (unsigned i = 0; retained && i < *population; ++i) {
        // publishedLobbyPopulation has checked the row, mapping and live handle
        // under this same VM lease. Compare value copies with the Start roster.
        const auto record = uint32_t(app->getMemory<uint32_t>(ipx16b::peerPointers + 4 * (i + 1)));
        std::array<uint8_t, 6> node{};
        for (unsigned j = 0; j < node.size(); ++j)
            node[j] = app->getMemory<uint8_t>(record + 0x38 + j);
        const auto address = voicePeer(node);
        retained = address.high == startVoiceRoster[i].high && address.low == startVoiceRoster[i].low;
    }
    NFS_DIAGNOSTIC(std::printf("[voice-results-resume] site=47328d retained=%u population=%d "
                "session=%u phase=%u roster=%u frontend=%u at=%.3f\n",
                unsigned(retained), population ? int(*population) : -1,
                uint32_t(app->getMemory<uint32_t>(0x7a22e0)), uint32_t(app->getMemory<uint32_t>(0x7a22e4)),
                unsigned(app->getMemory<uint8_t>(0x7a2214)), unsigned(frontend), emscripten_get_now()));
    voiceResultsProbeRequested = false;
    frdprobe::resultsRoomPopulation = 0;
    if (retained) {
        restoreRetiredFrontendBatches(app, cpu);
        // Results retires its textures in 44b90b. Restore the same unadorned
        // frontend that the native video startup selects at 4bc793 before a
        // dedicated Start draws its 49bab0 progress panel over that page.
        constexpr uint32_t unadornedFrontend = 0x559234;
        if (!app->getMemory<uint32_t>(unadornedFrontend)) {
            call(app, cpu, 0x44ba30);
            if (app->getMemory<uint32_t>(unadornedFrontend) != 1 ||
                ipx17a::publishedLobbyPopulation(app, cpu) != population)
                blocked(app, cpu, "dedicated frontend restoration changed the retained lobby");
            NFS_DIAGNOSTIC(std::printf("[voice-results-headless-frontend] entry=44ba30 at=%.3f\n", emscripten_get_now()));
        }
        // Use the original dedicated lobby poll while the session is still live.
        runNativeLobbyPoll(app, cpu);
        return true;
    }
    if (voiceRace) {
        emitVoiceRoster(4, 0, VoiceRoster{}, 0);
        voiceRace = false;
    }
    return false;
}


void observeNativeRaceExit(win32::WinApplication* app, x86::CPU& cpu)
{
#ifdef SERVER_IPX17A_ROLE_PROBE
#if NFS_DIAGNOSTICS
    const auto projection = custom_event::roomTrackProjection.load(std::memory_order_acquire);
    if (projection >= 0 && app->executionContextHeld(cpu)) {
        std::fprintf(stderr,
                     "[custom-event-native-exit] addon=%d next=%u reason=%u ended=%u session=%u humans=%u sorted=%u vacancy=%u\n",
                     projection & 255, uint32_t(cpu.eax), uint32_t(app->getMemory<uint32_t>(0x7d36b4)),
                     uint32_t(app->getMemory<uint32_t>(0x7d369c)), uint32_t(app->getMemory<uint32_t>(0x7a22e0)),
                     eventResultRoster.players, unsigned(eventResultObserved),
                     unsigned(ipx17a::hostClock.expiryActionDispatched));
    }
#endif
    if (ipx17a::observeLastRaceQuit && app->executionContextHeld(cpu)) {
        NFS_DIAGNOSTIC(std::printf("[ipx17a-native-race-exit] at=%.3f next=%u reason=%u ended=%u session=%u connections=%u\n",
                    emscripten_get_now(), uint32_t(cpu.eax), uint32_t(app->getMemory<uint32_t>(0x7d36b4)),
                    uint32_t(app->getMemory<uint32_t>(0x7d369c)), uint32_t(app->getMemory<uint32_t>(0x7a22e0)),
                    uint32_t(app->getMemory<uint32_t>(0x7a01e0))));
    }
    if (creatorEndDispatched) {
        const auto reason = app->getMemory<uint32_t>(0x7d36b4);
        if (!app->executionContextHeld(cpu) || cpu.eax != 11 || reason != 2 ||
            !app->getMemory<uint32_t>(0x7d369c))
            blocked(app, cpu, "unexpected native return after creator End");
        NFS_DIAGNOSTIC(std::puts("[ipx17d-native-room-end] returned=11 reason=2"));
        observeCreatorEndClose(app, "before-close");
        call(app, cpu, 0x4a65e0);
        observeCreatorEndClose(app, "after-close");
        call(app, cpu, 0x48ef50);
        observeCreatorEndClose(app, "after-timer-release");
        exitDedicatedFrontend(app, cpu);
        return;
    }
    if (ipx17a::hostClock.app == app && ipx17a::hostClock.expiryActionDispatched) {
        const bool result = ipx17a::controlledRaceResult;
        if (!ipx17a::expireRaceVacancy || !app->executionContextHeld(cpu) || cpu.eax != (result ? 12u : 10u) ||
            app->getMemory<uint32_t>(0x7d36b4) != (result ? 0u : 1u) || !app->getMemory<uint32_t>(0x7d369c) ||
            (result && !ipx17a::hostClock.controlledResultPublished) ||
            app->getMemory<uint32_t>(0x7a01e0) != 0)
            blocked(app, cpu, "unexpected native return after dedicated empty-room action");
        call(app, cpu, 0x4a65e0);
        call(app, cpu, 0x48ef50);
        exitDedicatedFrontend(app, cpu);
        return;
    }
#endif
    if (!nativeStartEnabled || !app->executionContextHeld(cpu)) return;
    NFS_DIAGNOSTIC(std::printf("[native-race-exit] site=0x4a3ef9 at=%.3f result=%u reason=%u ended=%u tick=%u\n",
                emscripten_get_now(), uint32_t(cpu.eax), uint32_t(app->getMemory<uint32_t>(0x7d36b4)),
                uint32_t(app->getMemory<uint32_t>(0x7d369c)), uint32_t(app->getMemory<uint32_t>(0x7d3684))));
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_live_ipx_start()
{
    bool enabled = nativeStartEnabled;
#ifdef SERVER_IPX17A_ROLE_PROBE
    enabled |= ipx17a::testStartBoundary;
#endif
    if (enabled) lobbyStart.store(true);
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_live_ipx_finish()
{
    lobbyStop.store(true);
}

#ifdef SERVER_2A_AUTHORITY
extern "C" EMSCRIPTEN_KEEPALIVE int nfs_server_2a_menu_text(unsigned letter)
{
    static constexpr char letters[] = "A\0B\0C\0D\0E\0F\0G\0H\0I\0J\0K\0L\0M\0"
                                      "N\0O\0P\0Q\0R\0S\0T\0U\0V\0W\0X\0Y\0Z";
    if (!nativeStartEnabled || letter < 'A' || letter > 'Z') return 0;
    SDL_Event event{};
    event.type = SDL_EVENT_TEXT_INPUT;
    event.text.text = letters + 2 * (letter - 'A');
    return SDL_PushEvent(&event);
}
#endif

#ifdef SERVER_1B_NATIVE_PAUSE_INPUT
extern "C" EMSCRIPTEN_KEEPALIVE int nfs_live_ipx_menu_key(unsigned key, bool down)
{
#ifdef SERVER_2A_AUTHORITY
    if (!nativeStartEnabled) return 0;
#else
    if (!nativeStartEnabled || !nativeVirtualInputEnabled) return 0;
#endif
    SDL_Event event{};
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    switch (key) {
    case 27: event.key.key = SDLK_ESCAPE; event.key.scancode = SDL_SCANCODE_ESCAPE; break;
    case 13: event.key.key = SDLK_RETURN; event.key.scancode = SDL_SCANCODE_RETURN; break;
#ifdef SERVER_2A_AUTHORITY
    case 32: event.key.key = SDLK_SPACE; event.key.scancode = SDL_SCANCODE_SPACE; break;
#endif
    case 9: event.key.key = SDLK_TAB; event.key.scancode = SDL_SCANCODE_TAB; break;
    case 37: event.key.key = SDLK_LEFT; event.key.scancode = SDL_SCANCODE_LEFT; break;
    case 38: event.key.key = SDLK_UP; event.key.scancode = SDL_SCANCODE_UP; break;
    case 39: event.key.key = SDLK_RIGHT; event.key.scancode = SDL_SCANCODE_RIGHT; break;
    case 40: event.key.key = SDLK_DOWN; event.key.scancode = SDL_SCANCODE_DOWN; break;
    default: return 0;
    }
    event.key.down = down;
    const bool queued = SDL_PushEvent(&event);
    NFS_DIAGNOSTIC(std::printf("[server-1b-menu-key] key=%u down=%u queued=%u\n", key, unsigned(down), unsigned(queued)));
    return queued;
}
#endif
#endif

#ifdef SERVER_IPX17A_ROLE_PROBE
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx17a_exit_runtime(int status)
{
    emscripten_force_exit(status);
}

extern "C" EMSCRIPTEN_KEEPALIVE int nfs_ipx17a_room_request(unsigned op, unsigned serial, unsigned value,
    unsigned n0, unsigned n1, unsigned n2, unsigned n3, unsigned n4, unsigned n5)
{
    bool roomOperation = op >= 1 && op <= 4;
#ifdef NFS_NETIPX18B_ROOM_OPTIONS
    roomOperation |= requestedRoomOwner && netipx1::lobby_options::writable(op);
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
    roomOperation |= lobbyTrafficEnabled && op == netipx1::lobby_options::trafficOp;
#endif
#ifdef NFS_NETIPX_TOUCH_ROOM_AI
    roomOperation |= lobbyTrafficEnabled && op == netipx1::lobby_options::opponentNumberOp;
#endif
#endif
    const bool raceOperation = requestedRoomOwner &&
        (op == 7 || (op == 8 && creatorRestartEnabled) || op == returnToLobbyOp);
    if (!creatorControl || (!roomOperation && !raceOperation) ||
        serial == 0 || serial > 255 || value > 255 ||
        n0 != 2 || n1 != 0 || n2 > 255 || n3 > 255 || n4 > 255 || n5 > 255 ||
        ((op == 1 || op == 4 || raceOperation) && value)) return 0;
    const std::lock_guard<std::mutex> lock(roomRequestsLock);
    if (roomRequests.size() == 32) return 0;
    roomRequests.push_back({{uint8_t(n0), uint8_t(n1), uint8_t(n2), uint8_t(n3), uint8_t(n4), uint8_t(n5)},
                            op, serial, value, emscripten_get_now()});
    return 1;
}
#endif

int main()
{
#ifdef SERVER_1B_LIVE_IPX
    liveIpxMode = EM_ASM_INT({ return Module['liveIpxCreateProbe']; });
    directNativeLobbyEnabled = EM_ASM_INT({ return Module['directNativeLobby']; }) != 0;
#ifdef SERVER_2A_AUTHORITY
    nativeStartEnabled = EM_ASM_INT({ return Module['authorityOffline']; }) != 0;
#else
    nativeStartEnabled = directNativeLobbyEnabled && EM_ASM_INT({ return Module['nativeStart']; }) != 0;
#endif
#ifdef SERVER_IPX17A_ROLE_PROBE
    ipx17a::requireSlotFreeGate = EM_ASM_INT({ return Module['ipx17aRequireSlotFree'] | 0; });
    ipx17a::slotlessCreate = ipx17a::requireSlotFreeGate &&
        EM_ASM_INT({ return Module['ipx17aSlotlessCreate'] | 0; });
    ipx17a::observeFirstJoin = ipx17a::slotlessCreate &&
        EM_ASM_INT({ return Module['ipx17aObserveFirstJoin'] | 0; });
    ipx17a::dedicatedLobby = ipx17a::observeFirstJoin && !nativeStartEnabled &&
        EM_ASM_INT({ return Module['ipx17aDedicatedLobby'] | 0; });
    ipx17a::testStartBoundary = ipx17a::dedicatedLobby &&
        EM_ASM_INT({ return Module['ipx17aTestStartBoundary'] | 0; });

    creatorControl = ipx17a::dedicatedLobby &&
        EM_ASM_INT({ return Module['ipx17aCreatorControl'] | 0; });
    testTrafficOption = EM_ASM_INT({ return Module['ipx17dTrafficOption'] ?? -1; });
    EM_ASM({
        const name = Module['ipx17dRoomName'];
        if (name) stringToUTF8(name, $0, $1);
    }, requestedRoomName.data(), requestedRoomName.size());
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
    ipx17d::storageConstructorProbe = EM_ASM_INT({ return Module['ipx17dStorageConstructor'] | 0; });
    ipx17d::storageLive = EM_ASM_INT({ return Module['ipx17dTrafficLive'] | 0; });
    const unsigned trafficPool = EM_ASM_INT({ return Module['ipx17dTrafficPool']; });
    if (!ipx17d::supportedTrafficPool(trafficPool)) std::abort();
    ipx17d::configuredTrafficPool.store(trafficPool, std::memory_order_relaxed);
    NFS_DIAGNOSTIC(std::printf("[traffic-pool] vehicles=%u\n", trafficPool));
    NFS_DIAGNOSTIC(std::printf("[traffic-storage-host-options] component=%d live=%d\n",
                int(ipx17d::storageConstructorProbe), int(ipx17d::storageLive)));
#endif
    if (creatorControl && EM_ASM_INT({ return Module['ipxRoomOwnerPresent'] | 0; })) {
        const auto high = uint32_t(EM_ASM_INT({ return Module['ipxRoomOwnerHigh'] | 0; }));
        const auto low = uint16_t(EM_ASM_INT({ return Module['ipxRoomOwnerLow'] | 0; }));
        requestedRoomOwner = {uint8_t(high >> 24), uint8_t(high >> 16), uint8_t(high >> 8),
                              uint8_t(high), uint8_t(low >> 8), uint8_t(low)};
    }
    creatorRestartEnabled = requestedRoomOwner.has_value() &&
        EM_ASM_INT({ return Module['ipx18bRoomRestart'] | 0; });
#if defined(NFS_NETIPX18B_ROOM_OPTIONS) && defined(NFS_NETIPX17D_TRAFFIC_STORAGE)
    lobbyTrafficEnabled = requestedRoomOwner.has_value() &&
        EM_ASM_INT({ return Module['ipx18bLobbyTraffic'] | 0; });
#endif
    ipx17a::lobbyEmptyGrace = ipx17a::dedicatedLobby && (!ipx17a::testStartBoundary || requestedRoomOwner) &&
        EM_ASM_INT({ return Module['ipx17aLobbyEmptyGrace'] | 0; });
    creatorAlternateTrack = creatorControl && ipx17a::testStartBoundary &&
        EM_ASM_INT({ return Module['ipx17aAlternateTrack'] | 0; });
    creatorHotPursuit = creatorControl && ipx17a::testStartBoundary &&
        EM_ASM_INT({ return Module['ipx17aCreatorHotPursuit'] | 0; });
    ipx17a::testRaceConfiguration = ipx17a::testStartBoundary &&
        EM_ASM_INT({ return Module['ipx17aTestRaceConfiguration'] | 0; });
    ipx17a::testLoadWorld = ipx17a::testRaceConfiguration &&
        EM_ASM_INT({ return Module['ipx17aTestLoadWorld'] | 0; });
    ipx17a::testNoLocalView = ipx17a::testLoadWorld &&
        EM_ASM_INT({ return Module['ipx17aTestNoLocalView'] | 0; });
    ipx17a::testRacePrefix = ipx17a::testNoLocalView &&
        EM_ASM_INT({ return Module['ipx17aTestRacePrefix'] | 0; });
    ipx17a::testRaceSync = ipx17a::testRacePrefix &&
        EM_ASM_INT({ return Module['ipx17aTestRaceSync'] | 0; });
    ipx17a::testCreditBoundary = ipx17a::testRaceSync &&
        EM_ASM_INT({ return Module['ipx17aTestCreditBoundary'] | 0; });
    ipx17a::testCommandClock = ipx17a::testCreditBoundary &&
        EM_ASM_INT({ return Module['ipx17aTestCommandClock'] | 0; });
    ipx17a::testCommandReceive = ipx17a::testCommandClock &&
        EM_ASM_INT({ return Module['ipx17aTestCommandReceive'] | 0; });
    ipx17a::testActiveRace = ipx17a::testCommandReceive &&
        EM_ASM_INT({ return Module['ipx17aTestActiveRace'] | 0; });
    ipx17a::observeLastRaceQuit = ipx17a::testActiveRace &&
        EM_ASM_INT({ return Module['ipx17aObserveLastRaceQuit'] | 0; });
    ipx17a::observeRaceVacancyDeadline = ipx17a::observeLastRaceQuit &&
        EM_ASM_INT({ return Module['ipx17aObserveRaceVacancy'] | 0; });
    ipx17a::expireRaceVacancy = ipx17a::observeRaceVacancyDeadline &&
        EM_ASM_INT({ return Module['ipx17aExpireRaceVacancy'] | 0; });
    ipx17a::controlledRaceResult = ipx17a::expireRaceVacancy && creatorHotPursuit &&
        EM_ASM_INT({ return Module['ipx17aControlledRaceResult'] | 0; });
#endif
#ifdef SERVER_1B_NATIVE_RACE_INPUT
    nativeVirtualInputEnabled = nativeStartEnabled && EM_ASM_INT({ return Module['nativeRaceInput']; }) != 0;
#endif
    frdprobe::liveNativeRace = nativeStartEnabled;
#ifdef SERVER_IPX17A_ROLE_PROBE
    frdprobe::liveNativeRace |= ipx17a::testLoadWorld;
#endif
    frdprobe::separateWorldFan = nativeStartEnabled && EM_ASM_INT({ return Module["separateWorldFan"] | 0; });
    if (liveIpxMode >= 2) {
        auto* worker = SDL_CreateThread([](void*) -> int {
            const int status = runProbe();
#ifdef SERVER_IPX17A_ROLE_PROBE
            if (dedicatedRoomClosing) {
                MAIN_THREAD_ASYNC_EM_ASM({ Module['finishDedicatedIpxHost']($0); }, status);
                return status;
            }
#endif
            emscripten_force_exit(status);
            return 0;
        }, "EA loading experiment", nullptr);
        if (!worker) {
            std::fprintf(stderr, "EA loading worker: %s\n", SDL_GetError());
            return 78;
        }
        SDL_DetachThread(worker);
        emscripten_exit_with_live_runtime();
    }
#endif
    return runProbe();
}
