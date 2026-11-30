"""Exercise the actual lobby adapters with an explicit byte-addressed memory double."""
import argparse
from pathlib import Path
import re
import subprocess
ROOT = Path(__file__).resolve().parents[1]

def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--output', type=Path, required=True)
    cli.add_argument('--compiler', default='em++')
    cli.add_argument('--node', default='node')
    args = cli.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    role = (ROOT/'experiments/netipx1/server-1b/ipx17a_role_boundary.h').read_text()
    race = (ROOT/'experiments/netipx1/ipx17a_race_roster.h').read_text()
    def function(source, name):
        found = re.findall(r'inline [^\n]+\b'+name+r'\([^\n]*(?:\n[^\n{]*)?\) \{.*?\n}', source, re.S)
        if len(found) != 1: raise ValueError(f'Expected one production function {name}: {len(found)}')
        return found[0]+'\n'
    source = '''#include <cpu.h>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <vector>
#include <type_traits>
namespace win32 {
struct MemMap { static bool containsRange(uint32_t a,uint32_t n) { return a>=0x400000 && uint64_t(a)+n<=0xb83000; } };
struct WinApplication {
 std::vector<uint8_t> memory=std::vector<uint8_t>(0xb83000);
 bool held=true;
 template<class T> auto& getMemory(uint32_t a) { using V=std::conditional_t<std::is_void_v<T>,uint8_t,T>;assert(MemMap::containsRange(a,sizeof(V)));return *reinterpret_cast<V*>(memory.data()+a); }
 bool executionContextHeld(const x86::CPU&) { return held; }
}; }
#include "ipx16b_layout.h"
#include "lobby_slot_order.h"
namespace ipx16b {
inline bool fixtureDedicated=true;
unsigned lobbyCapacity(win32::WinApplication*) { return fixtureDedicated?dedicatedMachines:legacyMachines; }
bool dedicatedLobbyCapacity(win32::WinApplication*) { return fixtureDedicated; }
uint32_t liveSlotMap(win32::WinApplication*) { return slotMapStorage; }
}
namespace ipx17a {
inline bool dedicatedLobby=true, testRaceConfiguration=true, lobbyMigrationActive=true;
inline constexpr uint16_t emptySlot=0xffff;
inline constexpr unsigned legacySlots=8;
inline constexpr uint32_t machineCountAddress=0x7a2276,localMachineAddress=0x7a2278;
inline netipx1::LobbySlotOrder<ipx16b::playerCapacity> lobbySlotOrder;
inline uint32_t slotMapAddress(win32::WinApplication*) { return ipx16b::slotMapStorage; }
'''
    struct = re.search(r'struct RaceRoster \{.*?\n};',race,re.S)
    if not struct: raise ValueError('Missing native roster descriptor')
    source += struct[0]+'\n'
    scope = re.search(r'struct LobbyMigrationScope \{.*?\n};', role, re.S)
    if not scope: raise ValueError('Missing production lobby lifetime scope')
    source += scope[0]+'\n'
    for name in ['livePeerRecord','lobbyPlayerRows','publishedLobbyPopulation','clearInitialRosterNames',
                 'separateLobbySlots','lobbyPeersReady','discardStaleLobbyProfile']:
        source += function(role,name)
    source += function(race,'raceRoster')+'}\n'
    (args.output/'lobby-adapters.inc').write_text(source)
    output=args.output/'lobby-migration.js'
    subprocess.run([args.compiler,'-std=c++17','-msimd128','-msse2','-DNFS_NETIPX17B',
        '-DNFS_NETIPX17A_LOBBY_CAPACITY','-DSERVER_IPX17A_ROLE_PROBE','-sINITIAL_MEMORY=67108864',
        '-I'+str(ROOT/'include'),'-I'+str(ROOT/'experiments/netipx1'),'-I'+str(args.output.resolve()),
        ROOT/'tests/lobby_migration.cpp','-o',output],check=True)
    subprocess.run([args.node,output],check=True)
if __name__=='__main__':main()
