#include "../experiments/netipx1/created_room_refresh.h"

#include <array>
#include <cassert>

int main() {
    using netipx1::CreatedRoomRefresh;
    using netipx1::createdRoomAdvertisement;
    constexpr uint64_t own = 0x040000000002, other = 0x080000000002;
    CreatedRoomRefresh refresh;
    const auto first = refresh.begin();
    assert(first && !refresh.begin());
    assert(!refresh.announce(own));
    assert(refresh.assign(first, own) && !refresh.assign(first, other));
    assert(refresh.matches(first,own));
    assert(!refresh.matches(first,other));
    assert(!refresh.announce(other));
    assert(refresh.announce(own) && !refresh.announce(own));
    assert(refresh.target() == own);
    assert(refresh.startSearch() == own);
    assert(!refresh.target() && !refresh.startSearch() && !refresh.announce(own));
    assert(refresh.cancel());

    // A SAP received after the existing search entered stays pending. A
    // successful native selection cancels that request before another poll.
    const auto second = refresh.begin();
    assert(second != first && !refresh.assign(first, other));
    assert(refresh.assign(second, own));
    assert(!refresh.startSearch());
    assert(refresh.announce(own) && refresh.target() == own);
    assert(!refresh.cancel(first) && refresh.target() == own);
    assert(refresh.cancel(second));
    assert(!refresh.matches(second,own));
    assert(!refresh.startSearch() && !refresh.announce(own) && !refresh.assign(second, own));

    std::array<uint8_t, 77> wire{};
    wire[0]=2; wire[5]=4;
    wire[6]=4; wire[7]=0x52; wire[8]=0x40;
    wire[12]=2; wire[13]=8; wire[14]=0xbe;
    const char service[] = "EAGAME.11329c61.6b4511d1.af8700a0.24d17729";
    for (unsigned i = 0; i < sizeof(service); ++i) wire[15+i]=service[i];
    wire[67]=2; wire[72]=4; wire[73]=0x40;
    assert(createdRoomAdvertisement(wire.data(),wire.size())==own);
    assert(!createdRoomAdvertisement(wire.data(),wire.size()-1));
    ++wire[72];
    assert(!createdRoomAdvertisement(wire.data(),wire.size()));
    --wire[72];
    wire[9]=1;
    assert(!createdRoomAdvertisement(wire.data(),wire.size()));
    wire[8]=4; wire[9]=0x52; wire[10]=1;
    assert(createdRoomAdvertisement(wire.data(),wire.size())==own);
    wire[10]=0;
    assert(!createdRoomAdvertisement(wire.data(),wire.size()));
    wire[10]=1;
    wire[15]='X';
    assert(!createdRoomAdvertisement(wire.data(),wire.size()));
}
