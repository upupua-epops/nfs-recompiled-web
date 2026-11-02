#pragma once
#include "draw_contract.h"
#include <vector>
#include <cstddef>

namespace driver_glide3 {
// Owned, post-transform vertices only. The caller holds the same serialized
// graphics lease and flushes BEFORE mutating any applicable GPU state/resource.
// Capacity is a bounded submission chunk, never a geometry/quality limit.
class VertexBatch {
    std::vector<GPUVertex> vertices;
public:
    static constexpr size_t Capacity=1536;
    VertexBatch(){vertices.reserve(Capacity);}
    bool empty() const{return vertices.empty();}
    size_t size() const{return vertices.size();}
    bool fits(size_t n) const{return n<=Capacity-vertices.size();}
    bool append(const std::array<GPUVertex,3>& triangle){
        if(!fits(triangle.size()))return false;
        vertices.insert(vertices.end(),triangle.begin(),triangle.end());return true;
    }
    const GPUVertex* data() const{return vertices.data();}
    void clear(){vertices.clear();} // retain bounded allocation for the next chunk
};
}
