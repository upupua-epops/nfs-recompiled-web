#pragma once
#include <cstdint>

namespace net1 {
// Relay endpoint registration is independent of native EA host/client state.
// All accesses in the browser adapter are protected by Transport::mutex.
struct RoleSelection {
    uint32_t desired=0,confirmed=0,serial=0;
    int error=0;
    bool pending=false;
    bool begin(uint32_t role) {
        if(role>2||pending)return false;
        desired=role;error=0;pending=true;
        if(++serial==0)++serial;
        return true;
    }
    bool acknowledge(uint32_t token,uint32_t role,int failure) {
        if(!pending||token!=serial||(!failure&&role!=desired))return false;
        pending=false;error=failure;
        if(!failure)confirmed=role;
        return true;
    }
    void disconnected(){pending=false;confirmed=0;error=10054;}
};
}
