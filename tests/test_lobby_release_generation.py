#!/usr/bin/env python3
"""Exercise the compiled retirement witness with controlled native row state."""

from pathlib import Path
import subprocess
import tempfile


lab = Path(__file__).resolve().parents[1]
header = lab / 'experiments/netipx1/server-1b/ipx17a_role_boundary.h'
body = header.read_text().split('// Native 49eb30', 1)[1].split('inline void observeLobbyRelease', 1)[0]
body = '// Native 49eb30' + body
fixture = r'''
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <unordered_map>
namespace x86 { struct CPU { uint32_t eax, ebx; }; }
namespace win32 {
struct WinApplication {
    std::unordered_map<uint32_t, uint32_t> words;
    std::unordered_map<uint32_t, uint16_t> shorts;
    bool owns = true;
    bool executionContextHeld(const x86::CPU&) { return owns; }
    template<class T> T& getMemory(uint32_t address) {
        if constexpr (sizeof(T) == 4) return words[address];
        else return shorts[address];
    }
};
struct MemMap { static bool containsRange(uint32_t, unsigned) { return true; } };
}
namespace ipx16b {
constexpr uint32_t peerRecords = 0x8000, peerRecordSize = 108;
constexpr unsigned remoteCapacity = 16;
bool dedicatedLobbyCapacity(win32::WinApplication*) { return true; }
}
inline bool lobbyEmptyGrace = true;
'''
checks = r'''
int main() {
    win32::WinApplication app;
    x86::CPU row{ipx16b::peerRecords, ipx16b::peerRecords};
    x86::CPU other{row.eax + ipx16b::peerRecordSize, row.ebx + ipx16b::peerRecordSize};
    app.getMemory<uint32_t>(0x6fd3b0) = 4;
    app.getMemory<uint32_t>(0x7a22e0) = 3;
    app.getMemory<uint16_t>(0x7a22da) = 1;
    auto& count = app.getMemory<uint32_t>(0x7a01e0);
    count = 2;
    beginLobbyPeerSetup(&app, row);
    auto generation = lobbyPeers[0].generation;
    assert(!lobbyPeerReleaseAlreadyCompleted(&app, row));
    completeLobbyPeerRelease(&app, row, 0, generation, 2);
    assert(!lobbyPeerReleaseAlreadyCompleted(&app, row));
    count = 1;
    completeLobbyPeerRelease(&app, row, 0, generation, 2);
    assert(lobbyPeerReleaseAlreadyCompleted(&app, row));
    assert(!lobbyPeerReleaseAlreadyCompleted(&app, other));
    assert(count == 1);
    app.owns = false;
    assert(!lobbyPeerReleaseAlreadyCompleted(&app, row));
    app.owns = true;
    beginLobbyPeerSetup(&app, row);
    completeLobbyPeerRelease(&app, row, 0, generation, 2);
    assert(!lobbyPeerReleaseAlreadyCompleted(&app, row));
    puts("PASS completion, idempotence, distinct peer, VM guard, and reused row");
}
'''
with tempfile.TemporaryDirectory(prefix='nfs-lobby-release-') as name:
    source = Path(name) / 'lifetime.cpp'
    binary = Path(name) / 'lifetime'
    source.write_text(fixture + body + checks)
    subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', '-Werror', str(source), '-o', str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
