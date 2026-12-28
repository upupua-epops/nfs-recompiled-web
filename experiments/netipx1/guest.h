#pragma once

namespace win32 { class WinApplication; }
namespace x86 { struct CPU; }
namespace netipx1 {
void install(win32::WinApplication&);
void prepareUnifiedTransport(win32::WinApplication*, x86::CPU&);
bool dedicatedLobbyTransportReady();
bool inNativeIpxReceiver(const win32::WinApplication*, const x86::CPU&);
void discoveryCheckpoint(win32::WinApplication*, const x86::CPU&, unsigned pc);
void discoveryWaitCheckpoint(win32::WinApplication*, const x86::CPU&, unsigned pc);
void lobbyJoinCheckpoint(win32::WinApplication*, const x86::CPU&);
void barrierCheckpoint(win32::WinApplication*, const x86::CPU&, unsigned pc);
void receiverCheckpoint(win32::WinApplication*, const x86::CPU&, unsigned stage);
void dispatchReceivedPacket(win32::WinApplication*, x86::CPU&);
bool requestRoomName(win32::WinApplication*, const x86::CPU&);
bool requestRoomChoice(win32::WinApplication*, const x86::CPU&);
bool selectNamedRoom(win32::WinApplication*, const x86::CPU&);
bool lobbyIgnoresCarProgress(win32::WinApplication*, const x86::CPU&);
void refreshLobbyCarAppearance(win32::WinApplication*, const x86::CPU&, unsigned car);
#ifdef NFS_NETIPX18B_NATIVE_LOBBY
bool confirmNativeRoomName(win32::WinApplication*, const x86::CPU&);
class RoomDirectoryScope {
public:
    explicit RoomDirectoryScope(const x86::CPU&);
    ~RoomDirectoryScope();
    RoomDirectoryScope(const RoomDirectoryScope&) = delete;
    RoomDirectoryScope& operator=(const RoomDirectoryScope&) = delete;
private:
    const x86::CPU* previous;
};
bool useRoomDirectory(win32::WinApplication*, const x86::CPU&);
bool roomDirectoryReady(win32::WinApplication*, const x86::CPU&);
unsigned roomDirectoryEmptyText(win32::WinApplication*, unsigned original);
unsigned roomDirectoryRowLabel(win32::WinApplication*, unsigned widget, unsigned index, unsigned original);
void restoreRoomDirectorySelection(win32::WinApplication*, unsigned widget);
void leaveRoomDirectory();
bool createdRoomRefreshDue(win32::WinApplication*, const x86::CPU&);
void createdRoomSearchEntered(win32::WinApplication*, const x86::CPU&);
void leaveCreatedRoomMenu();
bool nativeRoomJoinWidget(win32::WinApplication*, const x86::CPU&);
void traceNativeRoomName(win32::WinApplication*, const x86::CPU&);
void traceNativeRoomMenu(win32::WinApplication*, const x86::CPU&, unsigned pc);
void refreshNativeRoomControl(win32::WinApplication*, const x86::CPU&, unsigned widget,
                              unsigned listNameOffset);
void traceNativeRoomControl(win32::WinApplication*, const x86::CPU&, unsigned widget,
                            unsigned nameOffset, unsigned key);
bool requestNativeRoomChoice(win32::WinApplication*, const x86::CPU&, unsigned destination,
                             unsigned ordinal);
bool cycleNativeRoomChoice(win32::WinApplication*, const x86::CPU&, unsigned destination,
                           unsigned labels, unsigned enabled);
bool nativeRoomMayEdit(win32::WinApplication*, const x86::CPU&);
bool nativeRoomProfileMoved(win32::WinApplication*, const x86::CPU&);
#ifdef NFS_GLIDE3_TOUCH_PREVIEW
bool nativeRoomRosterActive(win32::WinApplication*, const x86::CPU&);
bool nativeRoomMayViewOpponent(win32::WinApplication*, const x86::CPU&);
bool resolveNativeRoomList(win32::WinApplication*, x86::CPU&, bool labels);
bool resolveNativeRoomListText(win32::WinApplication*, x86::CPU&);
bool useNativeRoomListSound(win32::WinApplication*, unsigned widget);
unsigned nativeRoomListTitle(win32::WinApplication*, unsigned widget, unsigned original);
#endif
bool keepNativeRoomOpponentModel(win32::WinApplication*, const x86::CPU&);
bool applyNativeRoomAssistState(win32::WinApplication*, const x86::CPU&);
void drawNativeRoomVoice(win32::WinApplication*, const x86::CPU&, unsigned widget, unsigned text);
bool handleNativeRoomVoice(win32::WinApplication*, const x86::CPU&, unsigned widget, unsigned key);
void refreshNativeRoomVoiceValue(win32::WinApplication*, const x86::CPU&, unsigned widget);
void drawNativeRoomTraffic(win32::WinApplication*, const x86::CPU&, unsigned widget, unsigned text);
bool refreshNativeRoomTrafficButton(win32::WinApplication*, const x86::CPU&, unsigned widget);
bool refreshNativeRoomTrafficValue(win32::WinApplication*, const x86::CPU&, unsigned widget);
bool nativeRoomTrafficNeedsRefresh(win32::WinApplication*, const x86::CPU&);
bool handleNativeRoomTraffic(win32::WinApplication*, const x86::CPU&, unsigned widget, unsigned key);
bool nativeRoomCanStart(win32::WinApplication*, const x86::CPU&);
bool requestNativeRoomStart(win32::WinApplication*, const x86::CPU&);
bool showNativeRoomRestart(win32::WinApplication*, const x86::CPU&, unsigned widget);
void drawNativeRoomRestart(win32::WinApplication*, const x86::CPU&, unsigned widget, unsigned text);
void routeNativeRoomRestart(win32::WinApplication*, x86::CPU&);
#if NFS_CONVERSION_ROOM
void requestConversionResultsReturn(win32::WinApplication*, const x86::CPU&);
#endif
#endif
class DedicatedRestartScope {
public:
    DedicatedRestartScope(const x86::CPU&, bool enabled);
    ~DedicatedRestartScope();
    DedicatedRestartScope(const DedicatedRestartScope&) = delete;
    DedicatedRestartScope& operator=(const DedicatedRestartScope&) = delete;
private:
    bool active;
};
bool dedicatedRestartRoster(win32::WinApplication*, const x86::CPU&, bool conversionResults = false);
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
