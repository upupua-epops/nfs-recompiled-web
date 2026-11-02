#pragma once
#include <array>
#include <cstdint>

namespace driver_glide3 {
// Locations belong to one successful link in one context, not to uniform
// values. Every link starts by invalidating the preceding locations.
class ProgramUniforms {
public:
    enum Slot { Viewport, Combine, AlphaFunction, AlphaReference, FogEnabled,
                FogTable, FogColor, FogLevel, Texture, Count };
    inline static constexpr const char* names[Count]={"viewport","combine",
        "alphaFunction","alphaReference","fogEnabled","fogTable[0]","fogColor","fogLevel","tex"};
private:
    std::array<int32_t,Count> locations{};
    uint32_t program=0,context=0;
public:
    ProgramUniforms(){invalidate();}
    void invalidate(){locations.fill(-1);program=context=0;}
    template<class Resolve> bool link(uint32_t linkedProgram,uint32_t contextToken,Resolve resolve) {
        invalidate();
        if(!linkedProgram || !contextToken)return false;
        std::array<int32_t,Count> candidate;
        for(unsigned i=0;i<Count;++i){candidate[i]=resolve(names[i]);if(candidate[i]<0)return false;}
        locations=candidate;program=linkedProgram;context=contextToken;return true;
    }
    bool matches(uint32_t linkedProgram,uint32_t contextToken)const {
        return program && context && program==linkedProgram && context==contextToken;
    }
    int32_t operator[](Slot slot)const{return locations[slot];}
};
}
