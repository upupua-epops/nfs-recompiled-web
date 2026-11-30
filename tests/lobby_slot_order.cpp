#include "../experiments/netipx1/lobby_slot_order.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using Order = netipx1::LobbySlotOrder<16>;
using Rows = std::array<netipx1::LobbyConnection,16>;
netipx1::LobbyConnection peer(unsigned id, unsigned machine) {
    return {{2,0,0,0,0,uint8_t(id)},uint16_t(machine)};
}
void expect(const Order& order, std::initializer_list<unsigned> ids) {
    assert(order.size()==ids.size());size_t row=0;
    for (auto id:ids) assert(order[row++].node[5]==id);
}
int main() {
    Order order;Rows live{};
    live={peer(1,1),peer(2,2),peer(3,3),peer(4,4)};
    assert(order.update(live,4));expect(order,{1,2,3,4});
    live={peer(2,1),peer(3,2),peer(4,3)};
    assert(order.update(live,3));expect(order,{2,3,4}); // creator left
    live={peer(5,1),peer(2,2),peer(3,3),peer(4,4)};
    assert(order.update(live,4));expect(order,{2,3,4,5}); // reused peer record
    assert(order[0].machine==2 && order[3].machine==1);
    live={peer(5,1),peer(2,2),peer(4,3)};
    assert(order.update(live,3));expect(order,{2,4,5}); // intermediate left
    live={peer(5,1),peer(4,2)};
    assert(order.update(live,2));expect(order,{4,5}); // second migration
    auto bad=live;bad[1].node=bad[0].node;
    assert(!order.update(bad,2));expect(order,{4,5});
    bad=live;bad[1].machine=bad[0].machine;
    assert(!order.update(bad,2));expect(order,{4,5});
    assert(!order.update(live,17));expect(order,{4,5});
    assert(order.update({},0));expect(order,{});
    live={peer(7,1)};assert(order.update(live,1));expect(order,{7});
    order.clear();expect(order,{});
    std::puts("PASS stable connection identity, compact EA rows, reused records, consecutive migrations and invalid snapshots");
}
