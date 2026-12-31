#pragma once
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <map>
#include <optional>
#include <vector>

#ifndef GLIDE3_TMU_BUDGET_MIB
#define GLIDE3_TMU_BUDGET_MIB 16
#endif
namespace driver_glide3 {
// Glide virtual byte addresses, NEVER guest/host pointers or a VRAM measurement.
class TextureArena {
    uint32_t m_budget;
    std::map<uint32_t,uint32_t> m_ranges;
public:
    static constexpr int MaxLod = 9, MaxEdge = 1 << MaxLod;
    static constexpr uint32_t Alignment=16, DefaultBudget=GLIDE3_TMU_BUDGET_MIB*1024*1024;
    explicit TextureArena(uint32_t budget=DefaultBudget):m_budget(budget) {}
    // This only extends the virtual interval. Uploads still allocate texture
    // storage individually, and existing address ranges stay resident.
    void extendTo(uint32_t budget) {
        if (budget <= 64*1024*1024 && !(budget % Alignment))
            m_budget = std::max(m_budget, budget);
    }
    bool valid() const {return m_budget>=Alignment && m_budget<=64*1024*1024 && !(m_budget%Alignment);}
    uint32_t budget() const {return m_budget;}
    uint32_t minimum() const {return 0;}
    // Primary Glide ditex.c: total_mem - SST_TEXTURE_ALIGN (largest start).
    uint32_t maximum() const {return valid()?m_budget-Alignment:0;}
    bool reserve(uint32_t start,uint32_t bytes) {
        if(!valid() || !bytes || start%Alignment || bytes%Alignment || uint64_t(start)+bytes>m_budget) return false;
        auto after=m_ranges.lower_bound(start);
        if(after!=m_ranges.end() && uint64_t(start)+bytes>after->first) return false;
        if(after!=m_ranges.begin()) {auto before=std::prev(after);if(uint64_t(before->first)+before->second>start) return false;}
        m_ranges.emplace(start,bytes);return true;
    }
    bool release(uint32_t start) {return m_ranges.erase(start)==1;}
    std::vector<uint32_t> overlaps(uint32_t start,uint32_t bytes)const {
        std::vector<uint32_t> result;
        for(const auto& range:m_ranges)
            if(uint64_t(start)+bytes>range.first && uint64_t(range.first)+range.second>start)result.push_back(range.first);
        return result;
    }
    void clear() {m_ranges.clear();}
    size_t allocations() const {return m_ranges.size();}
    // Glide3 log2 LOD/aspect. Sizes only: no claim of a working upload/decoder.
    // ditex.c uses host dimensions for BOTH; split masks use padded tiny levels.
    static std::optional<uint32_t> bytes(int small,int large,int aspect,int format,uint32_t mask=3) {
        if(small<0 || large>MaxLod || small>large || aspect < -3 || aspect>3 || !mask || mask>3) return {};
        const unsigned bpp=(format>=0 && format<=5)?1:(format>=8 && format<=14)?2:0;
        if(!bpp) return {};
        uint64_t total=0;
        const auto ratio=unsigned(aspect<0?-aspect:aspect);
        for(int lod=small;lod<=large;++lod) {
            if(!(mask & ((lod&1)?2:1))) continue;
            uint32_t texels=(1u<<lod)*std::max(1u,(1u<<lod)>>ratio);
            if(mask!=3) {
                // Primary hardware split-tail storage, distinct from file bytes.
                if(ratio==3 && lod==3) texels=16;
                if(ratio>=1 && lod==2) texels=std::max(8u,texels);
                texels=std::max(4u,texels);
            }
            total+=uint64_t(texels)*bpp;
        }
        return uint32_t((total+Alignment-1)&~uint64_t(Alignment-1));
    }
};
}
