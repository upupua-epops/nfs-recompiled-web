#pragma once

namespace win32 { class WinApplication; }
namespace x86 { struct CPU; }
namespace netipx1 {
void install(win32::WinApplication&);
void discoveryCheckpoint(win32::WinApplication*, const x86::CPU&, unsigned pc);
void discoveryWaitCheckpoint(win32::WinApplication*, const x86::CPU&, unsigned pc);
void lobbyJoinCheckpoint(win32::WinApplication*, const x86::CPU&);
void barrierCheckpoint(win32::WinApplication*, const x86::CPU&, unsigned pc);
void receiverCheckpoint(win32::WinApplication*, const x86::CPU&, unsigned stage);
void dispatchReceivedPacket(win32::WinApplication*, x86::CPU&);
enum class IpxWaitPurpose { Discovery, Connect, PeerSetup };

class ClientJoinScope {
public:
    ClientJoinScope(win32::WinApplication*, const x86::CPU&);
    ~ClientJoinScope();
    ClientJoinScope(const ClientJoinScope&) = delete;
    ClientJoinScope& operator=(const ClientJoinScope&) = delete;
private:
    bool active;
};

class DiscoveryWaitScope {
public:
    DiscoveryWaitScope(win32::WinApplication*, const x86::CPU&, IpxWaitPurpose = IpxWaitPurpose::Discovery);
    ~DiscoveryWaitScope();
    DiscoveryWaitScope(const DiscoveryWaitScope&) = delete;
    DiscoveryWaitScope& operator=(const DiscoveryWaitScope&) = delete;
private:
    bool active;
};

class BarrierScope {
public:
    BarrierScope(win32::WinApplication*, const x86::CPU&, unsigned callsite);
    ~BarrierScope();
    BarrierScope(const BarrierScope&) = delete;
    BarrierScope& operator=(const BarrierScope&) = delete;
private:
    bool active;
};
}
