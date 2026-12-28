#include <lib/diagnostic_logging.h>
#include "guest.h"
#ifdef SERVER_IPX17A_ROLE_PROBE
#include "server-1b/room_return_state.h"
#endif
#ifdef NFS_NETIPX18B_NATIVE_LOBBY
#include "lobby_room_options.h"
#include "room_directory.h"
#include "created_room_refresh.h"
#endif
#ifdef NFS_NETIPX17C_TRACE
#include "server-1b/ipx17c_clock_trace.h"
#endif
#ifdef NFS_NETIPX16B
#include "ipx16b_layout.h"
#endif
#ifdef NFS_NETIPX17A_LOBBY_CAPACITY
#include "ipx17a_race_roster.h"
#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
#include "server-1b/ipx17d_traffic_probe.h"

extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_ipx17d_set_traffic_pool(unsigned pool) {
    if (!ipx17d::supportedTrafficPool(pool)) return 0;
    ipx17d::configuredTrafficPool.store(pool, std::memory_order_relaxed);
    return 1;
}

extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_offline_traffic_level(int level) {
    if (level < -1 || level >= int(netipx1::lobby_options::trafficPools.size())) return 0;
    ipx17d::offlineTrafficLevel.store(level, std::memory_order_relaxed);
    return 1;
}
#endif
#endif

#include <lib/mutex.h>
#ifdef NFS_NEW_CAR_CATALOGUE
#include <lib/car_catalogue.h>
#endif
#if defined(NFS_ADDON_CAREER) && defined(NFS_GLIDE3_TOUCH_PREVIEW)
#include <lib/custom_event.h>
#endif
#include <lib/nativewaitaudit.h>
#include <lib/pauseaudit.h>
#include <lib/webperformance.h>
#include <winapi/kernel32.h>
#include <winapi/wrapper.h>
#include <winapi/wsock32.h>
#include <emscripten/emscripten.h>
#include <emscripten/threading.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <unordered_map>
#include <utility>

#ifdef NFS_NETIPX16B
namespace ipx16b {
namespace {
std::atomic<bool> enabled{false};
#ifdef NFS_NETIPX17A_LOBBY_CAPACITY
std::atomic<bool> dedicatedEnabled{false};
#endif
}

unsigned lobbyCapacity(win32::WinApplication* app, uint32_t provider) {
    if (!enabled.load(std::memory_order_relaxed) || provider != 1 ||
        app->getMemory<uint32_t>(0x7a22e4) != 1)
        return 8;
#ifdef NFS_NETIPX17A_LOBBY_CAPACITY
    if (dedicatedEnabled.load(std::memory_order_relaxed))
        return dedicatedMachines;
#endif
    return legacyMachines;
}

unsigned lobbyCapacity(win32::WinApplication* app) {
    return lobbyCapacity(app, app->getMemory<uint32_t>(0x55e71c));
}

bool nineInRace(win32::WinApplication* app) {
    return lobbyCapacity(app) == legacyMachines && app->getMemory<uint16_t>(0x7a2276) == legacyMachines;
}

bool dedicatedLobbyCapacity(win32::WinApplication* app) {
    return lobbyCapacity(app) == dedicatedMachines;
}

bool wireHasNinthSlot(win32::WinApplication* app) {
#ifdef NFS_NETIPX17B
    if (dedicatedLobbyCapacity(app)) {
        const auto* first = &app->getMemory<uint16_t>(slotMapStorage);
        return std::any_of(first + 8, first + playerCapacity,
                           [](uint16_t machine) { return machine && machine != 0xffff; });
    }
#endif
    return nineInRace(app) || (dedicatedLobbyCapacity(app) &&
          app->getMemory<uint16_t>(0x7a2276) >= ninthRosterSlots + 1);
}

#ifdef NFS_NETIPX17B
uint32_t liveSlotMap(win32::WinApplication* app) {
    return dedicatedLobbyCapacity(app) ? slotMapStorage : legacyRosterMap;
}

unsigned lobbyMapRows(win32::WinApplication* app) {
    return dedicatedLobbyCapacity(app) ? playerCapacity : (wireHasNinthSlot(app) ? ninthRosterSlots : 8);
}

unsigned departureGateWords(win32::WinApplication* app) {
    const unsigned count = app->getMemory<uint16_t>(0x7a2276);
    if (dedicatedLobbyCapacity(app) && count > ninthRosterSlots + 1 && count <= machines)
        return count;
    return nineInRace(app) ? ninthRosterSlots : 8;
}

unsigned appendRosterMap(win32::WinApplication* app, uint32_t payload) {
    if (!dedicatedLobbyCapacity(app)) return stockRosterBytes;
    const auto* map = &app->getMemory<uint16_t>(slotMapStorage);
    if (std::all_of(map + ninthRosterSlots, map + playerCapacity,
                    [](uint16_t machine) { return machine == 0xffff; }))
        return stockRosterBytes;
    std::memcpy(&app->getMemory<void>(payload + stockRosterBytes), map + ninthRosterSlots,
                expandedRosterBytes - stockRosterBytes);
    return expandedRosterBytes;
}
#endif

extern "C" EMSCRIPTEN_KEEPALIVE int nfs_ipx16b_enable() {
    enabled.store(true, std::memory_order_relaxed);
    return 1;
}

#ifdef NFS_NETIPX17A_LOBBY_CAPACITY
extern "C" EMSCRIPTEN_KEEPALIVE int nfs_ipx17a_lobby_capacity_enable() {
    dedicatedEnabled.store(true, std::memory_order_relaxed);
    return nfs_ipx16b_enable();
}
#endif
}
#endif

namespace netipx1 {
namespace {
using namespace win32;
using U = uint32_t;
using P = Packed<void>;
using Node = std::array<uint8_t, 6>;
constexpr Node broadcast{255,255,255,255,255,255};
constexpr unsigned header = 11, maxPayload = 1466, addressSize = 14;
constexpr unsigned socketLimit = 16, queueLimit = 128;
#ifdef NFS_NETIPX16B
constexpr U peerArena = ipx16b::peerRecords, peerRecordSize = ipx16b::peerRecordSize;
constexpr U peers = ipx16b::peerPointers, gates = ipx16b::gates, acks = ipx16b::acknowledgements;
constexpr U peerSlots = ipx16b::remoteCapacity;
constexpr U phaseSlots = ipx16b::phaseCount;
#else
constexpr U peerArena = 0x7a22e8, peerRecordSize = 108;
constexpr U peers = 0x7a21f0, gates = 0x7a22ca, acks = 0x7a22ba;
constexpr U peerSlots = 7;
constexpr U phaseSlots = 34;
#endif
constexpr U maxMachines = peerSlots + 1;
struct Packet {
    std::array<uint8_t, header + maxPayload> bytes{};
    unsigned size = 0;
    double arrivalMs = 0;
};
struct Socket {
    uint16_t port = 0;
    bool nonblocking = false, sendBroadcast = false, receiveBroadcast = true;
    std::deque<Packet> incoming;
};

std::mutex mutex;
std::condition_variable changed;
std::unordered_map<U, Socket> sockets;
std::deque<Packet> outgoing;
bool online = false, drainScheduled = false;
Node node{};
U nextSocket = 0x4000;
unsigned startups = 0, drops = 0;
thread_local int lastError = 0;
#if !defined(SERVER_IPX17A_ROLE_PROBE)
std::atomic<bool> deferredProvider{false};
bool deferredRegistrationPending = false;
#endif
std::atomic<unsigned> traces{0};
std::atomic<unsigned> joinPacketTraces{0};
#if defined(NFS_NETIPX17B) && !defined(SERVER_IPX17A_ROLE_PROBE)
std::atomic<uint64_t> pendingNamedJoin{0};
std::atomic<bool> namedRoomFrontend{false};
#ifdef NFS_NETIPX18B_NATIVE_LOBBY
std::atomic<bool> nativeNamedRoomJoin{false};
std::atomic<bool> directoryEnabled{false};
std::mutex directoryMutex;
DirectorySnapshot directoryInbox{}, directoryView{};
std::array<DirectoryRoom, 2> directoryInput{};
uint32_t directoryGeneration = 0, directoryTicket = 0, outstandingDirectoryJoin = 0;
int directorySelectedRow = -1;
uint64_t requestedDirectoryNode = 0, verifiedDirectoryNode = 0;
bool directoryMenu = false, directoryCreating = false;
bool directoryWaiting = false, directoryReady = false;
enum class DirectoryPresentation { Native, Waiting, Listed, Error };
DirectoryPresentation directoryPresentation = DirectoryPresentation::Native;
thread_local const x86::CPU* directorySearchCpu = nullptr;
CreatedRoomRefresh createdRoomRefresh; // Guarded by mutex.
DirectoryRoom createdRoomInput{}, confirmedCreatedRoom{};
bool createdRoomReady = false, createdRoomPublished = false;
#endif
thread_local const x86::CPU* resolvedRoomJoin = nullptr;
#endif
MethodPtr originalMetrics, originalReceiver;
// A main-thread mutex wait can run the proxied transmit drain. Keep its
// staging memory separate from the WebSocket frame being passed to input.
Packet browserReceiveBuffer;
Packet browserSendBuffer;
struct DiscoveryWait {
    WinApplication* app = nullptr;
    const x86::CPU* cpu = nullptr;
    U fs = 0;
    U stack = 0;
    U ticks = 0;
    unsigned iterations = 0;
    IpxWaitPurpose purpose = IpxWaitPurpose::Discovery;
    U setupRecord = 0;
};
thread_local DiscoveryWait discoveryWait;
struct ClientJoinCall {
    WinApplication* app = nullptr;
    const x86::CPU* cpu = nullptr;
    U fs = 0;
    U stack = 0;
};
thread_local ClientJoinCall clientJoin;
struct BarrierCall {
    WinApplication* app = nullptr;
    const x86::CPU* cpu = nullptr;
    U fs = 0;
    U frame = 0;
    U site = 0;
    U phase = 0;
    U source = 0;
    int role = -1;
    bool indexed = false;
};
thread_local BarrierCall barrierCall;
std::atomic<unsigned> discoveryHandoffTraces{0};
std::atomic<unsigned> joinHandoffTraces{0};
std::atomic<unsigned> setupHandoffTraces{0};
std::array<std::atomic<unsigned>,peerSlots> setupRecordTraces{};
std::atomic<unsigned> lobbyJoinHandoffTraces{0};
std::atomic<unsigned> discoveryWaitTraces{0};
std::atomic<unsigned> joinWaitTraces{0};
std::atomic<unsigned> setupWaitTraces{0};
std::atomic<unsigned> blockingWaitTraces{0};
std::array<std::array<std::atomic<unsigned>,maxMachines>,phaseSlots> barrierHandoffTraces{};
unsigned ingressTraces = 0;

struct ReceiverDispatch {
    WinApplication* app;
    const x86::CPU* cpu;
    U fs;
    U originalInputBuffer = 0;
    unsigned pendingAtReceive = 0;
    unsigned fastEntersRemaining = 0;
    bool inside = false;
};
thread_local ReceiverDispatch* receiverDispatch = nullptr;

bool liveHostInput(const ReceiverDispatch& scope) {
    const auto* cpu = scope.cpu;
    auto* app = scope.app;
    return !cpu->terminate && U(cpu->efs) == scope.fs &&
        app->getMemory<U>(0x55e71c) == 1 && app->getMemory<U>(0x7a22e4) == 1 &&
        app->getMemory<uint16_t>(0x7a22da) != 0 && app->getMemory<uint16_t>(0x7a22dc) == 0 &&
        app->getMemory<uint16_t>(0x7a2278) == 0 && app->getMemory<U>(0x560100) != 0 &&
        int32_t(app->getMemory<U>(0x6fd3b0)) > 1 && app->executionContextHeld(*cpu);
}

struct DrainCounters {
    std::atomic<unsigned> enqueued{0}, popped{0}, fionread{0}, readable{0}, polls{0}, ready{0};
};
DrainCounters drainCounters;

#ifdef NFS_WEB_PERFORMANCE
struct ReceiverTiming {
    struct Segment { unsigned count = 0; double wall = 0, vm = 0, other = 0, maximum = 0; };
    struct Lock { U address = 0; unsigned segment = 0, enters = 0, leaves = 0; double vmEnter = 0, vmLeave = 0, other = 0; };
    std::array<Segment,7> segments{};
    std::array<Lock,12> locks{};
    webperf::WaitCapture wait;
    unsigned stage = 0;
    U callback = 0;
    webperf::WaitCapture lockBefore;
    double last = emscripten_get_now(), window = last;
    unsigned waits = 0, denied = 0;
    unsigned retained = 0, fastEnters = 0, ages = 0;
    double maxAge = 0;
    double socketWait = 0, socketVM = 0;
};
thread_local ReceiverTiming* receiverTiming = nullptr;

void drainCriticalSection(WinApplication* app, const x86::CPU& cpu, unsigned event, Mutex**, Mutex*) {
    auto* audit = receiverTiming;
    if (!audit) return;
    if (event == 1 || event == 6) audit->lockBefore = audit->wait;
    if (event != 5 && event != 10) return;
    const U address = app->getMemory<U>(cpu.esp + 4);
    for (auto& entry : audit->locks) {
        if (entry.address && (entry.address != address || entry.segment != audit->stage)) continue;
        entry.address = address;
        entry.segment = audit->stage;
        if (event == 5) { ++entry.enters; entry.vmEnter += audit->wait.vm - audit->lockBefore.vm; }
        else { ++entry.leaves; entry.vmLeave += audit->wait.vm - audit->lockBefore.vm; }
        entry.other += audit->wait.other - audit->lockBefore.other;
        return;
    }
}
#endif

int fail(int error) {
    lastError = error;
    return -1;
}
bool range(U address, size_t bytes) {
    return address && MemMap::containsRange(address, U(bytes));
}
bool peerRecordMapped(U record) {
    return record >= peerArena && record - peerArena < peerSlots * peerRecordSize &&
           (record - peerArena) % peerRecordSize == 0 && range(record, peerRecordSize);
}
bool peerSetupContext(WinApplication* app, const x86::CPU& cpu) {
    const U record = cpu.esi;
    return cpu.ebp == 0 && peerRecordMapped(record) &&
           app->getMemory<U>(record + 4) == 0x56ac28 &&
           app->getMemory<U>(record + 0x18) == 0x4f50b0;
}
uint8_t* memory(WinApplication* app, U address) {
    return &app->getMemory<uint8_t>(address);
}
uint16_t portAt(const uint8_t* p) {
    return uint16_t(p[0] << 8 | p[1]);
}
void putPort(uint8_t* p, uint16_t port) {
    p[0] = uint8_t(port >> 8);
    p[1] = uint8_t(port);
}
Node nodeAt(const uint8_t* p) {
    Node result;
    std::copy_n(p, result.size(), result.begin());
    return result;
}
void putAddress(uint8_t* p, const Node& address, uint16_t port) {
    std::memset(p, 0, addressSize);
    p[0] = 6;
    std::copy(address.begin(), address.end(), p + 6);
    putPort(p + 12, port);
}
bool validAddress(WinApplication* app, U address, int length, bool allowBroadcastNetwork = false) {
    if (length < int(addressSize) || !range(address, addressSize)) return false;
    const auto* p = memory(app, address);
    if (p[0] != 6 || p[1] != 0) return false;
    const bool localNetwork = std::all_of(p + 2, p + 6, [](uint8_t value) { return value == 0; });
    // EA SAP sends to the all-networks, all-nodes broadcast address.
    const bool wildcardBroadcast = allowBroadcastNetwork &&
        std::all_of(p + 2, p + 12, [](uint8_t value) { return value == 0xff; });
    return localNetwork || wildcardBroadcast;
}
void trace(const char* operation, const Packet& packet, const x86::CPU& cpu) {
    if constexpr (!NFS_DIAGNOSTICS) return;
    if (traces.fetch_add(1) < 36)
        NFS_DIAGNOSTIC(std::printf("[netipx1] %s srcPort=%04x dstPort=%04x size=%u broadcast=%u fs=%x\n",
                    operation, portAt(packet.bytes.data()+6), portAt(packet.bytes.data()+8),
                    packet.size-header, packet.bytes[10], unsigned(cpu.efs)));
}

bool joinPacket(const Packet& packet) {
    return packet.size == header + 140 || packet.size == header + 36 || packet.size == header + 14;
}

void traceJoinPacket(const char* operation, const Packet& packet, const Node& local,
                     bool egress, U handle, U fs, int result, int error) {
    if constexpr (!NFS_DIAGNOSTICS) return;
    if (!joinPacket(packet) || joinPacketTraces.fetch_add(1, std::memory_order_relaxed) >= 64) return;
    const Node remote = nodeAt(packet.bytes.data());
    const Node& src = egress ? local : remote;
    const Node& dst = egress ? remote : local;
    U id = 2166136261u;
    for (unsigned i = header; i < packet.size; ++i) id = (id ^ packet.bytes[i]) * 16777619u;
    NFS_DIAGNOSTIC(std::printf("[netipx2] Join packet %s src=%02x%02x%02x%02x%02x%02x:%04x dst=%02x%02x%02x%02x%02x%02x:%04x size=%u id=%08x socket=%x fs=%x result=%d wsa=%d ms=%.3f\n",
                operation, src[0], src[1], src[2], src[3], src[4], src[5], portAt(packet.bytes.data()+6),
                dst[0], dst[1], dst[2], dst[3], dst[4], dst[5], portAt(packet.bytes.data()+8),
                packet.size-header, id, handle, fs, result, error, emscripten_get_now()));
}

bool portUsed(uint16_t port) {
    return std::any_of(sockets.begin(), sockets.end(), [port](const auto& item) { return item.second.port == port; });
}
uint16_t freePort() {
    uint16_t port = 0x4000;
    while (portUsed(port)) ++port;
    return port;
}
// Sample original CLIENT input datagrams under the existing queue mutex.
// The witness retains only scalar identities and counts.
bool clientInputDatagram(const Packet& packet) {
    const auto* data = packet.bytes.data() + header;
    constexpr std::array<uint8_t,6> inputHeader{0xea, 0x64, 0x61, 0x74, 0xfe, 0x06};
    return packet.size == header + 16 && !packet.bytes[10] && data[10] == 6 &&
        std::equal(inputHeader.begin(), inputHeader.end(), data);
}

void traceInputQueue(unsigned stage, const Packet& packet, size_t pending) {
    if (!pauseaudit::drivingInput() || !clientInputDatagram(packet)) return;
    const auto* data = packet.bytes.data() + header;
    const auto* rawNode = packet.bytes.data();
    if (rawNode[0] != 2 || rawNode[1]) return;
    const auto readBigEndian = [](const uint8_t* bytes) {
        return U(bytes[0]) << 24 | U(bytes[1]) << 16 | U(bytes[2]) << 8 | U(bytes[3]);
    };
    const U sender = readBigEndian(rawNode + 2);
    const U axes = U(data[12]) | U(data[13]) << 8 | U(data[14]) << 16;
    struct Witness { U node = 0, axes = 0; };
    static std::array<std::array<Witness,socketLimit>,2> witnesses{};
    auto& samples = witnesses[stage - 35];
    for (auto& sample : samples) {
        if (sample.node && sample.node != sender) continue;
        if (sample.axes != axes)
            pauseaudit::event(stage, sender, readBigEndian(data + 6), uint64_t(pending) << 32 | axes);
        sample = {sender,axes};
        break;
    }
}
// Main-thread producers hold only this queue lock. No guest call or VM acquisition.
U deliver(const Packet& packet) {
    const auto port = portAt(packet.bytes.data() + 8);
    for (auto& item : sockets) {
        auto& socket = item.second;
        if (socket.port != port || (packet.bytes[10] && !socket.receiveBroadcast)) continue;
        if (socket.incoming.size() >= queueLimit) {
            if (++drops == 1) std::puts("[netipx1] receive queue full");
            return 0;
        }
        socket.incoming.push_back(packet);
        changed.notify_all();
        if (pauseaudit::drivingInput()) {
            ++drainCounters.enqueued;
            socket.incoming.back().arrivalMs = emscripten_get_now();
        }
        traceInputQueue(35, packet, socket.incoming.size());
        return item.first;
    }
    return 0;
}

int startup(WinApplication* app, x86::CPU&, U version, P output) {
    if (version != 0x101) return 10092;
    if (!range(output, sizeof(wsock32::WSADATA))) return 10014;
    std::lock_guard<std::mutex> lock(mutex);
    if (!online) return 10091;
    const wsock32::WSADATA data{0x101,0x101,socketLimit,maxPayload,Packed<char>(),{},{}};
    std::memcpy(memory(app, output), &data, sizeof(data));
    ++startups;
    return 0;
}
int cleanup(WinApplication*, x86::CPU&) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!startups) return fail(10093);
    if (!--startups) {
        sockets.clear();
        changed.notify_all();
    }
    return 0;
}
int error(WinApplication*, x86::CPU&) { return lastError; }
int openSocket(WinApplication*, x86::CPU&, int family, int type, int protocol) {
    std::unique_lock<std::mutex> lock(mutex);
    if (family != 6 || type != 2 || (protocol != 1000 && protocol != 0)) return fail(10047);
    if (!startups || !online) return fail(10093);
    if (sockets.size() >= socketLimit || nextSocket == 0x7fffffff) return fail(10055);
    const auto handle = nextSocket++;
    sockets.try_emplace(handle);
    lock.unlock();
    if (traces.fetch_add(1) < 36) NFS_DIAGNOSTIC(std::printf("[netipx1] native AF_IPX socket=%x\n", handle));
    return int(handle);
}
int closeSocket(WinApplication*, x86::CPU&, U handle) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!sockets.erase(handle)) return fail(10038);
    changed.notify_all();
    return 0;
}
int bind(WinApplication* app, x86::CPU&, U handle, P address, int length) {
    if (!validAddress(app, address, length)) return fail(10049);
    auto* p = memory(app, address);
    auto addr = nodeAt(p + 6);
    auto port = portAt(p + 12);
    std::lock_guard<std::mutex> lock(mutex);
    const auto it = sockets.find(handle);
    if (it == sockets.end()) return fail(10038);
    if (addr != Node{} && addr != node) return fail(10049);
    if (it->second.port) return fail(10022);
    if (port && portUsed(port)) return fail(10048);
    it->second.port = port ? port : freePort();
    return 0;
}
int name(WinApplication* app, x86::CPU&, U handle, P address, P length) {
    if (!range(length, 4) || app->getMemory<int>(length) < int(addressSize) || !range(address, addressSize))
        return fail(10014);
    std::lock_guard<std::mutex> lock(mutex);
    const auto it = sockets.find(handle);
    if (it == sockets.end()) return fail(10038);
    if (!it->second.port) return fail(10022);
    putAddress(memory(app, address), node, it->second.port);
    app->getMemory<U>(length) = addressSize;
    return 0;
}
int option(WinApplication* app, x86::CPU&, U handle, int level, int option, P value, int length) {
    if (length < 4 || !range(value, 4)) return fail(10014);
    const auto setting = U(app->getMemory<U>(value));
    std::lock_guard<std::mutex> lock(mutex);
    const auto it = sockets.find(handle);
    if (it == sockets.end()) return fail(10038);
    auto& socket = it->second;
    if (level == 0xffff && option == 0x20) socket.sendBroadcast = setting != 0;
    else if ((level == 1000 || level == 0xffff) && option == 0x400f) socket.receiveBroadcast = setting != 0;
    // Accept the requested buffer hints against bounded queues. Packet type zero
    // is the only IPX packet type used by this profile.
    else if (!(level == 0xffff && (option == 0x1001 || option == 0x1002)) &&
             !(level == 1000 && option == 0x4000 && !setting)) return fail(10042);
    return 0;
}
int ioctl(WinApplication* app, x86::CPU&, U handle, U command, P arg) {
    if (!range(arg, 4)) return fail(10014);
    std::lock_guard<std::mutex> lock(mutex);
    const auto it = sockets.find(handle);
    if (it == sockets.end()) return fail(10038);
    if (command == 0x8004667e) it->second.nonblocking = U(app->getMemory<U>(arg)) != 0;
    else if (command == 0x4004667f) {
        if (pauseaudit::drivingInput()) {
            ++drainCounters.fionread;
            if (!it->second.incoming.empty()) ++drainCounters.readable;
        }
        app->getMemory<U>(arg) = it->second.incoming.empty() ? 0 : it->second.incoming.front().size - header;
    }
    else return fail(10022);
    changed.notify_all();
    return 0;
}

int send(WinApplication* app, x86::CPU& cpu, U handle, P buffer, int length, int flags, P address, int lengthTo) {
    webperf::OwnerScope work(webperf::OwnerWork::IpxSend);
    if (length < 0 || length > int(maxPayload)) return fail(10040);
    if ((length && !range(buffer, length)) || !validAddress(app, address, lengthTo, true)) return fail(10014);
    if (flags) return fail(10045);
    auto* p = memory(app, address);
    const Node destination = nodeAt(p + 6);
    const auto port = portAt(p + 12);
    if (!port) return fail(10049);
    Packet packet;
    packet.size = header + unsigned(length);
    std::copy(destination.begin(), destination.end(), packet.bytes.begin());
    putPort(packet.bytes.data() + 8, port);
    if (length) std::memcpy(packet.bytes.data() + header, memory(app, buffer), length);
    bool requestDrain = false;
#ifdef NFS_NETIPX17C_TRACE
    double queuedAt = 0;
#endif
    Node local{};
    {
        std::lock_guard<std::mutex> lock(mutex);
        const auto it = sockets.find(handle);
        if (it == sockets.end()) return fail(10038);
        if (!online) return fail(10050);
        if (destination == broadcast && !it->second.sendBroadcast) return fail(10013);
        if (!it->second.port) it->second.port = freePort();
        if (joinPacket(packet)) local = node;
        putPort(packet.bytes.data() + 6, it->second.port);
        if (destination == node) deliver(packet);
        else {
            if (outgoing.size() >= queueLimit) return fail(10055);
#ifdef NFS_NETIPX17C_TRACE
            if (ipx17c::fanoutCredit)
                queuedAt = emscripten_get_now();
#endif
            outgoing.push_back(packet);
            requestDrain = !drainScheduled;
            drainScheduled = true;
        }
    }
#ifdef NFS_NETIPX17C_TRACE
    ipx17c::onQueued(queuedAt, packet.bytes.data(), packet.size);
#endif
    if (requestDrain) MAIN_THREAD_ASYNC_EM_ASM({ Module.netIpxDrain(); });
    packet.bytes[10] = destination == broadcast;
    trace("sendto", packet, cpu);
    traceJoinPacket("sendto", packet, local, true, handle, cpu.efs, length, 0);
    return length;
}

// Guest address scalars only cross this wait. The queue mutex is released
// before touching VM ownership or the graphics retirement hook.
template<typename Predicate>
bool wait(WinApplication* app, x86::CPU& cpu, std::unique_lock<std::mutex>& lock, Predicate ready,
          const std::chrono::steady_clock::time_point* deadline = nullptr) {
    Mutex* vm = app->getMemory<Mutex*>(cpu.efs + 8);
    Mutex::AdmissionSnapshot meta;
    lock.unlock();
    const bool held = vm && app->executionContextHeld(cpu);
    const bool sampled = held && vm->tryAdmissionSnapshot(meta);
    if (!sampled || meta.depth != 1) {
#ifdef NFS_WEB_PERFORMANCE
        if (receiverTiming) ++receiverTiming->denied;
#endif
        if (blockingWaitTraces.fetch_add(1, std::memory_order_relaxed) < 12)
            NFS_DIAGNOSTIC(std::printf("[netipx1] socket wait denied fs=%x ip=%x esp=%x held=%u sampled=%u owner=%x depth=%u waiting=%u ms=%.3f\n",
                        unsigned(cpu.efs), unsigned(cpu.ip), unsigned(cpu.esp), held, sampled,
                        meta.ownerEntry, meta.depth, meta.waiting, emscripten_get_now()));
        lock.lock();
        return false;
    }
    app->unlockContext(cpu);
    lock.lock();
#ifdef NFS_WEB_PERFORMANCE
    const double readyStart = receiverTiming ? emscripten_get_now() : 0;
#endif
    if (deadline) changed.wait_until(lock, *deadline, ready);
    else changed.wait(lock, ready);
    lock.unlock();
#ifdef NFS_WEB_PERFORMANCE
    const double readyEnd = receiverTiming ? emscripten_get_now() : 0;
#endif
    app->lockContext(cpu);
#ifdef NFS_WEB_PERFORMANCE
    if (receiverTiming) {
        ++receiverTiming->waits;
        receiverTiming->socketWait += readyEnd - readyStart;
        receiverTiming->socketVM += emscripten_get_now() - readyEnd;
    }
#endif
    lock.lock();
    return !cpu.terminate;
}
int receive(WinApplication* app, x86::CPU& cpu, U handle, P buffer, int length, int flags, P address, P lengthFrom) {
    if (length < 0 || (length && !range(buffer, length))) return fail(10014);
    if (flags & ~2) return fail(10045);
    auto validOutput = [&] {
        return !address || (range(lengthFrom, 4) && app->getMemory<int>(lengthFrom) >= int(addressSize) &&
                            range(address, addressSize));
    };
    if (!validOutput()) return fail(10014);
    std::unique_lock<std::mutex> lock(mutex);
    auto ready = [&] {
        const auto it = sockets.find(handle);
        return !online || it == sockets.end() || it->second.nonblocking || !it->second.incoming.empty();
    };
    while (!ready())
        if (!wait(app, cpu, lock, ready)) return fail(10004);
    if (!validOutput() || (length && !range(buffer, length))) return fail(10014);
    const auto it = sockets.find(handle);
    if (it == sockets.end()) return fail(10038);
    if (!online) return fail(10050);
    auto& queue = it->second.incoming;
    if (queue.empty()) return fail(10035);
    const Packet packet = queue.front();
    const auto pending = queue.size();
    const Node local = joinPacket(packet) ? node : Node{};
    if (!(flags & 2)) {
        traceInputQueue(36, packet, queue.size());
        queue.pop_front();
        if (pauseaudit::drivingInput()) ++drainCounters.popped;
#ifdef NFS_WEB_PERFORMANCE
        if (auto* audit = receiverTiming; audit && packet.arrivalMs) {
            audit->maxAge = std::max(audit->maxAge, emscripten_get_now() - packet.arrivalMs);
            ++audit->ages;
        }
#endif
    }
    lock.unlock();
    const int amount = int(packet.size - header);
    const auto copied = std::min(length, amount);
    if (copied) std::memcpy(memory(app, buffer), packet.bytes.data() + header, copied);
    if (address) {
        putAddress(memory(app, address), nodeAt(packet.bytes.data()), portAt(packet.bytes.data() + 6));
        app->getMemory<U>(lengthFrom) = addressSize;
    }
    trace("recvfrom", packet, cpu);
    traceJoinPacket(flags & 2 ? "recvfrom-peek" : "recvfrom", packet, local, false, handle, cpu.efs,
                    length < amount ? -1 : amount, length < amount ? 10040 : 0);
    if (auto* scope = receiverDispatch; scope && scope->cpu == &cpu && !scope->inside && !flags &&
        length >= amount && clientInputDatagram(packet)) {
        scope->originalInputBuffer = buffer;
        scope->pendingAtReceive = pending;
    }
    return length < amount ? fail(10040) : amount;
}

int select(WinApplication* app, x86::CPU& cpu, int, P readers, P writers, P errors, P timeout) {
    // The probed IPX provider blocks in recvfrom. A zero-time read poll
    // is also used by the frontend. Validate the Win32 fd_set layout.
    if (writers || errors) return fail(10045);
    if (!range(readers, 4) || (timeout && !range(timeout, 8))) return fail(10014);
    const auto count = U(app->getMemory<U>(readers));
    if (count > 64 || !range(readers, 4 + count*4)) return fail(10014);
    std::array<U, 64> input{}, output{};
    std::memcpy(input.data(), memory(app, U(readers)+4), count*4);
    const int seconds = timeout ? int(app->getMemory<int>(timeout)) : 0;
    const int micros = timeout ? int(app->getMemory<int>(U(timeout)+4)) : 0;
    if (seconds < 0 || micros < 0 || micros >= 1000000) return fail(10022);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds) + std::chrono::microseconds(micros);
    std::unique_lock<std::mutex> lock(mutex);
    unsigned found = 0;
    int failure = 0;
    auto ready = [&] {
        found = 0;
        if (!online) { failure = 10050; return true; }
        for (unsigned i = 0; i < count; ++i) {
            const auto it = sockets.find(input[i]);
            if (it == sockets.end()) { failure = 10038; return true; }
            if (!it->second.incoming.empty()) output[found++] = input[i];
        }
        return found != 0;
    };
    if (!ready() && (!timeout || seconds || micros) &&
        !wait(app, cpu, lock, ready, timeout ? &deadline : nullptr)) return fail(10004);
    ready();
    if (pauseaudit::drivingInput()) {
        ++drainCounters.polls;
        if (found) ++drainCounters.ready;
    }
    if (failure) return fail(failure);
    if (!range(readers, 4 + count*4)) return fail(10014);
    app->getMemory<U>(readers) = found;
    std::memcpy(memory(app, U(readers)+4), output.data(), found*4);
    return int(found);
}
void metrics(WinApplication* app, x86::CPU& cpu) {
    if (app->getMemory<int>(cpu.esp + 4) != 63) {
        originalMetrics(app, cpu);
        return;
    }
    cpu.eax = 1;
    cpu.esp += 8;
}
void receiver(WinApplication* app, x86::CPU& cpu) {
    webperf::OwnerScope work(webperf::OwnerWork::IpxReceive);
    if (traces.fetch_add(1) < 36) NFS_DIAGNOSTIC(std::printf("[netipx1] native RX entry=4f5b10 fs=%x\n", unsigned(cpu.efs)));
    ReceiverDispatch dispatch{app, &cpu, U(cpu.efs)};
    auto* priorDispatch = std::exchange(receiverDispatch, &dispatch);
#ifdef NFS_WEB_PERFORMANCE
    if (pauseaudit::drivingInput()) {
        nativewaitaudit::CsHook unused = nullptr;
        nativewaitaudit::csHook.compare_exchange_strong(unused, drainCriticalSection);
        ReceiverTiming witness;
        auto* priorCapture = webperf::exchangeWaitCapture(&witness.wait);
        receiverTiming = &witness;
        originalReceiver(app, cpu);
        receiverTiming = nullptr;
        webperf::exchangeWaitCapture(priorCapture);
    } else
#endif
        originalReceiver(app, cpu);
    receiverDispatch = priorDispatch;
}

bool scopedSection(WinApplication* app, x86::CPU& cpu, Mutex** storage) {
    const auto* scope = receiverDispatch;
    return scope && scope->inside && scope->app == app && scope->cpu == &cpu && liveHostInput(*scope) &&
        storage && *storage && *storage != app->getMemory<Mutex*>(cpu.efs + 8);
}

void enterCriticalSection(WinApplication* app, x86::CPU& cpu, Mutex** storage) {
    auto* scope = receiverDispatch;
    if (scope && scope->fastEntersRemaining && scopedSection(app, cpu, storage)) {
        const U address = app->getMemory<U>(cpu.esp + 4);
        // Keep the original outer dispatch admission. Contended and recursive
        // sections keep the complete Win32 path regardless of queue depth.
        if (address != app->getMemory<U>(0x566dfc)) {
            nativewaitaudit::cs(app,cpu,1,storage,*storage);
            if ((*storage)->tryLockUncontendedResource()) {
                --scope->fastEntersRemaining;
                nativewaitaudit::cs(app,cpu,5,storage,*storage);
#ifdef NFS_WEB_PERFORMANCE
                if (receiverTiming) ++receiverTiming->fastEnters;
#endif
                return;
            }
        }
    }
#ifdef NFS_NETIPX17C_TRACE
    if (ipx17c::fanoutCredit) {
        const auto section = app->getMemory<U>(cpu.esp + 4);
        const double began = emscripten_get_now();
        kernel32::EnterCriticalSection(app, cpu, storage);
        ipx17c::onCriticalSection(ipx17c::Stage::criticalEnter, began, section);
        return;
    }
#endif
    kernel32::EnterCriticalSection(app, cpu, storage);
}

void leaveCriticalSection(WinApplication* app, x86::CPU& cpu, Mutex** storage) {
    if (!scopedSection(app, cpu, storage) || !(*storage)->heldByCurrentThread()) {
#ifdef NFS_NETIPX17C_TRACE
        if (ipx17c::fanoutCredit) {
            const auto section = app->getMemory<U>(cpu.esp + 4);
            const double began = emscripten_get_now();
            kernel32::LeaveCriticalSection(app, cpu, storage);
            ipx17c::onCriticalSection(ipx17c::Stage::criticalLeave, began, section);
            return;
        }
#endif
        kernel32::LeaveCriticalSection(app, cpu, storage);
        return;
    }
    // The guest releases the same Win32 section without a second VM admission.
    nativewaitaudit::cs(app,cpu,6,storage,*storage);
    (*storage)->unlock();
    nativewaitaudit::cs(app,cpu,7,storage,*storage);
    nativewaitaudit::cs(app,cpu,10,storage,*storage);
#ifdef NFS_WEB_PERFORMANCE
    if (receiverTiming) ++receiverTiming->retained;
#endif
}
}

bool inNativeIpxReceiver(const WinApplication* app, const x86::CPU& cpu) {
    const auto* scope = receiverDispatch;
    return scope && scope->app == app && scope->cpu == &cpu && scope->fs == cpu.efs;
}

void dispatchReceivedPacket(WinApplication* app, x86::CPU& cpu) {
    auto* scope = receiverDispatch;
    if (scope && !scope->inside && scope->app == app && scope->cpu == &cpu &&
        scope->originalInputBuffer && U(cpu.edx) + 0x18 == scope->originalInputBuffer &&
        cpu.ip == 0x4f53f0 && liveHostInput(*scope)) {
        scope->inside = true;
        // Limit consecutive fast acquisitions to one bounded dispatch when
        // an actual socket backlog is present. The outer admission stays FIFO.
        scope->fastEntersRemaining = scope->pendingAtReceive > 1 ? 16 : 0;
        app->dynamic_call(cpu.ip, cpu);
        scope->inside = false;
        scope->fastEntersRemaining = 0;
        return;
    }
    app->dynamic_call(cpu.ip, cpu);
}

void receiverCheckpoint([[maybe_unused]] WinApplication* app, [[maybe_unused]] const x86::CPU& cpu, unsigned stage) {
    if (stage == 0 && receiverDispatch) receiverDispatch->originalInputBuffer = 0;
#ifdef NFS_WEB_PERFORMANCE
    auto* audit = receiverTiming;
    if (!audit) return;
    const double now = emscripten_get_now();
    const double elapsed = now - audit->last;
    auto& segment = audit->segments[audit->stage];
    const auto measured = std::exchange(audit->wait, {});
    ++segment.count;
    segment.wall += elapsed;
    segment.vm += measured.vm;
    segment.other += measured.other;
    segment.maximum = std::max(segment.maximum, elapsed);
    audit->stage = stage;
    audit->last = now;
    if (stage == 3) audit->callback = app->getMemory<U>(cpu.ebx);
    if (stage != 0 || now - audit->window < 1000) return;
    const auto parts = std::exchange(audit->segments, {});
    // Assemble one line before publishing to the browser log.
    char detail[384]{};
    size_t used = 0;
    for (unsigned i = 0; i < parts.size(); ++i) {
        const auto& p = parts[i];
        const int n = std::snprintf(detail + used, sizeof(detail) - used, " %u:%u/%.2f/%.2f/%.2f/%.2f",
            i, p.count, p.wall, p.vm, p.other, p.maximum);
        if (n < 0 || size_t(n) >= sizeof(detail) - used) break;
        used += n;
    }
    NFS_DIAGNOSTIC(std::printf("[ipx-drain] fs=%x from=%.2f until=%.2f enq=%u pop=%u fion=%u readable=%u select=%u ready=%u wait=%u denied=%u socketWait=%.2f socketVM=%.2f%s\n",
        unsigned(cpu.efs), audit->window, now, drainCounters.enqueued.exchange(0), drainCounters.popped.exchange(0),
        drainCounters.fionread.exchange(0), drainCounters.readable.exchange(0), drainCounters.polls.exchange(0),
        drainCounters.ready.exchange(0), audit->waits, audit->denied, audit->socketWait, audit->socketVM, detail));
    used = 0;
    detail[0] = 0;
    for (const auto& lock : std::exchange(audit->locks, {})) {
        if (!lock.address) continue;
        const int n = std::snprintf(detail + used, sizeof(detail) - used, " %u:%x/%u/%u/%.2f/%.2f/%.2f",
            lock.segment, lock.address, lock.enters, lock.leaves, lock.vmEnter, lock.vmLeave, lock.other);
        if (n < 0 || size_t(n) >= sizeof(detail) - used) break;
        used += n;
    }
    NFS_DIAGNOSTIC(std::printf("[ipx-drain-cs] fs=%x until=%.2f callback=%x retained=%u fastEnters=%u ageCount=%u maxAge=%.2f%s\n",
        unsigned(cpu.efs), now, audit->callback, std::exchange(audit->retained,0),
        std::exchange(audit->fastEnters,0), std::exchange(audit->ages,0), std::exchange(audit->maxAge,0.), detail));
    audit->waits = audit->denied = 0;
    audit->socketWait = audit->socketVM = 0;
    audit->window = now;
    audit->last = emscripten_get_now();
#endif
}
#if !defined(SERVER_IPX17A_ROLE_PROBE)
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx_enable_deferred_provider() {
    deferredProvider.store(true, std::memory_order_relaxed);
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx_deferred_registration_finished() {
    std::lock_guard<std::mutex> lock(mutex);
    deferredRegistrationPending = false;
    changed.notify_all();
}

void prepareUnifiedTransport(WinApplication* app, x86::CPU& cpu) {
    if (!deferredProvider.load(std::memory_order_relaxed)) return;
    std::unique_lock<std::mutex> lock(mutex);
    if (online) return;
    if (!deferredRegistrationPending) {
        deferredRegistrationPending = true;
        lock.unlock();
        MAIN_THREAD_ASYNC_EM_ASM({ Module.updateUnifiedIpxTransport?.(true); });
        lock.lock();
    }
    // This frontend provider check precedes the first native IPX socket.
    // Use the existing socket wait to give back this thread's VM lease.
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(8500);
    wait(app, cpu, lock, [] { return !deferredRegistrationPending; }, &deadline);
}
#endif

extern "C" EMSCRIPTEN_KEEPALIVE uint8_t* nfs_ipx_buffer() {
    return browserReceiveBuffer.bytes.data();
}
extern "C" EMSCRIPTEN_KEEPALIVE uint8_t* nfs_ipx_output_buffer() {
    return browserSendBuffer.bytes.data();
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx_input(unsigned size) {
    bool trace = false, traceJoin = false;
    U queued = 0;
#if defined(NFS_NETIPX18B_NATIVE_LOBBY) && defined(NFS_NETIPX17B) && !defined(SERVER_IPX17A_ROLE_PROBE)
    uint64_t announced = 0;
#endif
    Node local{};
    unsigned source = 0, destination = 0;
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (size == 6 && !online) {
            node = nodeAt(browserReceiveBuffer.bytes.data());
            online = true;
        } else if (online && size >= header && size <= browserReceiveBuffer.bytes.size() &&
                   portAt(browserReceiveBuffer.bytes.data()+6) && portAt(browserReceiveBuffer.bytes.data()+8) &&
                   browserReceiveBuffer.bytes[10] <= 1) {
            browserReceiveBuffer.size = size;
            queued = deliver(browserReceiveBuffer);
#if defined(NFS_NETIPX18B_NATIVE_LOBBY) && defined(NFS_NETIPX17B) && !defined(SERVER_IPX17A_ROLE_PROBE)
            const auto advertised = createdRoomAdvertisement(browserReceiveBuffer.bytes.data(), size);
            if (createdRoomRefresh.announce(advertised)) announced = advertised;
#endif
            traceJoin = joinPacket(browserReceiveBuffer);
            if (traceJoin) local = node;
            if (ingressTraces < 32) {
                ++ingressTraces;
                trace = true;
                source = portAt(browserReceiveBuffer.bytes.data()+6);
                destination = portAt(browserReceiveBuffer.bytes.data()+8);
            }
        }
    }
#if defined(NFS_NETIPX18B_NATIVE_LOBBY) && defined(NFS_NETIPX17B) && !defined(SERVER_IPX17A_ROLE_PROBE)
    if (announced)
        NFS_DIAGNOSTIC(std::printf("[ipx-create-refresh] announced node=%012llx ms=%.3f\n",
                    static_cast<unsigned long long>(announced), emscripten_get_now()));
#endif
    if (trace) NFS_DIAGNOSTIC(std::printf("[netipx2] IPX arrival srcPort=%04x dstPort=%04x size=%u queued=%d\n",
                           source, destination, size-header, queued != 0));
    if (traceJoin)
        traceJoinPacket("queue", browserReceiveBuffer, local, false, queued, 0, queued != 0, 0);
}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_ipx_pop() {
    std::lock_guard<std::mutex> lock(mutex);
    if (outgoing.empty()) {
        drainScheduled = false;
        return 0;
    }
    browserSendBuffer = outgoing.front();
    outgoing.pop_front();
    return browserSendBuffer.size;
}

bool lobbyIgnoresCarProgress(WinApplication* app, const x86::CPU& cpu) {
    // EA's connected IPX frontend. The session or provider can remain set
    // briefly on exit, so also require the current network menu topology.
    if (cpu.terminate || !app->executionContextHeld(cpu) ||
        app->getMemory<U>(0x55e71c) != 1 || app->getMemory<U>(0x7a22e0) != 3 ||
        app->getMemory<U>(0x7a22e4) != 1)
        return false;
    const U topology = app->getMemory<U>(0x6fd3b0);
    return topology >= 2 && topology <= 4;
}

void refreshLobbyCarAppearance(WinApplication* app, const x86::CPU& cpu, unsigned car) {
#ifdef NFS_NEW_CAR_CATALOGUE
    constexpr auto capacity = car_catalogue::capacity;
    constexpr U tables[] = {car_catalogue::driverColours, car_catalogue::opponentColours + 16};
#else
    constexpr unsigned capacity = 49;
    constexpr U tables[] = {0x55506c, 0x555214};
#endif
    if (car >= capacity || !lobbyIgnoresCarProgress(app, cpu)) return;
    // The catalogue caches both native menu colours before the lobby opens.
    // Remove the reward-only grey when its availability query accepted the car.
    for (const U table : tables) {
        auto colour = app->getMemory<U>(table + car * sizeof(U));
        if (U(colour) == 0x908080) colour = 0xff649dfd;
    }
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx_offline() {
    std::lock_guard<std::mutex> lock(mutex);
    online = false;
#if defined(NFS_NETIPX17B) && !defined(SERVER_IPX17A_ROLE_PROBE)
    pendingNamedJoin.store(0);
#ifdef NFS_NETIPX18B_NATIVE_LOBBY
    createdRoomRefresh.cancel();
    createdRoomReady = createdRoomPublished = false;
    leaveRoomDirectory();
#endif
#endif
    outgoing.clear();
    changed.notify_all();
}

#if defined(NFS_NETIPX17B) && !defined(SERVER_IPX17A_ROLE_PROBE)
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_ipx17d_named_room_frontend(unsigned nativeJoin) {
#ifdef NFS_NETIPX18B_NATIVE_LOBBY
    nativeNamedRoomJoin.store(nativeJoin == 1, std::memory_order_relaxed);
#else
    if (nativeJoin) return 0;
#endif
    namedRoomFrontend.store(true, std::memory_order_relaxed);
    return 1;
}

static bool namedRoomMenu(WinApplication* app, const x86::CPU& cpu) {
    return namedRoomFrontend.load(std::memory_order_relaxed) && !cpu.terminate &&
        app->executionContextHeld(cpu) && app->getMemory<U>(0x55e71c) == 1 &&
        app->getMemory<U>(0x7a22e0) != 3;
}

bool requestRoomName(WinApplication* app, const x86::CPU& cpu) {
#ifdef NFS_NETIPX18B_NATIVE_LOBBY
    (void)app;
    (void)cpu;
    return false; // Keep the original 440040 → 444c20 dialog.
#else
    if (!namedRoomMenu(app, cpu)) return false;
    MAIN_THREAD_ASYNC_EM_ASM({ Module['showIpxRoomName'](); });
    return true;
#endif
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx17d_select_room(uint32_t first, uint32_t last) {
#ifdef NFS_NETIPX18B_NATIVE_LOBBY
    if (!first && !last) {
        std::lock_guard<std::mutex> lock(mutex);
        createdRoomRefresh.cancel();
        createdRoomReady = createdRoomPublished = false;
        pendingNamedJoin.store(0);
        return;
    }
#endif
    pendingNamedJoin.store(last <= 0xffffu ? uint64_t(first) | (uint64_t(last) << 32) : 0);
}

#ifdef NFS_NETIPX18B_NATIVE_LOBBY
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_ipx17d_assign_created_room(unsigned attempt, U first, U last) {
    std::lock_guard<std::mutex> lock(mutex);
    if (last > 0xffffu) return 0;
    const uint64_t node = uint64_t(first) | (uint64_t(last) << 32);
    if (!createdRoomRefresh.assign(attempt, node)) return 0;
    pendingNamedJoin.store(node);
    return 1;
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx17d_cancel_created_room(unsigned attempt) {
    std::lock_guard<std::mutex> lock(mutex);
    if (createdRoomRefresh.cancel(attempt)) {
        pendingNamedJoin.store(0);
        createdRoomReady = createdRoomPublished = false;
    }
}
#endif

struct NamedRoomList {
    U widget = 0, rows = 0;
    unsigned count = 0;
    static constexpr unsigned stride = 64;
};

static NamedRoomList namedRoomList(WinApplication* app) {
    const U widget = app->getMemory<U>(0x5556c8);
    const U list = app->getMemory<U>(0x5f3ff0);
    if (!range(widget, 0x50) || !range(list, 8)) return {};
    const auto count = app->getMemory<uint16_t>(list);
    const U rows = app->getMemory<U>(list + 4);
    if (!count || count > 2 || count != app->getMemory<U>(widget + 0x48) ||
        !range(rows, NamedRoomList::stride * count))
        return {};
    return {widget, rows, count};
}

static uint64_t namedRoomNode(WinApplication* app, U row) {
    // 43fdfb reads the address at +0x2c. 4f5880 places the IPX node
    // after the four network bytes and before the port.
    const U address = row + 0x2c;
    if (portAt(memory(app, address + 10)) != 0x4000) return 0;
    const Node host = nodeAt(memory(app, address + 4));
    uint64_t packed = 0;
    for (unsigned byte = 0; byte < host.size(); ++byte)
        packed |= uint64_t(host[byte]) << (8 * byte);
    return packed;
}

#ifdef NFS_NETIPX18B_NATIVE_LOBBY
static uint64_t directoryNode(const DirectoryRoom& room) {
    uint64_t value = 0;
    for (unsigned i = 0; i < room.node.size(); ++i) value |= uint64_t(room.node[i]) << (8*i);
    return value;
}

extern "C" EMSCRIPTEN_KEEPALIVE DirectoryRoom* nfs_ipx_created_room_buffer() {
    return &createdRoomInput;
}

extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_ipx_created_room_ready(unsigned attempt, U first, U last) {
    if (!directoryEnabled.load() || last > 0xffffu) return 0;
    std::lock_guard<std::mutex> lock(mutex);
    const uint64_t requested = uint64_t(first) | (uint64_t(last) << 32);
    if (!createdRoomRefresh.matches(attempt, requested) || pendingNamedJoin.load() != requested ||
        directoryNode(createdRoomInput) != requested || createdRoomReady)
        return 0;
    confirmedCreatedRoom = createdRoomInput;
    createdRoomReady = true;
    return 1;
}

static bool readyCreatedRoom() {
    std::lock_guard<std::mutex> lock(mutex);
    return createdRoomReady && !createdRoomPublished;
}

// The browser may deliver responses between menu iterations. Copy under
// the directory mutex and touch guest memory only on the native owner.
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx_directory_enable() {
    directoryEnabled.store(true);
}
extern "C" EMSCRIPTEN_KEEPALIVE DirectoryRoom* nfs_ipx_directory_buffer() {
    return directoryInput.data();
}
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_ipx_directory_result(unsigned generation, int count) {
    std::lock_guard<std::mutex> lock(directoryMutex);
    if (!directoryMenu || !directoryWaiting || generation != directoryGeneration ||
        count < -1 || count > int(directoryInbox.rooms.size()))
        return 0;
    directoryInbox = {};
    directoryInbox.failed = count < 0;
    if (count > 0) {
        directoryInbox.count = unsigned(count);
        std::copy_n(directoryInput.begin(), count, directoryInbox.rooms.begin());
    }
    directoryWaiting = false;
    directoryReady = true;
    return 1;
}

static void invalidateRoomDirectory(bool creating) {
    std::lock_guard<std::mutex> lock(directoryMutex);
    directoryMenu = directoryWaiting = directoryReady = false;
    directorySelectedRow = -1;
    directoryView = {};
    outstandingDirectoryJoin = 0;
    verifiedDirectoryNode = 0;
    directoryCreating = creating;
    directoryPresentation = DirectoryPresentation::Native;
}

void leaveRoomDirectory() {
    if (!directoryEnabled.load()) return;
    invalidateRoomDirectory(false);
    MAIN_THREAD_ASYNC_EM_ASM({ Module.clearRoomDirectoryNotice?.(); });
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx_directory_cancel_creation() {
    std::lock_guard<std::mutex> lock(directoryMutex);
    directoryCreating = false;
}

RoomDirectoryScope::RoomDirectoryScope(const x86::CPU& cpu) : previous(directorySearchCpu) {
    directorySearchCpu = &cpu;
}
RoomDirectoryScope::~RoomDirectoryScope() { directorySearchCpu = previous; }

bool roomDirectoryReady(WinApplication* app, const x86::CPU& cpu) {
    if (!directoryEnabled.load() || !namedRoomMenu(app, cpu) ||
        cpu.ecx != app->getMemory<U>(0x559230)) return false;
    {
        std::lock_guard<std::mutex> lock(directoryMutex);
        if (!directoryCreating) return directoryMenu && directoryReady;
    }
    return readyCreatedRoom();
}

bool useRoomDirectory(WinApplication* app, const x86::CPU& cpu) {
    constexpr U countAddress = 0x55e858, rowsAddress = 0x79fce0;
    if (!directoryEnabled.load() || !nativeNamedRoomJoin.load() || directorySearchCpu != &cpu ||
        !namedRoomMenu(app, cpu) || !range(rowsAddress, 3*NamedRoomList::stride) ||
        app->getMemory<U>(0x55e85c) != rowsAddress)
        return false;
    uint32_t request = 0;
    bool creating;
    {
        std::lock_guard<std::mutex> lock(directoryMutex);
        creating = directoryCreating;
    }
    if (creating) {
        std::lock_guard<std::mutex> lock(mutex);
        if (!createdRoomReady || createdRoomPublished || !pendingNamedJoin.load()) return false;
        const auto row = directoryGuestRow(confirmedCreatedRoom);
        std::memcpy(memory(app, rowsAddress), row.data(), row.size());
        app->getMemory<uint16_t>(countAddress) = 1;
        createdRoomPublished = true;
        return true;
    }

    DirectorySnapshot snapshot;
    bool published = false;
    const auto list = namedRoomList(app);
    const auto selected = list.count ? app->getMemory<U>(list.widget + 0x4c) : list.count;
    {
        std::lock_guard<std::mutex> lock(directoryMutex);
        directoryMenu = true;
        directorySelectedRow = -1;
        const auto previous = selected < list.count && selected < directoryView.count &&
            namedRoomNode(app, list.rows + selected * NamedRoomList::stride) == directoryNode(directoryView.rooms[selected])
            ? directoryView.rooms[selected].id : std::array<uint8_t, 16>{};
        if (directoryReady) {
            if (!directoryInbox.failed || !directoryView.count) directoryView = directoryInbox;
            published = true;
            directoryPresentation = directoryInbox.failed ? DirectoryPresentation::Error : DirectoryPresentation::Listed;
            const auto end = directoryView.rooms.begin() + directoryView.count;
            auto stillListed = [&](uint64_t node) {
                return std::any_of(directoryView.rooms.begin(), end,
                    [&](const DirectoryRoom& room) { return directoryNode(room) == node; });
            };
            if (outstandingDirectoryJoin && !stillListed(requestedDirectoryNode)) outstandingDirectoryJoin = 0;
            if (verifiedDirectoryNode && !stillListed(verifiedDirectoryNode)) verifiedDirectoryNode = 0;
            directoryReady = false;
        } else {
            if (!directoryWaiting) {
                if (!++directoryGeneration) ++directoryGeneration;
                request = directoryGeneration;
                directoryWaiting = true;
            }
            if (directoryPresentation == DirectoryPresentation::Native)
                directoryPresentation = DirectoryPresentation::Waiting;
        }
        snapshot = directoryView;
        for (unsigned i = 0; i < snapshot.count; ++i)
            if (previous == snapshot.rooms[i].id) directorySelectedRow = int(i);
    }
    app->getMemory<uint16_t>(countAddress) = uint16_t(snapshot.count);
    for (unsigned i = 0; i < snapshot.count; ++i) {
        const auto row = directoryGuestRow(snapshot.rooms[i]);
        std::memcpy(memory(app, rowsAddress + i*NamedRoomList::stride), row.data(), row.size());
    }
    if (request) {
        MAIN_THREAD_ASYNC_EM_ASM({ Module.readRoomDirectory($0); }, request);
    } else if (published) {
        NFS_DIAGNOSTIC(std::printf("[ipx-directory] native-list count=%u failed=%d ms=%.3f\n",
                    snapshot.count, snapshot.failed, emscripten_get_now()));
    }
    return true;
}

unsigned roomDirectoryRowLabel(WinApplication* app, U widget, U index, U original) {
    constexpr U labels = 0x79fce0 + 3*NamedRoomList::stride;
    constexpr unsigned labelSize = 24;
    if (!directoryEnabled.load() || widget != app->getMemory<U>(0x5556c8)) return original;
    std::lock_guard<std::mutex> lock(directoryMutex);
    if (!directoryMenu || directoryCreating || index >= directoryView.count ||
        original != 0x79fce0 + index * NamedRoomList::stride ||
        !range(labels, labelSize * directoryView.rooms.size())) return original;
    const auto& room = directoryView.rooms[index];
    const U label = labels + index * labelSize;
    std::snprintf(reinterpret_cast<char*>(memory(app, label)), labelSize, "%.11s    %u/%u",
                  room.name.data(), unsigned(room.humans), unsigned(room.capacity));
    return label;
}

void restoreRoomDirectorySelection(WinApplication* app, U widget) {
    if (!directoryEnabled.load() || widget != app->getMemory<U>(0x5556c8) || !range(widget, 0x50)) return;
    std::lock_guard<std::mutex> lock(directoryMutex);
    if (directorySelectedRow < 0 || directoryCreating) return;
    app->getMemory<U>(widget + 0x44) = unsigned(directorySelectedRow);
    app->getMemory<U>(widget + 0x4c) = unsigned(directorySelectedRow);
}

unsigned roomDirectoryEmptyText(WinApplication* app, U original) {
    if (!directoryEnabled.load()) return original;
    std::lock_guard<std::mutex> lock(directoryMutex);
    const char* text = directoryPresentation == DirectoryPresentation::Waiting ? "Looking for games..." :
                       directoryPresentation == DirectoryPresentation::Error ? "Room list unavailable" : nullptr;
    if (!text) return original;
    // The collector owns room for 20 entries. Directory snapshots use two.
    constexpr U scratch = 0x79fce0 + 2*NamedRoomList::stride;
    std::memcpy(memory(app, scratch), text, std::strlen(text)+1);
    return scratch;
}

static bool verifyDirectoryJoin(uint64_t node) {
    if (!directoryEnabled.load()) return false;
    std::array<uint32_t, 4> id{};
    uint32_t ticket = 0;
    {
        std::lock_guard<std::mutex> lock(directoryMutex);
        if (!directoryMenu) return false;
        if (outstandingDirectoryJoin || verifiedDirectoryNode) return true;
        for (unsigned i = 0; i < directoryView.count; ++i) {
            const auto& room = directoryView.rooms[i];
            if (directoryNode(room) != node) continue;
            std::memcpy(id.data(), room.id.data(), room.id.size());
            if (!++directoryTicket) ++directoryTicket;
            ticket = outstandingDirectoryJoin = directoryTicket;
            requestedDirectoryNode = node;
            break;
        }
    }
    if (ticket) {
        MAIN_THREAD_ASYNC_EM_ASM({
            Module.checkRoomDirectoryJoin($0, $1, $2, $3, $4, $5, $6);
        }, ticket, id[0], id[1], id[2], id[3], U(node), U(node>>32));
    }
    return true;
}

extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_ipx_directory_join_result(unsigned ticket, unsigned accepted) {
    std::lock_guard<std::mutex> lock(directoryMutex);
    if (!directoryMenu || !ticket || ticket != outstandingDirectoryJoin) return 0;
    outstandingDirectoryJoin = 0;
    if (accepted == 1) verifiedDirectoryNode = requestedDirectoryNode;
    return 1;
}

static uint64_t readyDirectoryJoin() {
    if (!directoryEnabled.load()) return 0;
    std::lock_guard<std::mutex> lock(directoryMutex);
    return verifiedDirectoryNode;
}
#endif

#ifdef NFS_NETIPX18B_NATIVE_LOBBY
bool createdRoomRefreshDue(WinApplication* app, const x86::CPU& cpu) {
    if (!nativeNamedRoomJoin.load(std::memory_order_relaxed) || !namedRoomMenu(app, cpu) ||
        cpu.ecx != app->getMemory<U>(0x559230))
        return false;
    uint64_t target;
    {
        std::lock_guard<std::mutex> lock(mutex);
        target = createdRoomRefresh.target();
    }
    if (!target) return false;
    const U widget = app->getMemory<U>(0x5556c8);
    if (!range(widget, 0x74)) return false;
    const auto list = namedRoomList(app);
    for (unsigned index = 0; index < list.count; ++index)
        if (namedRoomNode(app, list.rows + index * NamedRoomList::stride) == target) return false;
    return true;
}

void createdRoomSearchEntered(WinApplication* app, const x86::CPU& cpu) {
    if (!nativeNamedRoomJoin.load(std::memory_order_relaxed) || !namedRoomMenu(app, cpu) ||
        cpu.eax != app->getMemory<U>(0x5556c8))
        return;
    uint64_t node = 0;
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (!createdRoomReady) node = createdRoomRefresh.startSearch();
    }
    if (node)
        NFS_DIAGNOSTIC(std::printf("[ipx-create-refresh] search node=%012llx ms=%.3f\n",
                    static_cast<unsigned long long>(node), emscripten_get_now()));
}

void leaveCreatedRoomMenu() { nfs_ipx17d_cancel_created_room(0); }
#endif

bool requestRoomChoice(WinApplication* app, const x86::CPU& cpu) {
    if (resolvedRoomJoin == &cpu) {
        resolvedRoomJoin = nullptr;
        return false;
    }
    if (!namedRoomMenu(app, cpu)) return false;
    const auto list = namedRoomList(app);
#ifdef NFS_NETIPX18B_NATIVE_LOBBY
    if (nativeNamedRoomJoin.load(std::memory_order_relaxed)) {
        if (!list.count) return true;
        // 43fdef consumes the active EA selection. The list can be empty
        // by the time an older highlighted Join reaches this callback.
        const U row = app->getMemory<U>(list.widget + 0x4c);
        if (row >= list.count) return true;
        const auto node = namedRoomNode(app, list.rows + row * NamedRoomList::stride);
        if (!node || verifyDirectoryJoin(node)) return true;
        leaveCreatedRoomMenu();
        NFS_DIAGNOSTIC(std::printf("[ipx18b-native-room-join] selected=%u count=%u\n", row, list.count));
        return false;
    }
#endif
    std::array<std::array<U, 5>, 2> choices{};
    for (unsigned i = 0; i < list.count; ++i) {
        const U row = list.rows + i * NamedRoomList::stride;
        const auto node = namedRoomNode(app, row);
        choices[i] = {U(node), U(node >> 32), app->getMemory<U>(row),
                      app->getMemory<U>(row + 4), app->getMemory<U>(row + 8)};
    }
    MAIN_THREAD_ASYNC_EM_ASM({
        Module['showIpxRoomChoices']([[$0, $1, $2, $3, $4], [$5, $6, $7, $8, $9]]);
    }, choices[0][0], choices[0][1], choices[0][2], choices[0][3], choices[0][4],
       choices[1][0], choices[1][1], choices[1][2], choices[1][3], choices[1][4]);
    return true;
}

bool selectNamedRoom(WinApplication* app, const x86::CPU& cpu) {
    auto target = pendingNamedJoin.load();
    bool directoryJoin = false;
#ifdef NFS_NETIPX18B_NATIVE_LOBBY
    if (!target) {
        target = readyDirectoryJoin();
        directoryJoin = target != 0;
    }
#endif
    if (!target || !namedRoomMenu(app, cpu)) return false;
    const auto list = namedRoomList(app);
    for (unsigned index = 0; index < list.count; ++index) {
        if (namedRoomNode(app, list.rows + index * NamedRoomList::stride) != target) continue;
        bool directCreate = false;
        if (!directoryJoin && !pendingNamedJoin.compare_exchange_strong(target, 0)) return false;
#ifdef NFS_NETIPX18B_NATIVE_LOBBY
        {
            std::lock_guard<std::mutex> lock(mutex);
            directCreate = createdRoomPublished && directoryNode(confirmedCreatedRoom) == target;
        }
        leaveCreatedRoomMenu();
        if (directoryJoin) {
            std::lock_guard<std::mutex> lock(directoryMutex);
            if (verifiedDirectoryNode != target) return false;
            verifiedDirectoryNode = 0;
        }
#endif
        app->getMemory<U>(list.widget + 0x44) = index;
        app->getMemory<U>(list.widget + 0x4c) = index;
        // The generated CALL enters 43fdd0 immediately. That entry consumes
        // this marker before calling the original Join or yielding the VM.
        resolvedRoomJoin = &cpu;
        NFS_DIAGNOSTIC(std::printf("[%s] row=%u count=%u node=%012llx ms=%.3f source=%s\n",
                    directoryJoin ? "ipx-directory-native-join" : "ipx17d-auto-join",
                    index, list.count, static_cast<unsigned long long>(target), emscripten_get_now(),
                    directCreate ? "service" : directoryJoin ? "directory" : "ipx"));
        return true;
    }
    return false;
}

#ifdef NFS_NETIPX18B_NATIVE_LOBBY
static std::atomic<unsigned> nativeRoomStatus{0};
static std::atomic<unsigned> nativeRoomAssists{0xff};
static std::atomic<bool> nativeRoomTrafficEnabled{false};
static std::atomic<unsigned> nativeRoomTraffic{0};
static std::atomic<bool> nativeRestartOwner{false};

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx18b_restart_owner(unsigned allowed) {
    nativeRestartOwner.store(allowed == 1, std::memory_order_relaxed);
}

#ifdef NFS_NETIPX17D_TRAFFIC_STORAGE
extern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_ipx18b_enable_lobby_traffic() {
    nativeRoomTrafficEnabled.store(true, std::memory_order_relaxed);
    return 1;
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx18b_lobby_traffic(unsigned level) {
    if (!nativeRoomTrafficEnabled.load(std::memory_order_relaxed) ||
        level >= lobby_options::trafficPools.size()) return;
    ipx17d::configuredTrafficPool.store(lobby_options::trafficPools[level], std::memory_order_relaxed);
    nativeRoomTraffic.store(level, std::memory_order_relaxed);
}
#endif

bool nativeRoomJoinWidget(WinApplication* app, const x86::CPU& cpu) {
    const U widget = cpu.eax;
    if (!namedRoomMenu(app, cpu) || cpu.ecx != app->getMemory<U>(0x559230) ||
        !range(widget, 0x68) || app->getMemory<U>(widget) != 5 ||
        app->getMemory<U>(widget + 0x64) != 0x43fdd0)
        return false;
    const U nextMenu = app->getMemory<U>(widget + 0x40);
    constexpr char lobby[] = "mainmult";
    return range(nextMenu, sizeof(lobby)) &&
        std::memcmp(memory(app, nextMenu), lobby, sizeof(lobby)) == 0;
}

bool confirmNativeRoomName(WinApplication* app, const x86::CPU& cpu) {
    if (!namedRoomMenu(app, cpu)) return false;
    // 444c10 returns the typed text. The 44007c argument is the
    // initial pilot name, which is separate from the edited text.
    constexpr U name = 0x558b58;
    if (!range(name, 12)) return true;
    std::array<U, 3> words{};
    std::memcpy(words.data(), memory(app, name), 12);
    if (directoryEnabled.load()) {
        invalidateRoomDirectory(true);
        MAIN_THREAD_ASYNC_EM_ASM({ Module.clearRoomDirectoryNotice?.(); });
    }
    unsigned attempt = 0;
    if (nativeNamedRoomJoin.load(std::memory_order_relaxed)) {
        std::lock_guard<std::mutex> lock(mutex);
        attempt = createdRoomRefresh.begin();
        if (!attempt) return true;
    }
    MAIN_THREAD_ASYNC_EM_ASM({
        Module['createNativeIpxRoom']($0, $1, $2, $3);
    }, words[0], words[1], words[2], attempt);
    return true;
}

void traceNativeRoomName(WinApplication* app, const x86::CPU& cpu) {
    if ((cpu.eax == 1 || cpu.eax == 3) && namedRoomMenu(app, cpu))
        NFS_DIAGNOSTIC(std::printf("[ipx18b-name] action=%u selection=%u\n", unsigned(cpu.eax),
                    unsigned(app->getMemory<U>(0x558b3c))));
}

void traceNativeRoomMenu(WinApplication* app, const x86::CPU& cpu, U pc) {
    static unsigned remaining = 24;
    if (!remaining || !namedRoomFrontend.load(std::memory_order_relaxed) ||
        !app->executionContextHeld(cpu)) return;
    --remaining;
    NFS_DIAGNOSTIC(std::printf("[ipx18b-menu] pc=%x eax=%x phase=%u mode=%u dialog=%u ui=%x child=%u,%u\n",
        pc, unsigned(cpu.eax), unsigned(app->getMemory<U>(0x7a22e0)),
        unsigned(app->getMemory<U>(0x6fd3b0)), unsigned(app->getMemory<uint8_t>(0x558b10)),
        unsigned(app->getMemory<U>(0x559230)), unsigned(app->getMemory<U>(0x558a70)),
        unsigned(app->getMemory<U>(0x558a74))));
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx18b_lobby_status(unsigned status) {
    nativeRoomStatus.store(status, std::memory_order_relaxed);
    if (!status) nativeRoomAssists.store(0xff, std::memory_order_relaxed);
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx18b_lobby_assists(unsigned mask) {
    nativeRoomAssists.store(mask, std::memory_order_relaxed);
}

static bool namedRoomLobby(WinApplication* app, const x86::CPU& cpu) {
    return namedRoomFrontend.load(std::memory_order_relaxed) && !cpu.terminate &&
        app->executionContextHeld(cpu) && app->getMemory<U>(0x55e71c) == 1 &&
        app->getMemory<U>(0x7a22e0) == 3 && app->getMemory<U>(0x7a22e4) == 1 &&
        app->getMemory<U>(0x6fd3b0) == 4 &&
        app->getMemory<uint16_t>(0x7a2278) != 0 &&
        app->getMemory<uint16_t>(0x7a22da) == 0;
}

static bool nativeRoomOwner() {
    const unsigned status = nativeRoomStatus.load(std::memory_order_relaxed);
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
    if (status == lobby_options::invalidRacePopulation) return true;
#endif
    return status == 2 || status == 4 || status == 7 || status == 8;
}

bool nativeRoomMayEdit(WinApplication* app, const x86::CPU& cpu) {
    return namedRoomLobby(app, cpu) && nativeRoomOwner();
}

bool nativeRoomProfileMoved(WinApplication* app, const x86::CPU& cpu) {
    return namedRoomLobby(app, cpu) && ipx16b::dedicatedLobbyCapacity(app) &&
        app->getMemory<uint16_t>(0x7a22dc) == 0 && uint32_t(cpu.edi) < ipx16b::playerCapacity &&
        app->getMemory<U>(0x79f91c) != cpu.edi;
}

#ifdef NFS_GLIDE3_TOUCH_PREVIEW
bool nativeRoomRosterActive(WinApplication* app, const x86::CPU& cpu) {
    return namedRoomLobby(app, cpu) && ipx16b::dedicatedLobbyCapacity(app) &&
        range(ipx16b::slotMapStorage, 2 * ipx16b::playerCapacity) &&
        range(ipx16b::readyRows, ipx16b::readyBytes);
}

bool nativeRoomMayViewOpponent(WinApplication* app, const x86::CPU& cpu) {
    return namedRoomLobby(app, cpu) && app->getMemory<U>(0x6fd3b8) == 0;
}
#endif

bool keepNativeRoomOpponentModel(WinApplication* app, const x86::CPU& cpu) {
    if (!namedRoomLobby(app, cpu) || !nativeRoomTrafficEnabled.load(std::memory_order_relaxed) ||
        app->getMemory<U>(0x6fd3b8) != 0 || app->getMemory<uint8_t>(0x79f8f0) != 2 ||
        app->getMemory<uint8_t>(0x79f8f1) != 0 ||
        app->getMemory<U>(0x6fd4ac) != app->getMemory<uint8_t>(0x79f8f2))
        return false;

    // The native type-2 receiver has applied the HOST's model (including
    // EA's catalog-name lookup) and rival option. Preserve both when the
    // local setup screen would derive a rival option from the model.
    const unsigned rivalOption = app->getMemory<uint8_t>(0x79f908);
    if (rivalOption > 2) return false;
    app->getMemory<U>(0x6fd4d0) = rivalOption;
    app->getMemory<U>(0x559258) = rivalOption;
    app->getMemory<U>(0x55925c) = app->getMemory<U>(lobby_options::opponentAddress);
    return true;
}

bool applyNativeRoomAssistState(WinApplication* app, const x86::CPU& cpu) {
    if (!namedRoomLobby(app, cpu) || app->getMemory<U>(0x6fd3b8) != 0) return false;
    const unsigned mask = nativeRoomAssists.load(std::memory_order_relaxed);
    if (mask >= 64) return false;
    bool changed = false;
    for (unsigned i = 0; i < lobby_options::assists.size(); ++i) {
        auto option = app->getMemory<U>(lobby_options::assists[i]);
        const unsigned value = (mask >> i) & 1;
        if (option != value) {
            option = value;
            changed = true;
        }
    }
    return changed;
}

static bool guestLabel(WinApplication* app, U address, const char* label) {
    const auto length = std::strlen(label) + 1;
    return range(address, length) && std::memcmp(memory(app, address), label, length) == 0;
}

static bool trafficRow(WinApplication* app, U widget) {
    return nativeRoomTrafficEnabled.load(std::memory_order_relaxed) && range(widget, 0x14) &&
        guestLabel(app, app->getMemory<U>(widget + 0x10), "hostonly ASSISTS_BUTTON");
}

bool refreshNativeRoomTrafficButton(WinApplication* app, const x86::CPU& cpu, U widget) {
    if (!namedRoomLobby(app, cpu) || !trafficRow(app, widget)) return false;
    auto flags = app->getMemory<uint8_t>(widget + 4);
    if (nativeRoomOwner()) flags &= 0xfe;
    else flags |= 1;
    return true;
}

class TrafficLabels final : public win32::GenericResource {
public:
    static TrafficLabels* active;
    explicit TrafficLabels(WinApplication& app) : text(5 * stride) {
        constexpr std::array labels{"Off", "Original", "Medium", "High", "Rush Hour"};
        static_assert(labels.size() == lobby_options::trafficPools.size());
        for (unsigned i = 0; i < labels.size(); ++i)
            std::memcpy(memory(&app, address(i)), labels[i], std::strlen(labels[i]) + 1);
        active = this;
    }
    ~TrafficLabels() override { active = nullptr; }
    U address(unsigned level) const { return text.getBlockStart() + level * stride; }
    unsigned displayed = 0;
private:
    static constexpr unsigned stride = 16;
    MemMap text;
};

TrafficLabels* TrafficLabels::active = nullptr;

bool nativeRoomTrafficNeedsRefresh(WinApplication* app, const x86::CPU& cpu) {
    return TrafficLabels::active && namedRoomLobby(app, cpu) &&
        TrafficLabels::active->displayed != nativeRoomTraffic.load(std::memory_order_relaxed);
}

bool refreshNativeRoomTrafficValue(WinApplication* app, const x86::CPU& cpu, U widget) {
    if (!nativeRoomTrafficEnabled.load(std::memory_order_relaxed) || !namedRoomLobby(app, cpu) ||
        !range(widget, 0x40) || !guestLabel(app, app->getMemory<U>(widget + 0x10), "ASSISTS"))
        return false;
    if (!TrafficLabels::active) app->allocateResource(new TrafficLabels(*app));
    const unsigned level = nativeRoomTraffic.load(std::memory_order_relaxed);
    app->getMemory<U>(widget + 0x3c) = TrafficLabels::active->address(level);
    TrafficLabels::active->displayed = level;
    auto flags = app->getMemory<uint8_t>(widget + 4);
    if (nativeRoomOwner()) flags &= 0xfe;
    else flags |= 1;
    return true;
}

// The overlay installs this row in the isolated dedicated client's MEMFS.
static std::atomic<unsigned> voiceLobbyConfig{0};
enum VoiceLobbyBits : unsigned { voiceVisible = 4, voiceEditable = 8 };

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_ipx_lobby_voice(unsigned mode, unsigned visible, unsigned editable) {
    if (mode < 4)
        voiceLobbyConfig.store(mode | (visible ? voiceVisible : 0u) | (editable ? voiceEditable : 0u),
                               std::memory_order_relaxed);
}

static bool voiceLobbyRow(WinApplication* app, U widget, const char* link, U bytes,
                          unsigned voice) {
    return (voice & voiceVisible) && range(widget, bytes) &&
        guestLabel(app, app->getMemory<U>(widget + 0x10), link);
}

static void voiceLobbyFlags(WinApplication* app, U widget, unsigned voice) {
    auto flags = app->getMemory<uint8_t>(widget + 4);
    if ((voice & voiceEditable) && nativeRoomOwner()) flags &= 0xfe;
    else flags |= 1;
}

#ifdef NFS_GLIDE3_TOUCH_PREVIEW
class RoomChoiceLists final : public win32::GenericResource {
public:
    static RoomChoiceLists* active;
    static constexpr unsigned textId = 0x7f00;
    static constexpr std::array words{"Off", "Original", "Medium", "High", "Rush Hour",
        "Full", "Team", "Proximity", "None", "One", "Full Grid", "Select voice chat..."};
    explicit RoomChoiceLists(WinApplication& app) : storage(64 + words.size() * 32) {
        const uint16_t traffic[]{textId, textId + 1, textId + 2, textId + 3, textId + 4, 0};
        const uint16_t voice[]{textId, textId + 5, textId + 6, textId + 7, 0};
        const uint16_t number[]{textId + 8, textId + 9, textId + 10, 0};
        std::memcpy(memory(&app, labels(0)), traffic, sizeof(traffic));
        std::memcpy(memory(&app, labels(1)), voice, sizeof(voice));
        std::memcpy(memory(&app, labels(2)), number, sizeof(number));
        for (unsigned i = 0; i < words.size(); ++i)
            std::memcpy(memory(&app, text(i)), words[i], std::strlen(words[i]) + 1);
        active = this;
    }
    ~RoomChoiceLists() override { active = nullptr; }
    U selected(unsigned list) const { return storage.getBlockStart() + list * 4; }
    U labels(unsigned list) const { return storage.getBlockStart() + 16 + list * 16; }
    U text(unsigned row) const { return storage.getBlockStart() + 64 + row * 32; }
private:
    MemMap storage;
};
RoomChoiceLists* RoomChoiceLists::active = nullptr;

#ifdef NFS_ADDON_CAREER
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_room_track_choice(int row) {
    custom_event::roomSelectedTrack.store(row, std::memory_order_relaxed);
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_room_series_active(int active) {
    custom_event::roomSeriesActive.store(active != 0, std::memory_order_release);
}

extern "C" EMSCRIPTEN_KEEPALIVE void nfs_room_plan_presentation(unsigned mode, unsigned count,
                                                                  unsigned index, unsigned firstRow, unsigned laps) {
    const bool conversion = custom_event::roomConversionAvailable && mode == custom_event::conversionMode;
    if ((!conversion && mode != 1 && mode != 2) || count < 1 || count > 15 ||
        index >= count || firstRow >= 64 || (conversion && (count != 1 || laps > 64))) {
        custom_event::roomPlanPresentation.store(0, std::memory_order_release);
        return;
    }
    custom_event::roomPlanPresentation.store(mode | (count << 3) | (index << 7) | (firstRow << 11) |
                                             ((conversion ? laps : 0) << 17),
                                             std::memory_order_release);
}

class RoomTrackChoices final : public win32::GenericResource {
public:
    static inline RoomTrackChoices* active = nullptr;
    explicit RoomTrackChoices() { active = this; }
    ~RoomTrackChoices() override { active = nullptr; }
    U selected() const { return storage.getBlockStart(); }
    U labels() const { return selected() + 4; }
    const custom_event::Track* choice(unsigned index) const {
        return index < count ? model->at(rows[index]) : nullptr;
    }
    unsigned row(unsigned index) const { return rows[index]; }
    bool nextPage(unsigned index) {
        if (index >= count || rows[index] != next) return false;
        page = page + 7 < offered.size() ? page + 7 : 0;
        return true;
    }
    bool update(WinApplication* app) {
        model = &custom_event::menu(app);
        if (offered.empty()) {
            for (unsigned row = 0; model->at(row); ++row)
                offered.push_back(row);
        }
        const unsigned end = std::min(page + 7, unsigned(offered.size()));
        count = 0;
        unsigned current = app->getMemory<U>(0x6fd4ac);
        const int chosen = custom_event::roomSelectedTrack.load(std::memory_order_relaxed);
        if (chosen >= 0) current = unsigned(chosen);
        app->getMemory<U>(selected()) = 0;
        for (unsigned i = page; i < end; ++i) {
            rows[count] = offered[i];
            if (offered[i] == current) app->getMemory<U>(selected()) = count;
            app->getMemory<uint16_t>(labels() + 2 * count++) = custom_event::trackBase + offered[i];
        }
        if (offered.size() > 7) {
            rows[count] = next;
            app->getMemory<uint16_t>(labels() + 2 * count++) = nextText;
        }
        app->getMemory<uint16_t>(labels() + 2 * count) = 0;
        constexpr char prompt[] = "More Tracks...";
        std::memcpy(memory(app, promptAddress()), prompt, sizeof(prompt));
        return true;
    }
    U promptAddress() const { return labels() + 18; }
    static constexpr unsigned nextText = custom_event::trackBase + custom_event::capacity;

private:
    static constexpr unsigned next = custom_event::capacity;
    MemMap storage{4 + 18 + 16};
    custom_event::Menu* model = nullptr;
    std::vector<unsigned> offered;
    std::array<unsigned, 8> rows{};
    unsigned page = 0, count = 0;
};
#endif

static int roomChoiceList(WinApplication* app, U name) {
    if (guestLabel(app, name, "ipxtraffic")) return 0;
    if (guestLabel(app, name, "ipxvoice")) return 1;
    return -1;
}

bool resolveNativeRoomList(WinApplication* app, x86::CPU& cpu, bool labels) {
#ifdef NFS_ADDON_CAREER
    if (guestLabel(app, cpu.eax, "tracks") && namedRoomLobby(app, cpu) &&
        (!labels || range(cpu.edx, 4))) {
        if (!RoomTrackChoices::active) app->allocateResource(new RoomTrackChoices());
        auto& tracks = *RoomTrackChoices::active;
        if (tracks.update(app)) {
            if (labels) app->getMemory<U>(cpu.edx) = tracks.selected();
            cpu.eax = labels ? tracks.labels() : 0;
            cpu.esp += 4;
            return true;
        }
    }
#endif
    int list = roomChoiceList(app, cpu.eax);
    if (list < 0 && guestLabel(app, cpu.eax, "oppnumber") && namedRoomLobby(app, cpu) &&
        app->getMemory<U>(0x6fd3b8) == 0) list = 2;
    if (list < 0) return false;
    if (labels && !range(cpu.edx, 4)) return false; // Native out-parameter for the selected index.
    if (!RoomChoiceLists::active) app->allocateResource(new RoomChoiceLists(*app));
    auto& lists = *RoomChoiceLists::active;
    if (labels) {
        const auto voice = voiceLobbyConfig.load(std::memory_order_relaxed) & 3;
        app->getMemory<U>(lists.selected(0)) = nativeRoomTraffic.load(std::memory_order_relaxed);
        app->getMemory<U>(lists.selected(1)) = (voice + 1) % 4;
        app->getMemory<U>(cpu.edx) = list == 2 ? lobby_options::opponentCountOption : lists.selected(list);
    }
    cpu.eax = labels ? lists.labels(list) : 0; // No per-row font or enable table.
    cpu.esp += 4;
    return true;
}

bool resolveNativeRoomListText(WinApplication*, x86::CPU& cpu) {
#ifdef NFS_ADDON_CAREER
    if (RoomTrackChoices::active && cpu.eax == RoomTrackChoices::nextText) {
        cpu.eax = RoomTrackChoices::active->promptAddress();
        cpu.esp += 4;
        return true;
    }
#endif
    const unsigned row = uint32_t(cpu.eax) - RoomChoiceLists::textId;
    if (!RoomChoiceLists::active || row >= RoomChoiceLists::words.size()) return false;
    cpu.eax = RoomChoiceLists::active->text(row);
    cpu.esp += 4;
    return true;
}

bool useNativeRoomListSound(WinApplication* app, U widget) {
    return !range(widget, 0x64) || roomChoiceList(app, app->getMemory<U>(widget + 0x60)) < 0;
}

U nativeRoomListTitle(WinApplication* app, U widget, U original) {
    if (RoomChoiceLists::active && range(widget, 0x64) &&
        roomChoiceList(app, app->getMemory<U>(widget + 0x60)) == 1)
        return RoomChoiceLists::active->text(11);
    return original;
}
#endif

void drawNativeRoomVoice(WinApplication* app, const x86::CPU& cpu, U widget, U text) {
    const auto voice = voiceLobbyConfig.load(std::memory_order_relaxed);
    if (!namedRoomLobby(app, cpu) || !voiceLobbyRow(app, widget, "hostonly VOICE_CHAT_BUTTON", 0x14, voice))
        return;
    constexpr char label[] = "Voice Chat";
    if (range(text, sizeof(label))) std::memcpy(memory(app, text), label, sizeof(label));
}

class VoiceLobbyLabels final : public win32::GenericResource {
public:
    static VoiceLobbyLabels* active;
    explicit VoiceLobbyLabels(WinApplication& app) : text(4 * 16) {
        constexpr std::array words{"Full", "Team", "Proximity", "Off"};
        for (unsigned i = 0; i < words.size(); ++i)
            std::memcpy(memory(&app, address(i)), words[i], std::strlen(words[i]) + 1);
        active = this;
    }
    ~VoiceLobbyLabels() override { active = nullptr; }
    U address(unsigned mode) const { return text.getBlockStart() + mode * 16; }
private:
    MemMap text;
};

VoiceLobbyLabels* VoiceLobbyLabels::active = nullptr;

void refreshNativeRoomVoiceValue(WinApplication* app, const x86::CPU& cpu, U widget) {
    const auto voice = voiceLobbyConfig.load(std::memory_order_relaxed);
    if (!namedRoomLobby(app, cpu) || !voiceLobbyRow(app, widget, "VOICE_CHAT", 0x40, voice))
        return;
    if (!VoiceLobbyLabels::active) app->allocateResource(new VoiceLobbyLabels(*app));
    const auto label = VoiceLobbyLabels::active->address(voice & 3);
    auto text = app->getMemory<U>(widget + 0x3c);
    if (text != label) {
        text = label;
        NFS_DIAGNOSTIC(std::printf("[ipx-voice-native-label] mode=%u editable=%u\n", voice & 3,
                    unsigned((voice & voiceEditable) && nativeRoomOwner())));
    }
    voiceLobbyFlags(app, widget, voice);
}

bool handleNativeRoomVoice(WinApplication* app, const x86::CPU& cpu, U widget, U key) {
    const auto voice = voiceLobbyConfig.load(std::memory_order_relaxed);
    if ((key & 0xffff) != 13 || !namedRoomLobby(app, cpu) ||
        !voiceLobbyRow(app, widget, "hostonly VOICE_CHAT_BUTTON", 0x14, voice))
        return false;
    if ((voice & voiceEditable) && nativeRoomOwner() && !(app->getMemory<uint8_t>(widget + 4) & 1)) {
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
        return false; // The MEMFS menu supplies an EA cascade for this row.
#else
        MAIN_THREAD_ASYNC_EM_ASM({ Module['cycleNativeVoiceMode'](); });
#endif
    }
    return true;
}

#ifdef NFS_ADDON_CAREER
static bool canEditRoomTrackVariant(WinApplication* app, U operation) {
    const int row = custom_event::roomSelectedTrack.load(std::memory_order_relaxed);
    if (row < int(custom_event::originalCount) ||
        (custom_event::roomPlanPresentation.load(std::memory_order_acquire) & 7) ||
        app->getMemory<U>(0x6fd3b8) != 0)
        return false;
    const auto* track = custom_event::menu(app).at(unsigned(row));
    return track && (track->variants & (1u << (operation - lobby_options::reverseTrackOp)));
}
#endif

static const char* roomControlName(WinApplication* app, U widget, U offset) {
    if (!range(widget, offset + sizeof(U))) return nullptr;
    const U name = app->getMemory<U>(widget + offset);
    if (offset == 0x10) {
        if (guestLabel(app, name, "hostonly VOICE_CHAT_BUTTON")) return "Voice Chat";
        if (guestLabel(app, name, "hostonly MAIN_LOCATION_BUTTON")) return "Location";
        if (guestLabel(app, name, "hostonly NET_CLASS_BUTTON")) return "Class";
        if (guestLabel(app, name, "hostonly MAIN_OPPONENT_BUTTON")) return "Opponent";
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
        if (guestLabel(app, name, "hostonly OPPNUM")) return "Number";
        if (guestLabel(app, name, "hostonly  TRAFFIC_BUTTON") ||
            guestLabel(app, name, "hostonly TRAFFIC_BUTTON")) return "Legacy Traffic";
#endif
        if (guestLabel(app, name, "hostonly ASSISTS_BUTTON"))
            return trafficRow(app, widget) ? "Traffic" : "Assists";
        constexpr const char* assistButtons[] = {"hostonly disable1", "hostonly disable3",
            "hostonly disable5", "hostonly disable7", "hostonly disable9"};
        for (const char* button : assistButtons)
            if (guestLabel(app, name, button)) return "AssistOption";
#ifdef NFS_ADDON_CAREER
        if (guestLabel(app, name, "hostonly LOCATION_DIR_BUTTON")) return "Direction";
        if (guestLabel(app, name, "hostonly LOCATION_MIR_BUTTON")) return "Mirrored";
#endif
        if (guestLabel(app, name, "racenow")) return "Race";
    } else {
        if (guestLabel(app, name, "multracetype")) return "Mode";
        if (guestLabel(app, name, "tracks")) return "Tracks";
#ifdef NFS_ADDON_CAREER
        if (guestLabel(app, name, "direction")) return "Direction";
        if (guestLabel(app, name, "mirrored")) return "Mirrored";
#endif
        if (guestLabel(app, name, "classLimiter")) return "Class";
        if (guestLabel(app, name, "opcars")) return "Opponent";
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
        if (guestLabel(app, name, "oppnumber")) return "Number";
        if (guestLabel(app, name, "ipxtraffic")) return "Traffic";
        if (guestLabel(app, name, "ipxvoice")) return "Voice Chat";
        if (guestLabel(app, name, "traffic")) return "Legacy Traffic";
#endif
        constexpr const char* assistLists[] = {"braking", "collision", "traction", "bestline", "navigator", "steering"};
        for (const char* list : assistLists)
            if (guestLabel(app, name, list)) return "AssistOption";
    }
    return nullptr;
}

void refreshNativeRoomControl(WinApplication* app, const x86::CPU& cpu, U widget, U nameOffset) {
    if (!namedRoomLobby(app, cpu)) return;
    const char* name = roomControlName(app, widget, nameOffset);
    if (!name || std::strcmp(name, "Race") == 0) return;
    const auto mode = app->getMemory<U>(0x6fd3b8);
    bool allowed = nativeRoomOwner();
#ifdef NFS_ADDON_CAREER
    if (std::strcmp(name, "Direction") == 0 || std::strcmp(name, "Mirrored") == 0) {
        if (!addon_garage::equals(app, addon_garage::menuName(app), "location")) return;
        const auto operation = std::strcmp(name, "Direction") == 0
            ? lobby_options::reverseTrackOp : lobby_options::mirrorTrackOp;
        allowed = allowed && canEditRoomTrackVariant(app, operation);
    }
#endif
    if (std::strcmp(name, "Voice Chat") == 0)
        allowed = allowed && (voiceLobbyConfig.load(std::memory_order_relaxed) & voiceEditable);
    if (std::strcmp(name, "Class") == 0)
        allowed = allowed && lobby_options::permitted(lobby_options::classOp, 0, mode);
    if (std::strcmp(name, "Opponent") == 0)
        allowed = allowed && lobby_options::permitted(lobby_options::opponentOp, 0, mode);
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
    if (nameOffset == 0x10 && std::strcmp(name, "Opponent") == 0 && mode == 0) allowed = true;
    if (std::strcmp(name, "Number") == 0) {
        if (mode != 0) return;
        allowed = allowed && nativeRoomTrafficEnabled.load(std::memory_order_relaxed);
    }
#endif
    if (std::strcmp(name, "Assists") == 0 || std::strcmp(name, "AssistOption") == 0)
        allowed = allowed && mode == 0;
    if (std::strcmp(name, "Legacy Traffic") == 0)
        allowed = false; // The dedicated selector lives in the race lobby.
    auto flags = app->getMemory<uint8_t>(widget + 4);
    if (allowed) flags &= 0xfe;
    else flags |= 1;
}

void traceNativeRoomControl(WinApplication* app, const x86::CPU& cpu, U widget, U nameOffset, U key) {
    static unsigned remaining = 128; // Accessed while holding the guest VM.
    if (!remaining || !key || !namedRoomLobby(app, cpu)) return;
    if (const char* name = roomControlName(app, widget, nameOffset)) {
        --remaining;
        NFS_DIAGNOSTIC(std::printf("[ipx18b-native-control] widget=%s key=%x flags=%x status=%u\n", name, key,
                    unsigned(app->getMemory<uint8_t>(widget + 4)),
                    nativeRoomStatus.load(std::memory_order_relaxed)));
    }
}

static void sendNativeRoomRequest(U operation, U value) {
    MAIN_THREAD_ASYNC_EM_ASM({ Module['requestNativeRoomSetting']($0, $1); }, operation, value);
}

void drawNativeRoomTraffic(WinApplication* app, const x86::CPU& cpu, U widget, U text) {
    if (!namedRoomLobby(app, cpu) || !trafficRow(app, widget)) return;
    constexpr char label[] = "Traffic";
    if (range(text, sizeof(label))) std::memcpy(memory(app, text), label, sizeof(label));
}

bool handleNativeRoomTraffic(WinApplication* app, const x86::CPU& cpu, U widget, U key) {
    if ((key & 0xffff) != 13 || !namedRoomLobby(app, cpu) || !trafficRow(app, widget)) return false;
    if (nativeRoomOwner() && !(app->getMemory<uint8_t>(widget + 4) & 1)) {
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
        return false;
#else
        const unsigned level = nativeRoomTraffic.load(std::memory_order_relaxed);
        sendNativeRoomRequest(lobby_options::trafficOp, (level + 1) % lobby_options::trafficPools.size());
#endif
    }
    return true;
}

bool requestNativeRoomChoice(WinApplication* app, const x86::CPU& cpu, U destination, U ordinal) {
    // These are the original destinations in the tracks and multracetype
    // list descriptors. The lobby refresh continues to read EA's published values.
    constexpr U track = 0x6fd4ac;
    constexpr U mode = 0x5556d8;
#ifdef NFS_ADDON_CAREER
    if (custom_event::roomModeDestination(destination)) destination = mode;
    if (destination == mode && (ordinal == 6 || (ordinal == 7 && custom_event::roomConversionAvailable)) &&
        namedRoomLobby(app, cpu)) {
        if (nativeRoomMayEdit(app, cpu) && custom_event::roomEditorMode(app))
            custom_event::requestRoomEditor(ordinal == 7);
        return true; // Keep EA's selected race mode and IPX state unchanged.
    }
#endif
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
#ifdef NFS_ADDON_CAREER
    if (RoomTrackChoices::active && destination == RoomTrackChoices::active->selected() && namedRoomLobby(app, cpu)) {
        auto& tracks = *RoomTrackChoices::active;
        if (!nativeRoomOwner() || tracks.nextPage(ordinal) || !tracks.choice(ordinal)) return true;
        unsigned variants = 0;
        for (unsigned bit = 0; bit < 4; ++bit)
            if (app->getMemory<U>(0x6fd4c0 + 4 * bit)) variants |= 1u << bit;
        MAIN_THREAD_ASYNC_EM_ASM({ Module.selectNativeRoomTrack?.($0, $1, $2); },
            tracks.row(ordinal), U(app->getMemory<U>(0x6fd3b8)), variants);
        return true;
    }
#endif
    if (RoomChoiceLists::active && namedRoomLobby(app, cpu)) {
        const auto& lists = *RoomChoiceLists::active;
        if (destination == lists.selected(0) || destination == lists.selected(1)) {
            const bool voice = destination == lists.selected(1);
            if (nativeRoomOwner() && ordinal < (voice ? 4 : 5))
                sendNativeRoomRequest(voice ? 44 : lobby_options::trafficOp, voice ? (ordinal + 3) % 4 : ordinal);
            return true;
        }
    }
    if (destination == lobby_options::opponentCountOption && namedRoomLobby(app, cpu) &&
        app->getMemory<U>(0x6fd3b8) == 0 && nativeRoomTrafficEnabled.load(std::memory_order_relaxed)) {
        if (nativeRoomOwner() && ordinal <= 2 && app->getMemory<U>(destination) != ordinal)
            sendNativeRoomRequest(lobby_options::opponentNumberOp, ordinal);
        return true;
    }
#endif
    const unsigned operation = lobby_options::operation(destination);
    if (!operation && destination != track && destination != mode) return false;
    if (!namedRoomLobby(app, cpu)) return false;
    if (!nativeRoomOwner() || (app->getMemory<U>(destination) == ordinal
#ifdef NFS_ADDON_CAREER
        && !(destination == mode && (custom_event::roomPlanPresentation.load(std::memory_order_acquire) & 7))
#endif
        )) return true;
#ifdef NFS_ADDON_CAREER
    if (lobby_options::trackVariant(operation) && !canEditRoomTrackVariant(app, operation)) return true;
#endif
    if (operation) {
        if (lobby_options::permitted(operation, ordinal, app->getMemory<U>(0x6fd3b8)))
            sendNativeRoomRequest(operation, ordinal);
    } else if (ordinal <= 1) {
        sendNativeRoomRequest(destination == track ? 3 : 2, destination == track ? ordinal : 3 * ordinal);
    }
    return true;
}

bool cycleNativeRoomChoice(WinApplication* app, const x86::CPU& cpu, U destination,
                           U labels, U enabled) {
    const unsigned operation = lobby_options::operation(destination);
    if ((operation != lobby_options::classOp &&
         !(operation >= lobby_options::firstAssistOp && operation < lobby_options::assistStateOp) &&
         !lobby_options::trackVariant(operation)) ||
        !namedRoomLobby(app, cpu))
        return false;
    const unsigned count = operation == lobby_options::classOp ? 4 : 2;
    if (!nativeRoomOwner() || !range(labels, count * 2) || (enabled && !range(enabled, count * 2)))
        return true;
    const unsigned current = app->getMemory<U>(destination);
    if (current >= count) return true;
    for (unsigned step = 1; step < count; ++step) {
        const unsigned choice = (current + step) % count;
        if (app->getMemory<uint16_t>(labels + 2 * choice) &&
            (!enabled || app->getMemory<uint16_t>(enabled + 2 * choice))) {
            requestNativeRoomChoice(app, cpu, destination, choice);
            break;
        }
    }
    return true;
}

bool nativeRoomCanStart(WinApplication* app, const x86::CPU& cpu) {
    return namedRoomLobby(app, cpu) && nativeRoomStatus.load(std::memory_order_relaxed) == 4;
}

bool requestNativeRoomStart(WinApplication* app, const x86::CPU& cpu) {
    if (!nativeRoomCanStart(app, cpu)) return false;
    sendNativeRoomRequest(4, 0);
    return true;
}

static bool nativeRoomMayRestart(WinApplication* app, const x86::CPU& cpu) {
    return nativeRestartOwner.load(std::memory_order_relaxed) && namedRoomLobby(app, cpu) &&
        ipx17a::namedDedicatedRaceRoster(app, cpu) && app->getMemory<U>(0x7d3680) &&
        !app->getMemory<U>(0x7d369c) && int32_t(app->getMemory<U>(0x6fd3a0)) <= 1;
}

static bool restartWidget(WinApplication* app, U widget) {
    return range(widget, 0x14) && guestLabel(app, app->getMemory<U>(widget + 0x10), "PSE_RESTART");
}

bool showNativeRoomRestart(WinApplication* app, const x86::CPU& cpu, U widget) {
    if (!nativeRoomMayRestart(app, cpu) || !restartWidget(app, widget)) return false;
    app->getMemory<uint16_t>(widget + 4) &= 0xeffe;
    return true;
}

void drawNativeRoomRestart(WinApplication* app, const x86::CPU& cpu, U widget, U text) {
    if (!nativeRoomMayRestart(app, cpu) || !restartWidget(app, widget)) return;
    constexpr char label[] = "Restart";
    if (range(text, sizeof(label))) std::memcpy(memory(app, text), label, sizeof(label));
}

void routeNativeRoomRestart(WinApplication* app, x86::CPU& cpu) {
    if (cpu.eax != 2 || !nativeRoomMayRestart(app, cpu) || app->getMemory<U>(0x7d36a0) != 1) return;
    sendNativeRoomRequest(8, 0);
    // Only the HOST supplies a local action to the native coordinator.
    // This CLIENT keeps polling for the HOST's original phase 10.
    cpu.eax = 0;
}
#if NFS_CONVERSION_ROOM
void requestConversionResultsReturn(WinApplication* app, const x86::CPU& cpu) {
    if (nativeRestartOwner.load(std::memory_order_relaxed) && namedRoomLobby(app, cpu) &&
        app->getMemory<U>(0x6fd3b8) == 3 && app->getMemory<U>(0x7d369c) &&
        (custom_event::roomPlanPresentation.load(std::memory_order_acquire) & 7) == custom_event::conversionMode)
        sendNativeRoomRequest(10, 0);
}
#endif
#endif
#endif

bool dedicatedLobbyTransportReady() {
    const std::lock_guard<std::mutex> lock(mutex);
    return online && portUsed(0x0452) && portUsed(0x4000);
}

void install(WinApplication& app) {
#define IPX_IMPORT(address, method) app.replaceMethod(address, {"NET-IPX-1 " #method, &Wrapper<decltype(&method), &method>::stdcall})
    IPX_IMPORT(0x400a87, ioctl);
    IPX_IMPORT(0x400a8d, select);
    IPX_IMPORT(0x400a90, send);
    IPX_IMPORT(0x400a91, error);
    IPX_IMPORT(0x400a92, name);
    IPX_IMPORT(0x400a93, bind);
    IPX_IMPORT(0x400a96, option);
    IPX_IMPORT(0x400a97, receive);
    IPX_IMPORT(0x400a98, cleanup);
    IPX_IMPORT(0x400a99, closeSocket);
    IPX_IMPORT(0x400a9a, openSocket);
    IPX_IMPORT(0x400a9b, startup);
#undef IPX_IMPORT
    app.replaceMethod(0x400a14, {"IPX scoped EnterCriticalSection", &Wrapper<decltype(&enterCriticalSection), &enterCriticalSection>::stdcall});
    app.replaceMethod(0x400a48, {"IPX scoped LeaveCriticalSection", &Wrapper<decltype(&leaveCriticalSection), &leaveCriticalSection>::stdcall});
    originalMetrics = app.replaceMethod(0x400ab5, {"NET-IPX-1 SM_NETWORK", metrics});
    originalReceiver = app.replaceMethod(0x4f5b10, {"NET-IPX-1 RX entry", receiver});
}

void discoveryCheckpoint(WinApplication* app, const x86::CPU& cpu, unsigned pc) {
    Mutex::AdmissionSnapshot vm;
    const Mutex* vmMutex = app->getMemory<Mutex*>(cpu.efs + 8);
    const bool observed = vmMutex && vmMutex->tryAdmissionSnapshot(vm);
    NFS_DIAGNOSTIC(std::printf("[netipx2] discovery pc=%x fs=%x eax=%x esp=%x ip=%x terminate=%d vmAvailable=%d ownerEntry=%x depth=%u waiting=%u holdMs=%.1f ms=%.3f\n",
                pc, unsigned(cpu.efs), unsigned(cpu.eax), unsigned(cpu.esp), unsigned(cpu.ip),
                cpu.terminate, observed, vm.ownerEntry,
                vm.depth, vm.waiting, vm.holdMs, emscripten_get_now()));
    // The callback and the consumer both use EDX as an offset into the
    // original word array. The packet and mailbox remain owned by EA.
    if ((pc == 0x4a6c8b || pc == 0x4a6b60) && !(cpu.edx & 1) && range(0x7a2276, 2)) {
        const U peer = U(cpu.edx) / 2;
        if (peer && peer < app->getMemory<uint16_t>(0x7a2276))
            NFS_DIAGNOSTIC(std::printf("[netipx4] native ACK %s phase=%u peer=%u ms=%.3f\n",
                        pc == 0x4a6c8b ? "published" : "consumed", U(cpu.eax) & 0xffff, peer,
                        emscripten_get_now()));
    }
    if ((pc == 0x4a6ab0 || pc == 0x4a6b87) && cpu.ebp >= 4 && range(cpu.ebp - 4, 4) &&
        range(0x7a2276, 4)) {
        const bool host = pc == 0x4a6ab0;
        NFS_DIAGNOSTIC(std::printf("[netipx2] native barrier poll pc=%x phase=%u local=%u machines=%u peer=%u\n",
                    pc, U(app->getMemory<U>(cpu.ebp - 4)),
                    unsigned(app->getMemory<uint16_t>(0x7a2278)),
                    unsigned(app->getMemory<uint16_t>(0x7a2276)), host ? unsigned(cpu.esi) : 0));
    }
}

ClientJoinScope::ClientJoinScope(WinApplication* app, const x86::CPU& cpu)
    : active(!clientJoin.cpu && !cpu.terminate && cpu.eax == 0x7a0390 && cpu.ebx == 0xea616464 &&
             cpu.esp >= 44 && range(cpu.esp, sizeof(U)) && app->getMemory<U>(cpu.esp) == 0x88 &&
             range(0x55e71c, sizeof(U)) && U(app->getMemory<U>(0x55e71c)) == 1) {
    if (active) clientJoin = {app, &cpu, cpu.efs, cpu.esp};
}

ClientJoinScope::~ClientJoinScope() {
    if (active) clientJoin = {};
}

DiscoveryWaitScope::DiscoveryWaitScope(WinApplication* app, const x86::CPU& cpu, IpxWaitPurpose purpose)
    : active(!discoveryWait.cpu && (purpose == IpxWaitPurpose::Connect || cpu.eax == 1) &&
             cpu.esp >= 12 && !cpu.terminate &&
             range(0x55e71c, sizeof(U)) && range(0x79c1a4, sizeof(U)) &&
             U(app->getMemory<U>(0x55e71c)) == 1 &&
             (purpose != IpxWaitPurpose::PeerSetup || peerSetupContext(app, cpu))) {
    // CALL pushes its return slot. The native waiter then saves ECX and EDX.
    if (active) discoveryWait = {app, &cpu, cpu.efs, cpu.esp - 12, cpu.eax, 0, purpose,
                                 purpose == IpxWaitPurpose::PeerSetup ? U(cpu.esi) : 0};
}

DiscoveryWaitScope::~DiscoveryWaitScope() {
    if (active) discoveryWait = {};
}

void lobbyJoinCheckpoint(WinApplication* app, const x86::CPU& cpu) {
    // The caller is the pinned CALL in the CLIENT Join loop. Phase 3 stays
    // pending until the original session handler publishes its latch.
    if (cpu.terminate || !range(0x55e71c, sizeof(U)) || !range(0x7a2296, sizeof(uint16_t)) ||
        !range(0x7a22dc, 8) || app->getMemory<U>(0x55e71c) != 1 ||
        app->getMemory<U>(0x7a22e0) != 3 || app->getMemory<uint16_t>(0x7a2296) != 0 ||
        app->getMemory<uint16_t>(0x7a22dc) != 0) return;
    Mutex::AdmissionSnapshot vm;
    const Mutex* vmMutex = app->getMemory<Mutex*>(cpu.efs + 8);
    if (!vmMutex || !vmMutex->tryAdmissionSnapshot(vm) || vm.ownerEntry != 0x4f7fa0 ||
        vm.depth != 1 || !vm.waiting || !app->executionContextHeld(cpu)) return;
    app->unlockContext(cpu);
    app->lockContext(cpu);
    if (lobbyJoinHandoffTraces.fetch_add(1, std::memory_order_relaxed) < 12)
        NFS_DIAGNOSTIC(std::printf("[netipx2] lobby Join recovered pc=49e929 fs=%x waiting=%u ms=%.3f\n",
                    unsigned(cpu.efs), vm.waiting, emscripten_get_now()));
}

static thread_local const x86::CPU* dedicatedRestartCpu = nullptr;

DedicatedRestartScope::DedicatedRestartScope(const x86::CPU& cpu, bool enabled) : active(enabled) {
    if (!active) return;
    NFS2_ASSERT(!dedicatedRestartCpu);
    dedicatedRestartCpu = &cpu;
}

DedicatedRestartScope::~DedicatedRestartScope() {
    if (active) dedicatedRestartCpu = nullptr;
}

bool dedicatedRestartRoster(WinApplication* app, const x86::CPU& cpu, bool conversionResults) {
#ifdef NFS_NETIPX17B
    if (!ipx17a::namedDedicatedRaceRoster(app, cpu, conversionResults)) return false;
    const U machines = app->getMemory<uint16_t>(0x7a2276);
    if (!range(0x7a01e0, 4) || app->getMemory<U>(0x7a01e0) != machines - 1 ||
        !range(gates, machines * sizeof(uint16_t)) || !range(peers, machines * sizeof(U))) return false;
    std::array<bool, ipx16b::remoteCapacity> seen{};
    for (U machine = 1; machine < machines; ++machine) {
        const U remote = app->getMemory<U>(peers + 4 * machine);
        if (app->getMemory<uint16_t>(gates + 2 * machine) != 0 || !peerRecordMapped(remote) ||
            !app->getMemory<U>(remote + 36)) return false;
        const U index = (remote - peerArena) / peerRecordSize;
        if (index >= seen.size() || seen[index]) return false;
        seen[index] = true;
    }
    return true;
#else
    (void)app;
    (void)cpu;
    (void)conversionResults;
    return false;
#endif
}

BarrierScope::BarrierScope(WinApplication* app, const x86::CPU& cpu, unsigned callsite)
    : active(false) {
    if (barrierCall.cpu || cpu.terminate || cpu.esp < 28) return;
    struct Rule { U site, ticks, phase; int role; bool indexed = false; U callerAction = 0; };
    // A role of -1 is a shared call with a fixed phase. Resource loops give
    // each role its own caller and use the source index saved by the callee.
    static constexpr Rule rules[] = {
        {0x49acb1, 60, 1, -1}, {0x49acc0, 30, 1, -1},
        {0x49bb07, 60, 15, 1, true}, {0x49bb83, 60, 15, 0, true},
        {0x49bc3b, 60, 23, 1, true}, {0x49bc5c, 60, 23, 0, true},
        {0x49acea, 30, 31, -1},
        {0x474cae, 60, 13, -1}, {0x4c5f05, 90, 3, -1}, {0x4c5f9e, 30, 4, -1},
        {0x4c6429, 90, 5, -1}, {0x4c64c8, 60, 6, -1},
        {0x4c56c7, 30, 8, -1}, {0x4c588d, 20, 9, 1, false, 1},
        {0x4c58af, 20, 1, 1}, {0x4c5a0c, 20, 1, 0},
        {0x4c58cc, 20, 10, 1, false, 2},
        {0x4c590c, 20, 32, 1, false, 4},
        {0x4c594c, 20, 11, 1, false, 3},
        {0x4c556e, 120, 7, -1},
        {0x44e4f4, 40, 33, 1},
    };
    for (const auto& rule : rules) {
        if (rule.site != callsite || rule.ticks != cpu.eax) continue;
        const U source = cpu.ecx;
        U phase = rule.phase + (rule.indexed ? source : 0);
#ifdef NFS_NETIPX16B
        if (rule.indexed && ipx16b::nineInRace(app)) phase = ipx16b::resourcePhase(rule.phase, source);
#endif
#ifdef NFS_NETIPX17A_LOBBY_CAPACITY
        if (rule.indexed && ipx17a::fullDedicatedRaceRoster(app, cpu)) {
            if (!source || source > ipx16b::playerCapacity) return;
            phase = ipx16b::resourcePhase(rule.phase, source - 1);
        }
#endif
        if ((rule.callerAction && cpu.esi != rule.callerAction) ||
            (rule.indexed && source >= maxMachines) ||
            phase != cpu.edx || phase >= phaseSlots) return;
        // The CALL pushes a return slot and the callee saves five registers.
        barrierCall = {app, &cpu, cpu.efs, cpu.esp - 24, callsite, cpu.edx, source, rule.role, rule.indexed};
        active = true;
        return;
    }
}

BarrierScope::~BarrierScope() {
    if (active) barrierCall = {};
}

void barrierCheckpoint(WinApplication* app, const x86::CPU& cpu, unsigned pc) {
    if (cpu.terminate || barrierCall.app != app || barrierCall.cpu != &cpu ||
        barrierCall.fs != cpu.efs || barrierCall.frame != cpu.ebp ||
        (pc != 0x4a6ab0 && pc != 0x4a6b87)) return;
    if (!range(cpu.ebp - 4, 4) || app->getMemory<U>(cpu.ebp - 4) != barrierCall.phase ||
        !range(0x55e71c, 4) || app->getMemory<U>(0x55e71c) != 1 ||
        !range(0x7a2276, 0x71) || app->getMemory<U>(0x7a22e0) != 3 ||
        app->getMemory<uint16_t>(0x7a22dc) != 0) return;
    const U machines = app->getMemory<uint16_t>(0x7a2276);
    if (machines < 2 || machines > maxMachines) return;
#ifdef NFS_NETIPX16B
    if (machines == ipx16b::legacyMachines && !ipx16b::nineInRace(app)
#ifdef NFS_NETIPX17B
        && !ipx16b::dedicatedLobbyCapacity(app)
#endif
        ) return;
#endif
#ifdef NFS_NETIPX17A_LOBBY_CAPACITY
#ifdef NFS_NETIPX17B
    if (ipx16b::dedicatedLobbyCapacity(app) && machines > 8) {
#else
    if (machines == ipx16b::dedicatedMachines) {
#endif
        if (!ipx17a::fullDedicatedRaceRoster(app, cpu)) return;
        switch (barrierCall.site) {
        case 0x49acb1: case 0x49acc0: case 0x49bb07: case 0x49bb83:
        case 0x49bc3b: case 0x49bc5c: case 0x49acea: case 0x474cae:
        case 0x4c5f05: case 0x4c5f9e:
        case 0x4c6429: case 0x4c64c8:
        case 0x4c56c7: case 0x4c590c: case 0x4c556e:
            break;
#ifdef SERVER_IPX17A_ROLE_PROBE
        case 0x4c594c:
            // Action 3 enters the original Return barrier while paused.
            if (machines > frdprobe::nativeLobbyReturnCapacity + 1 ||
                !dedicatedRestartRoster(app, cpu) || !range(0x7d369c, 28) ||
                app->getMemory<U>(0x7d369c) != 0 || app->getMemory<U>(0x7d36a0) != 1 ||
                app->getMemory<U>(0x7d36b4) != 2)
                return;
            break;
        case 0x44e4f4:
            // Results enters Summary33 after Finish7 with the retained room roster.
            if (machines > frdprobe::nativeLobbyReturnCapacity + 1 ||
                frdprobe::resultsRoomPopulation != machines - 1 ||
                !dedicatedRestartRoster(app, cpu) || !range(0x7d369c, 28) ||
                app->getMemory<U>(0x7d369c) != 1 || app->getMemory<U>(0x7d36a0) != 0 ||
                app->getMemory<U>(0x7d36b4) != 0)
                return;
            break;
#endif
        case 0x4c58cc:
            if (dedicatedRestartCpu != &cpu || !dedicatedRestartRoster(app, cpu)) return;
            break;
        case 0x4c588d: case 0x4c58af: case 0x4c5a0c: {
            // Continue after native CLIENT retirement. Only the existing
            // HOST/CLIENT barriers decide which live peer needs an ACK.
            if (!range(gates, machines * sizeof(uint16_t))) return;
            bool retired = false;
            for (U machine = 1; machine < machines; ++machine) {
                const auto gate = uint16_t(app->getMemory<uint16_t>(gates + 2 * machine));
                if (gate > 2) return;
                retired |= gate != 0;
            }
            if (!retired) return;
            break;
        }
        default:
            return;
        }
    }
#endif
    const bool host = pc == 0x4a6ab0;
    const U local = app->getMemory<uint16_t>(0x7a2278);
    if (host != (app->getMemory<uint16_t>(0x7a22da) != 0) ||
        (host ? local != 0 : local == 0 || local >= machines)) return;
    if (barrierCall.role >= 0 && barrierCall.role != int(host)) return;
    if (barrierCall.site == 0x44e4f4 &&
        (!range(0x6fd3b0, 4) || int32_t(app->getMemory<U>(0x6fd3b0)) <= 1)) return;
    if (barrierCall.indexed && (barrierCall.source >= machines || !range(cpu.ebp + 12, 4) ||
                                app->getMemory<U>(cpu.ebp + 12) != barrierCall.source)) return;
    if ((barrierCall.site == 0x4c58af || barrierCall.site == 0x4c5a0c) &&
        (!range(0x56010c, 4) || app->getMemory<U>(0x56010c) != 0)) return;
    if (barrierCall.site == 0x4c58af &&
        (!range(0x7d36c4, 4) || app->getMemory<U>(0x7d36c4) != 0)) return;
    if (barrierCall.site == 0x4c56c7) {
        const U target = barrierCall.source;
        if (!target || !range(cpu.ebp + 12, 4) || app->getMemory<U>(cpu.ebp + 12) != target ||
            !range(0x7d36c0, 16) || !range(0x560108, 4) || !range(0x7d5714, 4) ||
            app->getMemory<U>(0x7d36c0) == 0 || app->getMemory<U>(0x7d36c8) != target ||
            app->getMemory<U>(0x7d36cc) != target || app->getMemory<U>(0x560108) != 1 ||
            int32_t(app->getMemory<U>(0x7d5714)) < int32_t(target)) return;
    }
    const U peer = host ? U(cpu.esi) : 0;
    if (host) {
        // EA advances ESI after each remote and uses the same index to look
        // up its connection, eligibility gate and ACK mailbox.
        if (peer == 0 || peer >= machines || !range(peers + 4, (machines - 1) * 4) ||
            app->getMemory<uint16_t>(gates + 2 * peer) != 0 ||
            app->getMemory<uint16_t>(acks + 2 * peer) == barrierCall.phase) return;
        const U remote = app->getMemory<U>(peers + 4 * peer);
        if (!peerRecordMapped(remote) || app->getMemory<U>(remote + 36) == 0) return;
        for (U other = 1; other < machines; ++other)
            if (other != peer && app->getMemory<uint16_t>(gates + 2 * other) == 0 &&
                app->getMemory<U>(peers + 4 * other) == remote) return;
    } else if (!peerRecordMapped(peerArena) || app->getMemory<U>(peerArena + 36) == 0 ||
               app->getMemory<uint16_t>(0x7a229c) == barrierCall.phase) return;
    Mutex::AdmissionSnapshot vm;
    const Mutex* vmMutex = app->getMemory<Mutex*>(cpu.efs + 8);
    if (!vmMutex || !vmMutex->tryAdmissionSnapshot(vm) || vm.ownerEntry != 0x4f7fa0 ||
        vm.depth != 1 || !vm.waiting || !app->executionContextHeld(cpu)) return;
    app->unlockContext(cpu);
    app->lockContext(cpu);
    if (barrierHandoffTraces[barrierCall.phase][peer].fetch_add(1, std::memory_order_relaxed) < 4)
        NFS_DIAGNOSTIC(std::printf("[netipx2] Barrier recovered site=%x host=%u pc=%x phase=%u local=%u peer=%u waiting=%u ms=%.3f\n",
                    barrierCall.site, host, pc, barrierCall.phase, local, peer, vm.waiting, emscripten_get_now()));
}

void discoveryWaitCheckpoint(WinApplication* app, const x86::CPU& cpu, unsigned pc) {
    if (pc != 0x4e772d || &cpu != discoveryWait.cpu || app != discoveryWait.app ||
        cpu.efs != discoveryWait.fs || cpu.esp != discoveryWait.stack || cpu.terminate) return;
    const auto tick = U(app->getMemory<U>(0x79c1a4));
    const auto deadline = U(cpu.ecx);
    const bool connect = discoveryWait.purpose == IpxWaitPurpose::Connect;
    const bool setup = discoveryWait.purpose == IpxWaitPurpose::PeerSetup;
    if (discoveryWait.iterations < 1048576) {
        const auto iteration = ++discoveryWait.iterations;
        const bool sample = iteration == 1 || iteration == 2 || iteration == 4096 ||
            iteration == 65536 || iteration == 1048576;
        auto& traceBudget = setup ? setupWaitTraces : connect ? joinWaitTraces : discoveryWaitTraces;
        if (sample && traceBudget.fetch_add(1, std::memory_order_relaxed) < 32) {
            NFS_DIAGNOSTIC(std::printf("[netipx2] %s tick wait iteration=%u tick=%u deadline=%u\n",
                        setup ? "IPX provider setup" : connect ? "IPX connect" : "discovery",
                        iteration, tick, deadline));
            discoveryCheckpoint(app, cpu, pc);
            if (setup && range(cpu.esi, 0x28)) {
                NFS_DIAGNOSTIC(std::printf("[netipx2] IPX provider setup record=%x descriptor=%x callback=%x status=%x ebp=%x\n",
                            unsigned(cpu.esi), U(app->getMemory<U>(cpu.esi + 4)),
                            U(app->getMemory<U>(cpu.esi + 0x18)),
                            U(app->getMemory<U>(cpu.esi + 0x24)), unsigned(cpu.ebp)));
            }
        }
    }
    // Match the signed comparison and completion flag of the original loop.
    if (int32_t(tick) >= int32_t(deadline) || cpu.edx != 0 || U(app->getMemory<U>(0x55e71c)) != 1) return;
    if (connect && (clientJoin.app != app || clientJoin.cpu != &cpu || clientJoin.fs != cpu.efs ||
                    clientJoin.stack - 44 != cpu.esp || int32_t(discoveryWait.ticks) <= 0 ||
                    !range(0x566ddc, sizeof(U)) || app->getMemory<U>(0x566ddc) != discoveryWait.ticks)) return;
    if (setup && (cpu.esi != discoveryWait.setupRecord || !peerSetupContext(app, cpu))) return;
    Mutex::AdmissionSnapshot vm;
    const Mutex* vmMutex = app->getMemory<Mutex*>(cpu.efs + 8);
    if (!vmMutex || !vmMutex->tryAdmissionSnapshot(vm) || vm.ownerEntry != 0x4f7fa0 ||
        vm.depth != 1 || !vm.waiting || !app->executionContextHeld(cpu)) return;

    auto& handoffBudget = setup ? setupHandoffTraces : connect ? joinHandoffTraces : discoveryHandoffTraces;
    const bool trace = handoffBudget.fetch_add(1, std::memory_order_relaxed) < 12;
    const char* waitName = setup ? "IPX peer setup" : connect ? "Join" : "SAP";
    if (setup) {
        const U slot = (discoveryWait.setupRecord - peerArena) / peerRecordSize;
        if (setupRecordTraces[slot].fetch_add(1, std::memory_order_relaxed) == 0)
            NFS_DIAGNOSTIC(std::printf("[netipx4] native peer setup handoff site=51d63f record=%x tick=%u deadline=%u waiting=%u ms=%.3f\n",
                        discoveryWait.setupRecord, tick, deadline, vm.waiting, emscripten_get_now()));
    }
    if (trace) NFS_DIAGNOSTIC(std::printf("[netipx2] %s wait handoff tick=%u deadline=%u waiting=%u\n", waitName, tick, deadline, vm.waiting));
    // The audited send has left its critical section. Keep the native CPU and
    // timer state intact, and reacquire through the existing FIFO.
    app->unlockContext(cpu);
    app->lockContext(cpu);
    if (trace) NFS_DIAGNOSTIC(std::printf("[netipx2] %s wait recovered tick=%u\n", waitName, U(app->getMemory<U>(0x79c1a4))));
}
}
