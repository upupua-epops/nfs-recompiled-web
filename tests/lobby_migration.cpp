// Component fixture only. No original game, real socket or browser storage.
#include "lobby-adapters.inc"
using win32::WinApplication;
using namespace ipx16b;
constexpr uint32_t payload=0xb00000;
void prepare(WinApplication& app) {
 app.getMemory<uint32_t>(0x55e71c)=1;app.getMemory<uint32_t>(0x6fd3b0)=4;
 app.getMemory<uint32_t>(0x7a22e0)=3;app.getMemory<uint32_t>(0x7a22e4)=1;
 app.getMemory<uint16_t>(0x7a22da)=1;app.getMemory<uint8_t>(0x7a2214)=1;
 ipx17a::clearInitialRosterNames(&app);
}
void publish(WinApplication& app, std::initializer_list<unsigned> identities) {
 unsigned index=0,machine=1;
 for (unsigned id:identities) {
  const auto record=peerRecords+index++*peerRecordSize;
  app.getMemory<uint32_t>(record+36)=id?1:0;
  if(!id)continue;
  app.getMemory<uint8_t>(record+0x38)=2;app.getMemory<uint8_t>(record+0x3d)=id;
  app.getMemory<uint32_t>(peerPointers+4*machine++)=record;
 }
 for (;index<remoteCapacity;++index)app.getMemory<uint32_t>(peerRecords+index*peerRecordSize+36)=0;
 app.getMemory<uint16_t>(ipx17a::machineCountAddress)=machine;
 app.getMemory<uint32_t>(0x7a01e0)=machine-1;
 app.getMemory<uint16_t>(slotMapStorage)=0; // Native 4a66c0 temporary HOST mapping.
 std::array<uint8_t,remoteCapacity*peerRecordSize> records;
 std::memcpy(records.data(),&app.getMemory<uint8_t>(peerRecords),records.size());
 ipx17a::separateLobbySlots(&app);
 assert(std::memcmp(records.data(),&app.getMemory<uint8_t>(peerRecords),records.size())==0);
}
void verify(WinApplication& app,x86::CPU& cpu,std::initializer_list<unsigned> ids) {
 assert(ipx17a::publishedLobbyPopulation(&app,cpu)==ids.size());
 unsigned row=0;
 for(unsigned id:ids) {
  const unsigned m=app.getMemory<uint16_t>(slotMapStorage+2*row);
  const unsigned peer=app.getMemory<uint32_t>(peerPointers+4*m);
  assert(app.getMemory<uint8_t>(peer+0x3d)==id);
  auto p=readyRows+row*readyRowSize;
  app.getMemory<uint8_t>(p)=3;app.getMemory<uint32_t>(p+4)=row;
  app.getMemory<uint8_t>(p+8)=1;app.getMemory<uint8_t>(p+20)=id;
  cpu.eax=peer;cpu.edx=payload;
  app.getMemory<uint8_t>(payload)=3;app.getMemory<uint32_t>(payload+4)=row;
  assert(!ipx17a::discardStaleLobbyProfile(&app,cpu));
  app.getMemory<uint32_t>(payload+4)=(row+1)%ipx16b::playerCapacity;
  assert(ipx17a::discardStaleLobbyProfile(&app,cpu));
  ++row;
 }
 for(;row<playerCapacity;++row)assert(app.getMemory<uint16_t>(slotMapStorage+2*row)==0xffff);
 if(ids.size()>=2) {
  assert(ipx17a::lobbyPeersReady(&app));
  const auto roster=ipx17a::raceRoster(&app,cpu);assert(roster.players==ids.size());
  for(unsigned r=0;r<roster.players;++r)assert(roster.rowFor(roster.machineByRow[r])==int(r));
 }
}
int main() {
 ipx17a::lobbyMigrationActive=false;
 { ipx17a::LobbyMigrationScope lobby;assert(ipx17a::lobbyMigrationActive); }
 assert(!ipx17a::lobbyMigrationActive);ipx17a::lobbyMigrationActive=true;
 WinApplication app;x86::CPU cpu{};prepare(app);
 const unsigned before=readyRows-4;
 app.getMemory<uint32_t>(before)=0xabcdef01;
 publish(app,{1,2,3,4});verify(app,cpu,{1,2,3,4});
 publish(app,{0,2,3,4});
 assert(app.getMemory<uint8_t>(readyRows+8)==0); // Displaced ownership invalidated.
 verify(app,cpu,{2,3,4});
 publish(app,{5,2,3,4});verify(app,cpu,{2,3,4,5});
 assert(app.getMemory<uint16_t>(slotMapStorage)==2); // New arrival is at the tail.
 publish(app,{5,2,0,4});verify(app,cpu,{2,4,5});
 publish(app,{5,0,0,4});verify(app,cpu,{4,5});
 const auto saved=app.memory;app.held=false;
 assert(!ipx17a::publishedLobbyPopulation(&app,cpu));
 assert(!ipx17a::discardStaleLobbyProfile(&app,cpu));assert(app.memory==saved);app.held=true;
 app.getMemory<uint16_t>(0x7a22dc)=1;
 assert(!ipx17a::discardStaleLobbyProfile(&app,cpu)); // Closing/cancelled native session.
 app.getMemory<uint16_t>(0x7a22dc)=0;
 ipx17a::lobbyMigrationActive=false;
 assert(!ipx17a::discardStaleLobbyProfile(&app,cpu)); // Outside the C++ lobby lifetime.
 ipx17a::lobbyMigrationActive=true;
 const auto old=app.getMemory<uint16_t>(slotMapStorage+2);
 app.getMemory<uint16_t>(slotMapStorage+2)=app.getMemory<uint16_t>(slotMapStorage);
 assert(!ipx17a::raceRoster(&app,cpu).players);app.getMemory<uint16_t>(slotMapStorage+2)=old;
 assert(app.getMemory<uint32_t>(before)==0xabcdef01);
 WinApplication full;prepare(full);
 publish(full,{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16});
 verify(full,cpu,{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16});
 publish(full,{0,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16});
 verify(full,cpu,{2,3,4,5,6,7,8,9,10,11,12,13,14,15,16});
 publish(full,{17,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16});
 verify(full,cpu,{2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17});
 std::puts("PASS actual lobby adapters: holes, compact stable rows, machine permutations, Ready invalidation, stale profiles, VM and race guards");
}
