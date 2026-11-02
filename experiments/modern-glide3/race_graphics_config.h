#pragma once
#include <array>
#include <cstdint>
#include <sstream>

namespace driver_glide3 {
// Pinned Modern menu bindings and their actual applied globals. Reading these
// is observational: no menu selection, override, GL query or save access.
struct RaceGraphicsConfig {
    static constexpr std::array<uint32_t,18> Addresses={0x6fbc1c,0x6fd1d8,0x6fbc28,0x6fbc2c,
        0x6fbc30,0x6fd1d4,0x6fbc20,0x6fbc24,0x6fbc34,0x6fbc3c,0x6fbc40,0x6fbc44,
        0x6fbc48,0x6fbc4c,0x6fbc5c,0x6fd1cc,0x6fd1e4,0x6fd1e8};
    static constexpr const char* Names[]={"carDetail","rearViewDetail","viewDistance","horizon",
        "effects","fogGuest","carLighting","carChrome","zBuffer","projectedTextures","viewAngle",
        "trackLighting","perspective","frameSize","mirrorEnabled","rearCamera","requestedWidth","requestedHeight"};
    std::array<uint32_t,Addresses.size()> values{};
    uint32_t width=0,height=0;
    template<class Read> static RaceGraphicsConfig read(Read&& reader,uint32_t w,uint32_t h){
        RaceGraphicsConfig c;for(size_t i=0;i<c.values.size();++i)c.values[i]=reader(Addresses[i]);c.width=w;c.height=h;return c;
    }
    bool operator==(const RaceGraphicsConfig& c) const{return values==c.values && width==c.width && height==c.height;}
    bool operator!=(const RaceGraphicsConfig& c) const{return !(*this==c);}
    std::string json() const{
        const char* detail[]={"High","Medium","Low"};const char* distance[]={"Full","Far","Medium","Close"};
        const char* horizon[]={"High","Low","Off"};
        std::ostringstream out;out<<"{\"nativeIndices\":{";
        for(size_t i=0;i<values.size();++i){if(i)out<<',';out<<'"'<<Names[i]<<"\":"<<values[i];}
        out<<"},\"carDetail\":\""<<(values[0]<3?detail[values[0]]:"Unknown")<<"\",\"rearViewDetail\":\""<<(values[1]<3?detail[values[1]]:"Unknown")
           <<"\",\"viewDistance\":\""<<(values[2]<4?distance[values[2]]:"Unknown")<<"\",\"horizon\":\""<<(values[3]<3?horizon[values[3]]:"Unknown")
           <<"\",\"effects\":\""<<(values[4]<3?horizon[values[4]]:"Unknown")<<"\",\"targetSize\":["<<width<<','<<height<<"],\"fogBackendPolicy\":\"Native table plus confirmed port level: Off/Original/Medium/High/Extreme\"}";
        return out.str();
    }
};
}
