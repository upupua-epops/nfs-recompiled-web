// Passive native-memory observer, controlled fixtures, not a real peer/UI test.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../experiments/net1/lobby_audit.h"
#include <cassert>
#include <iostream>
#include <map>
#include <vector>
#ifdef __EMSCRIPTEN__
#include "../experiments/net1/guest.h"
#include <SDL3/SDL.h>
#include <future>
#include <thread>
namespace net1::fixture {void withLobbyLock(const std::function<void()>&);}
class App:public win32::WinApplication{public:App():WinApplication("NET-2A passive lobby",0x400000,{{nullptr,0x400000,0x500000}}){}};
#endif
using namespace net1::lobby;
static Snapshot fixture(){
    Snapshot s;s.phase=3;s.host=1;s.session[0]=1;s.session[98]=2;
    std::memcpy(s.session.data()+1,"HOST",5);std::memcpy(s.session.data()+12,"CLIENT",7);
    for(unsigned i=0;i<8;++i){s.session[102+2*i]=i<2?uint8_t(i):255;s.session[103+2*i]=i<2?0:255;}
    for(unsigned i=0;i<2;++i){auto* p=s.players.data()+96*i;p[0]=3;p[4]=uint8_t(i);std::memcpy(p+9,i?"CLIENT":"HOST",i?7:5);p[20]=uint8_t(i+4);}
    s.options[0]=2;s.options[2]=3;s.config[1]=3;return s;
}
static void pure(){
    auto s=fixture();const auto text=json(s);
    assert(text.find("\"machineCount\":2")!=std::string::npos);
    assert(text.find("\"slotToMachine\":[0,1,-1,-1,-1,-1,-1,-1]")!=std::string::npos);
    assert(text.find("\"recordSlot\":1,\"name\":\"CLIENT\"")!=std::string::npos);
    auto client=s;client.host=0;client.session[100]=1;
    auto hostShared=s.session,clientShared=client.session;hostShared[100]=clientShared[100]=0;
    assert(hostShared==clientShared);assert(!(s==client));
    const uint8_t escaped[]={'"','\\',10,0xe1,0};assert(quoted(escaped,5)=="\"\\\"\\\\\\u000a\\u00e1\"");
    const uint8_t full[11]={'1','2','3','4','5','6','7','8','9','0','X'};assert(quoted(full,11)=="\"1234567890X\"");
    std::map<uint32_t,std::vector<uint8_t>> blocks;
    auto add=[&](uint32_t p,const auto& a){blocks[p]={reinterpret_cast<const uint8_t*>(a.data()),reinterpret_cast<const uint8_t*>(a.data())+a.size()*sizeof(a[0])};};
    add(Session,s.session);add(Players,s.players);add(Options,s.options);
    for(auto p:ConfigAddresses)blocks[p]={0,0,0,0};
    blocks[0x7a22e0]={3,0,0,0};for(auto p:{0x7a22da,0x7a22dc,0x7a2296,0x7a2298,0x7a229a})blocks[p]={0,0};
    auto read=[&](uint32_t p,void* out,size_t n){auto it=blocks.find(p);if(it==blocks.end()||it->second.size()!=n)return false;std::memcpy(out,it->second.data(),n);return true;};
    Snapshot result;assert(capture(read,result));assert(result.session==s.session&&result.players==s.players&&result.phase==3);
    const auto before=result;blocks.erase(Options);assert(!capture(read,result)&&result==before);
    s.options[2]=4;assert(!(s==fixture()));assert(json(s)!=text);
    std::cout<<"NET2A-DECODE-PASS: exact native widths/offsets, eight slots, bounded names/escaping, per-recipient session index, raw records, changed options, range failure leaves snapshot intact; controlled data only\n";
}
#ifdef __EMSCRIPTEN__
static void observed(win32::WinApplication* a,x86::CPU& c){
    const auto s=fixture();std::memcpy(&a->getMemory<uint8_t>(Session),s.session.data(),124);
    std::memcpy(&a->getMemory<uint8_t>(Players),s.players.data(),768);std::memcpy(&a->getMemory<uint8_t>(Options),s.options.data(),40);
    a->getMemory<uint32_t>(0x7a22e0)=3;a->getMemory<uint16_t>(0x7a22da)=1;
    const auto held=a->executionContextHeld(c);assert(held);
    std::vector<uint8_t> memory(0x500000);std::memcpy(memory.data(),&a->getMemory<uint8_t>(0x400000),memory.size());
    unsigned char cpu[sizeof c];std::memcpy(cpu,&c,sizeof c);
    net1::lobbyCheckpoint(a,c,0x49b306); // Observe a controlled post-handler state.
    assert(std::memcmp(cpu,&c,sizeof c)==0);assert(std::memcmp(memory.data(),&a->getMemory<uint8_t>(0x400000),memory.size())==0);
    const std::string first=net1::lobbySnapshot();assert(first.find("\"events\":1")!=std::string::npos);
    for(unsigned i=0;i<1000;++i)net1::lobbyCheckpoint(a,c,0x49b306);
    assert(std::string(net1::lobbySnapshot())==first); // Unchanged state coalesces.
    c.edx=Options;c.ebx=40;net1::lobbyCheckpoint(a,c,0x4a60e0);
    for(unsigned i=0;i<1000;++i)net1::lobbyCheckpoint(a,c,0x4a60e0);
    auto publication=std::string(net1::lobbySnapshot());assert(publication.find("[0,1001,0,0,0,0]")!=std::string::npos);
    assert(publication.find("\"events\":2")!=std::string::npos);
    c.eax=Players+9;net1::lobbyCheckpoint(a,c,0x49b0e5);
    for(unsigned i=0;i<1000;++i)net1::lobbyCheckpoint(a,c,0x49b0e5);
    assert(std::string(net1::lobbySnapshot()).find("\"events\":3")!=std::string::npos);
    for(unsigned i=0;i<180;++i){a->getMemory<uint8_t>(Options+2)=uint8_t(i);net1::lobbyCheckpoint(a,c,0x49a8d0);}
    publication=net1::lobbySnapshot();assert(publication.size()<180000);
    size_t rows=0,pos=publication.find("\"recent\":[");while((pos=publication.find("\"sequence\":",pos+1))!=std::string::npos)++rows;
    assert(rows==32);assert(a->executionContextHeld(c));
    std::promise<void> entered,release;auto ready=entered.get_future(),resume=release.get_future();
    std::thread publisher([&]{net1::fixture::withLobbyLock([&]{entered.set_value();resume.wait();});});
    ready.get();assert(std::string(net1::lobbySnapshot())=="{\"schema\":1,\"busy\":true}");
    release.set_value();publisher.join();assert(a->executionContextHeld(c));
    c.edx=0xfffffff0;c.ebx=40;net1::lobbyCheckpoint(a,c,0x4a60e0);
    assert(std::string(net1::lobbySnapshot()).find("\"invalidObservations\":1")!=std::string::npos);
    std::puts("NET2A-OBSERVER-PASS: guest/CPU read-only, exact VM ownership retained, snapshots/message/UI coalescing, exact message counters, bounded history, nonblocking busy publication and invalid pointers; no real lobby or pixels claimed");
}
#endif
int main(){pure();
#ifdef __EMSCRIPTEN__
    assert(SDL_Init(SDL_INIT_EVENTS));{App a;a.enableFairExecutionAdmission();a.registerMethod(0x600000,{"passive lobby audit",observed});x86::CPU c{};a.runThread(c,0x600000);}SDL_Quit();
#endif
}
