#pragma once
#include <cstdint>
namespace driver_glide3 {
struct SamplingChanges {
    bool filter,s,t;
    unsigned calls() const{return 2*unsigned(filter)+unsigned(s)+unsigned(t);}
};
// Texture-object state, not draw-binding state. Trusted only during the same
// uninterrupted native scope/serialized graphics lease. No cross-owner reuse.
struct TextureSampling {
    uint64_t epoch=0;
    int filter=-1,s=-1,t=-1;
    SamplingChanges changes(uint64_t ownerEpoch,int nextFilter,int nextS,int nextT) const{
        const bool unknown=!ownerEpoch || epoch!=ownerEpoch;
        return {unknown || filter!=nextFilter,unknown || s!=nextS,unknown || t!=nextT};
    }
    void commit(uint64_t ownerEpoch,int nextFilter,int nextS,int nextT){epoch=ownerEpoch;filter=nextFilter;s=nextS;t=nextT;}
    void invalidate(){epoch=0;}
};
}
