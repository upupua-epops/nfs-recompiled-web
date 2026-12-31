#pragma once
#include "scope.h"
#include <algorithm>
#include <cstdint>

namespace glide_batch {
// Bounds alone are cached, never a host pointer or a MemMap object. Each
// complete accepted interval still belongs to one exactly checked mapping.
inline std::atomic<uint64_t> rangeEpoch{1};

class RangeWitness {
    struct Interval { uint64_t begin=0,end=0; };
    std::array<Interval,4> items_{};
    uint64_t epoch_=0;
    unsigned next_=0;
public:
    void refresh(uint64_t epoch) {
        if (epoch==epoch_) return;
        epoch_=epoch;
        items_={};
        next_=0;
    }
    void remember(uint64_t base,uint64_t end) {
        if (std::any_of(items_.begin(),items_.end(),[&](auto& slot){return base==slot.begin && end==slot.end;})) return;
        items_[next_++%items_.size()]={base,end};
    }
    bool covers(uint64_t begin,uint64_t end) const {
        return std::any_of(items_.begin(),items_.end(),[&](auto& slot){return begin>=slot.begin && end<=slot.end;});
    }
};
inline thread_local RangeWitness ranges;
}
