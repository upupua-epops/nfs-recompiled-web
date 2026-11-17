#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <thread>
#include "../experiments/net4e12c/observe.h"
int main(){
 unsigned checks=0;
 for(uint32_t n:{2u,3u,4u,8u})for(uint32_t live=0;live<8;++live){assert(net4e12c::countMatches(live,n)==(live+1==n));++checks;}
 assert(!net4e12c::arena(0));assert(!net4e12c::arena(0xffffffff));
 for(uint32_t j=0;j<7;++j){assert(net4e12c::arena(0x7a22e8+108*j));assert(!net4e12c::arena(0x7a22e9+108*j));checks+=2;}
 assert(!net4e12c::arena(0x7a22e8+7*108));
 assert(!net4e12c::liveRequired(0));assert(net4e12c::liveRequired(1));assert(net4e12c::liveRequired(0xffffffff));
 // Read-only publication test data, not guest participants, packets or ACKs.
 std::thread reader([]{for(auto& cell:net4e12c::cells){while(!cell.ready.load(std::memory_order_acquire))std::this_thread::yield();assert(cell.json=="{\"unitPublication\":true}");}});
 for(unsigned j=0;j<48;++j)net4e12c::publish("{\"unitPublication\":true}");reader.join();
 const auto first=net4e12c::cells[0].json;
 net4e12c::publish("overflow");assert(net4e12c::overflow==1&&net4e12c::used==48&&net4e12c::cells[0].json==first);
 assert(net4e4::calls==0&&net4e4::handoffs==0&&net4e4::rejected[6]==0);
 for(unsigned j=0;j<8;++j)assert(net4e4::ackPublished9[j]==0&&net4e4::ackConsumed9[j]==0);
 std::printf("NET4E12C-DIAGNOSTICS PASS %u scalar checks; immutable 48-cell concurrent publication; no guest/packet/ACK execution\n",checks);
}
