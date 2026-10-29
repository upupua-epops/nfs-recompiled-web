#ifndef LIB_GLIDEFOG_H
#define LIB_GLIDEFOG_H
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

// Shared C++/GLSL coordinate expression. The Glide table nodes are
// W(i)=2^(3+(i>>2))/(8-(i&3)), not uniformly spaced world or screen distance.
// q is global reciprocal W, interpolated linearly over the screen triangle.
#define NFS_FOG_POSITION_BODY \
    float q = clamp(reciprocalW, 0.0000152587890625, 1.0); \
    uint bits = floatBitsToUint(q); \
    int exponent = int((bits >> 23u) & 255u) - 127; \
    float mantissa = 1.0 + float(bits & 0x7fffffu) / 8388608.0; \
    return clamp(4.0 * (1.0 - float(exponent) - mantissa), 0.0, 63.0);
#define NFS_FOG_STRING_IMPL(x) #x
#define NFS_FOG_STRING(x) NFS_FOG_STRING_IMPL(x)
#define NFS_FOG_POSITION_GLSL "float fogTablePosition(float reciprocalW) {" NFS_FOG_STRING(NFS_FOG_POSITION_BODY) "}"
// Optical depth tau=-log(1-f); scaling tau by k gives 1-(1-f)^k.
// Original has an exact identity branch; each evaluation starts with raw f.
#define NFS_FOG_LEVEL_BODY \
    if (level<0 || level>4) return -1.0; \
    if (level==0) return 0.0; \
    if (!(opacity>=0.0 && opacity<=1.0)) return -1.0; \
    if (level==1) return opacity; \
    float remaining=1.0-opacity; \
    if (opacity>0.5) { \
        float power=remaining*remaining; \
        if (level==3) power*=remaining; \
        if (level==4) power*=remaining*remaining*remaining; \
        return 1.0-power; \
    } \
    float sum=1.0+remaining; \
    if (level>=3) sum+=remaining*remaining; \
    if (level==4) sum+=remaining*remaining*remaining+remaining*remaining*remaining*remaining; \
    float adjusted=opacity*sum; \
    return min(adjusted,1.0);
#define NFS_FOG_LEVEL_GLSL "float fogLevelOpacity(float opacity,int level) {" NFS_FOG_STRING(NFS_FOG_LEVEL_BODY) "}"

namespace win32 {
enum class FogLevel:uint32_t {Off,Original,Medium,High,Extreme};
inline bool validFogLevel(unsigned level) {return level<=unsigned(FogLevel::Extreme);}
inline const char* fogLevelName(FogLevel level) {
    switch(level) {case FogLevel::Off:return "Off";case FogLevel::Original:return "Original";
        case FogLevel::Medium:return "Medium";case FogLevel::High:return "High";case FogLevel::Extreme:return "Extreme";}
    return "Invalid";
}
inline float fogLevelOpacity(float opacity,int level) {
    auto min=[](float a,float b){return std::min(a,b);};
    NFS_FOG_LEVEL_BODY
}
inline float glideFogTablePosition(float reciprocalW) {
    static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559);
    using uint=uint32_t;
    auto clamp=[](float x,float lo,float hi){return std::clamp(x,lo,hi);};
    auto floatBitsToUint=[](float f){uint32_t bits;std::memcpy(&bits,&f,4);return bits;};
    NFS_FOG_POSITION_BODY
}

// Value snapshots own the table: callers may reuse/free their upload immediately.
struct GlideFog {
    uint32_t mode=0,color=0;
    FogLevel level=FogLevel::Original;
    bool tableLoaded=false;
    std::array<uint8_t,64> table{};
    void upload(const uint8_t* values) {
        std::copy_n(values,table.size(),table.begin());tableLoaded=true;
    }
    static bool supportedMode(uint32_t value) {return value==0 || value==2;}
    bool operator==(const GlideFog& other) const {
        return mode==other.mode && color==other.color && level==other.level && tableLoaded==other.tableLoaded && table==other.table;
    }
    bool operator!=(const GlideFog& other) const {return !(*this==other);}
    uint32_t tableHash() const {
        uint32_t result=2166136261u; // FNV-1a-32 identification, not a security hash.
        for (auto value:table) {result^=value;result*=16777619u;}
        return result;
    }
    std::array<float,3> rgb() const {
        return {float(color>>16&255)/255.f,float(color>>8&255)/255.f,float(color&255)/255.f};
    }
    // CPU reference for the shared shader lookup, not a software rendering path.
    float originalFactor(float reciprocalW) const {
        if (!mode || !tableLoaded) return 0;
        const float position=glideFogTablePosition(reciprocalW);
        const unsigned lo=unsigned(position),hi=std::min(lo+1,63u);
        return (float(table[lo])+(float(table[hi])-table[lo])*(position-lo))/255.f;
    }
    float factor(float reciprocalW) const {
        if (!mode || !tableLoaded) return 0;
        return fogLevelOpacity(originalFactor(reciprocalW),int(level));
    }
};
}
#endif
